"""Original/native GR8E69 checks for controller sampling, input mapping and vibration.

The tests replace pad hardware and shell services with deterministic stubs.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, PAD, TABLE, MAP, PREFS = [0x10100000 + i * 0x10000 for i in range(5)]
COUNT = 'GetNumDevices__C14CDeviceManager'
CHECK = 'CheckControllers__13CInputManagerb'


def signed(x):
    return x if x < 0x80000000 else x - 0x100000000


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class DeviceInput(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, execute):
        directory = native(unit)
        if not (directory / 'compiled.elf').is_file():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(execute(Run()), execute(Run(directory)))

    def test_port_and_axes(self):
        def execute(r):
            def pad():
                r.tracecall('pad', r.rr(3))
                return PAD

            def sticks():
                limit = r.fr(1)
                r.wf(r.rr(4), limit)
                r.wf(r.rr(5), -limit)
                r.tracecall('limit', limit)

            r.at('PAD_getdataptr', pad)
            r.at('ClampStickSquare__FP11GCPADStatusRfT1f', sticks)
            r.at('ClampSubstickSquare__FP11GCPADStatusRfT1f', sticks)
            name = 'Update__9CGcDevice'
            r.wr(OBJ, 0xff000000)
            r.call(name, OBJ)
            self.assertEqual(r.trace, [])
            r.wr(OBJ, 0x02000000)
            r.wr(PAD, 0x011a0000, 0x00001050)
            r.call(name, OBJ)
            self.assertEqual(r.trace, [('pad', 2), ('limit', 44), ('limit', 34)])
            self.assertEqual(memory(r, OBJ + 2, 8), bytes([1, 26, 16, 80, 1, 255, 1, 255]))
            self.assertEqual(memory(r, OBJ + 10, 9), bytes([255, 255, 0, 0, 0, 255, 0, 0, 255]))
            self.assertEqual(memory(r, OBJ + 19, 9), bytes([254, 254, 254, 254, 255, 1, 160, 136, 168]))
            r.wr(PAD + 4, 0)
            r.call(name, OBJ)
            self.assertEqual(memory(r, OBJ + 25, 1), bytes([191]))
            return r.trace, memory(r, OBJ, 30)

        self.check('device_update', execute)

    def test_motor_duty_cycle_pause_and_timeout(self):
        def execute(r):
            def tick(frames):
                r.fw(1, frames)
                self.assertEqual(r.call('UpdateActuators__9CGcDevicef', OBJ), 0)

            r.at('PAD_getdataptr', lambda: PAD)
            r.at('PADControlMotor', lambda: r.tracecall('motor', r.rr(3), r.rr(4)))
            r.wr(OBJ, 0x01000000)
            r.wr(OBJ + 32, 10)
            r.wf(OBJ + 36, 1, 127.5, 1, 0, 0)
            r.wr(OBJ + 56, 1, 0)
            r.wr(PAD + 8, 0xff00)
            tick(1)
            self.assertEqual(r.trace, [])
            r.wr(PAD + 8, 0)
            tick(1)
            self.assertEqual(r.trace, [('motor', 1, 1)])
            self.assertAlmostEqual(r.rf(OBJ + 48)[0], 0.05)
            tick(4)
            self.assertEqual(r.trace[-1], ('motor', 1, 0))
            tick(4)
            self.assertEqual(r.trace[-1], ('motor', 1, 1))
            r.wr(addr('g_PauseScreen') + 16, 1)
            tick(1)
            self.assertEqual(r.trace[-1], ('motor', 1, 2))
            self.assertEqual(r.rd(OBJ + 60), 0)
            r.wr(addr('g_PauseScreen') + 16, 0)
            r.wr(OBJ + 60, 1)
            r.wf(OBJ + 0x8dc, 20, 0)
            tick(1)
            self.assertEqual(r.trace[-1], ('motor', 1, 2))
            tick(301)
            self.assertEqual(memory(r, OBJ + 0x8dc, 16), bytes(16))
            for effect, expected in [(1, 120), (2, 210)]:
                r.wr(OBJ + 32, effect)
                r.wf(OBJ + 36, 1, 1, 1, 0, 0)
                tick(15)
                self.assertAlmostEqual(r.rf(OBJ + 48)[0], expected * 0.1 / 255, places=6)
            return r.trace, memory(r, OBJ + 32, 32), memory(r, OBJ + 0x8dc, 16)

        self.check('device_actuators', execute)

    def test_controller_check_and_remaining_ports(self):
        def execute(r):
            r.at(COUNT, lambda: 2)
            r.at('GetNumPorts__C14CDeviceManager', lambda: 4)
            r.at('IsActive__C13CInputManagerSc', lambda: int(r.rr(4) in (0, 2)))
            r.at('SetController__13CInputManagerUcSc',
                 lambda: r.tracecall('set', r.rr(4), signed(r.rr(5))))
            r.at('SetNumberJoyPads__12ShellManagerUc', lambda: r.tracecall('pads', r.rr(4)))
            r.wr(OBJ + 0x23f8, 1)
            self.assertEqual(r.call(CHECK, OBJ, 1), 2)
            self.assertEqual(r.trace, [])
            self.assertEqual(r.call(CHECK, OBJ, 0), 2)
            self.assertEqual(r.trace, [('set', 0, 0), ('set', 1, 2), ('set', 2, -1),
                                       ('set', 3, -1), ('pads', 2)])
            return r.trace

        self.check('input_check_controllers', execute)

    def test_event_remapping_edge_dead_zone_curve_and_reset(self):
        def execute(r):
            def tick():
                r.fw(1, 3)
                r.call('Update__13CInputManagerf', OBJ)
                return [signed(r.rd(TABLE + 12 * n + 8)) for n in range(6)]

            r.at('Update__14CDeviceManager', lambda: None)
            r.at('UpdateActuators__14CDeviceManagerf', lambda: r.tracecall('actuators', r.fr(1)))
            r.at(COUNT, lambda: 1)
            r.at('GetEventTable__14CDeviceManagerUc', lambda: TABLE)
            r.at('GetDeviceState__C14CDeviceManagerUc', lambda: PAD)
            r.at('IsReady__C13CInputManagerSc', lambda: 1)
            r.at('GetPortNum__C14CDeviceManagerUc', lambda: 2)
            r.at('MathFunClamp__H1Zi_X01X01X01_X01',
                 lambda: max(signed(r.rr(4)), min(signed(r.rr(3)), signed(r.rr(5)))))
            r.at('TurnRateToTurnRateMultiplier__Ff', lambda: r.fw(1, 1))
            r.at('powf', lambda: r.fw(1, math.pow(r.fr(1), r.fr(2))))
            r.wr(addr('g_GameSettings'), PREFS)
            r.wf(PREFS + 36, 0.5, 1)
            r.wr(addr('g_bPadInput_RampFromZero'), 0)
            r.wr(OBJ + 0x23c0, MAP)
            r.wr(MAP, 1, 0x10003, 0x20000, 0x30001, 0x40002, 0x5ffff, 0xffff0000)
            r.wr(PAD, 0x000184ff, 0xff000000)
            for index, flags in enumerate([2, 16, 5, 13, 9, 0]):
                r.wr(TABLE + index * 12, (flags << 24) | (8 << 16 if index == 2 else 0))
            self.assertEqual(tick(), [1, 0, 0, 126, 255, 0])
            self.assertEqual(memory(r, OBJ + 0x2400, 1), bytes([2]))
            r.wr(PAD, 0x000300ff)
            self.assertEqual(tick(), [0, 1, -127, 126, 255, 0])
            r.wr(addr('g_bPadInput_RampFromZero'), 1)
            r.wr(PAD, 0x0000c0ff)
            self.assertEqual(tick()[2], 59)
            r.at('GetDeviceState__C14CDeviceManagerUc', lambda: 0)
            self.assertEqual(tick(), [0] * 6)
            self.assertEqual(memory(r, OBJ + 0x2400, 1), b'\xff')
            self.assertEqual(r.trace, [('actuators', 3)] * 4)
            return r.trace, memory(r, TABLE, 12 * 181)

        self.check('input_update', execute)
