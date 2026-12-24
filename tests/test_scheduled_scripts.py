"""Isolated GR8E69 PowerPC checks for scheduled callbacks, script messages and sound.

Run the original and compiled routines on the same inputs. Scene queries, libm,
presentation and sound dispatch use stubs. Each invocation has an instruction cap.
"""
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native, trace

LEFT, RIGHT, VT, NODE, NVT, OUT, DATA = [0x10100000 + i * 0x10000 for i in range(7)]
CHECK = '__FP8BSObjectiiiiiPiT6'


def scene(r, position):
    for obj in (LEFT, RIGHT):
        r.wr(obj + 32, obj + 64)
        r.wr(obj + 64, VT)
        r.wr(NODE + obj - LEFT, NVT)
    r.slot(VT, 40, lambda: NODE + r.rr(3) - 64 - LEFT)
    r.slot(NVT, 168, lambda: r.wf(r.rr(4), *((0, 0, 0) if r.rr(3) == NODE else position)))
    r.slot(NVT, 192, lambda: r.wf(r.rr(4), 1, 0, 0))
    r.slot(NVT, 512, lambda: DATA)
    r.at('sqrtf', r.sqrt)
    r.at('cosf', lambda: r.fw(1, math.cos(r.fr(1))))
    r.wr(OUT, 71, 72)


def messages(r):
    r.string_stubs()
    r.wr(addr('g_pPopUpMessageHandler'), OUT)
    r.wr(addr('g_bCoopMultiplayer'), 0)
    r.wr(addr('g_bInMultiplayerMode'), 0)
    r.wr(addr('g_pTriggeringPlayer'), 0)
    r.wr(addr('g_iHintBufferIndex'), 7)
    r.wr(addr('g_prompt'), 19)
    r.wr(addr('g_promptstart'), 17)
    r.wr(addr('g_promptLineWidth'), 6)
    r.wr(addr('g_promptMaxSize'), 10)
    r.wr(addr('g_promptColumn'), 0)
    r.wr(addr('g_promptCursor'), addr('g_promptBuffer') + 19 * 80)
    r.wf(addr('_7CScreen.m_sWidthScale'), 1)
    r.wf(addr('_7CScreen.m_sHeightScale'), 2)

    def space():
        index = r.text(r.rr(3)).find(chr(r.rr(4)))
        return r.rr(3) + index if index >= 0 else 0

    def copy():
        r.u.mem_write(r.rr(3), bytes(r.u.mem_read(r.rr(4), r.rr(5))))
        return r.rr(3)

    r.at('strchr', space)
    r.at('strncpy', copy)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC checks')
class ScheduledScripts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case, expected):
        directory = native('script_' + unit)
        if not (directory / 'compiled.elf').exists():
            self.skipTest('Build the script units and comparisons first')
        for version in (None, directory):
            with self.subTest(unit=unit, candidate=version is not None):
                self.assertEqual(expected, case(Run(version)))

    def test_distance_to_target(self):
        def case(r):
            scene(r, (0, 0, 0))
            r.at('HasValidTarget__C12CAITargeting', lambda: squared is not None)
            r.at('GetDistanceToTargetSquaredXYZReal__12CAITargeting', lambda: r.fw(1, squared))
            trace(r, 'Unregister__10BSScheduleP8BSObject', 2)
            trace(r, 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b', 5)
            result = r.call('DoDistanceToTarget' + CHECK, LEFT, 9, 25, 0, 0, 0, OUT, OUT + 4)
            return result, r.rd(OUT), r.rd(OUT + 4), r.trace

        for squared, expected in [(9, (1, 3, 0)), (12, (0, 71, 72)), (25, (1, 5, 0)), (35, (1, 5, 0))]:
            self.check('target_checks', case, (*expected, []))
        squared = None
        self.check('target_checks', case, (0, 71, 72, [
            ('Unregister__10BSScheduleP8BSObject', addr('g_DistanceToTargetSchedule'), LEFT),
            ('BSObjectTriggerEvent__FP8BSObjectUsPvT0b', LEFT, 67, 0, LEFT, 1)]))

    def test_ranges(self):
        def case(r):
            scene(r, (0, 0, distance))
            result = r.call('DoCheckObjects' + side + 'Range' + CHECK,
                            0, LEFT, RIGHT, 9, 25, 0, OUT, OUT + 4)
            return result, r.rd(OUT), r.rd(OUT + 4)

        for side, hits in [('Inside', (4,)), ('Outside', (2, 6))]:
            for distance in range(2, 7):
                expected = (1, distance, 0) if distance in hits else (0, 71, 72)
                self.check('range_checks', case, expected)

    def test_angles(self):
        def case(r):
            scene(r, (3, 0, 4))
            return tuple(r.call('DoCheckObjects' + side + 'AngularRange' + CHECK,
                                0, LEFT, RIGHT, degrees, use_z, 0, OUT, OUT + 4)
                         for side in ('Inside', 'Outside'))

        # The inside callback normalizes before dropping Z. The outside
        # callback drops Z first, so a 45 degree test can reject both.
        for degrees, use_z, expected in [(45, 0, (0, 0)), (45, 1, (0, 1)), (60, 1, (1, 0))]:
            self.check('range_checks', case, expected)

    def test_message_rollover(self):
        def case(r):
            messages(r)
            r.u.mem_write(0x802c47a0, b'\x00\xfe')
            trace(r, 'Set_viewportID__12PopUpMessages', 2)
            trace(r, 'Set_messageID__12PopUpMessages', 2)
            r.call('SetUpMessage__Fs', 2)
            r.wr(addr('g_bCoopMultiplayer'), 1)
            r.call('SetUpMessage__Fs', 2)
            r.call('QueuePromptBuffer__Fv')
            return (tuple(t[-1] for t in r.trace), struct.unpack('>3H', r.u.mem_read(OUT + 0x658, 6)),
                    r.rd(addr('g_prompt')), r.rd(addr('g_promptCursor')))

        self.check('prompt_queue', case, ((0, 255, 2, 0), (255, 0, 0), 0, addr('g_promptBuffer')))

    def test_prompt_wrap(self):
        def case(r):
            messages(r)
            r.cstring(DATA, 'one two three')
            r.call('appendMessageToPrompt__FPCci', DATA, 0)
            buffer = addr('g_promptBuffer')
            return (r.text(buffer + 19 * 80), r.text(buffer), r.rd(addr('g_promptColumn')),
                    r.rd(addr('g_promptCursor')) - buffer)

        self.check('append_prompt', case, ('one two ', 'three', 5, 5))

    def test_display(self):
        def case(r):
            messages(r)
            r.cstring(DATA, 'one two three')
            r.at('SetUpMessage__Fs', lambda: None)
            r.at('Set_screenLocs__12PopUpMessageUsUs', lambda: r.tracecall('xy', r.rr(4), r.rr(5)))
            r.at('Set_onScreenTime__12PopUpMessagef', lambda: r.tracecall('duration', r.fr(1)))
            r.at('PromptUserMessage__FPcP19PopUpMessageHandlerP12PopUpMessage',
                 lambda: r.tracecall('text', r.text(r.rr(3))))
            for setter in ('placement__12PopUpMessageUc', 'property__12PopUpMessageUc',
                           'textSize__12PopUpMessageUc', 'rgba__12PopUpMessageUcUcUcUc'):
                r.at('Set_' + setter, lambda: None)
            r.at('SetString__12PopUpMessagePCc', lambda: None)
            if unit == 'display_prompt_buffer':
                for slot, text in [(18, 'one two '), (19, 'three')]:
                    r.cstring(addr('g_promptBuffer') + 80 * slot, text)
                r.fw(1, -1)
                r.call('displayPromptBuffer__Fsf', 2)
            elif unit == 'display_hint_text':
                r.call('DisplayHintText__FPCc', DATA)
            else:
                r.at('GetString__17CUserMessageTablei', lambda: DATA)
                r.at('ReplacePromptIfNecessary__FiRi', lambda: None)
                stack, slots = r.script([123])
                r.call('BIFunc_DisplayPrompt__FPPiPv', stack, 0)
                self.assertEqual(r.rd(stack), slots)
            return r.trace

        for unit in ('display_prompt_buffer', 'display_prompt', 'display_hint_text'):
            built = 'display_hint_text' if unit == 'display_prompt' else unit  # One joined source.
            self.check(built, case, [('xy', 320, 6), ('duration', 5), ('text', 'three'),
                                    ('xy', 320, 6), ('duration', 5), ('text', 'one two ')])

    def test_aems_actions(self):
        def case(r):
            r.wr(DATA, 6, 0, 0, 88)
            r.at('__10SoundEntry', lambda: r.rr(3))
            r.at('_._10SoundEntry', lambda: None)
            r.at('SendSoundEvent__FPvP10ISceneNodeR8CVector3', lambda: 0)
            trace(r, 'UpdateSoundEvent__FPvi', 2)
            trace(r, 'EndSoundEvent__FPvi', 2)
            stack, slots = r.script([action, DATA, handle, 0, 0, 0x3f000000])
            r.call('BIFunc_AEMSEvent__FPPiPv', stack, 0)
            self.assertEqual(r.rd(stack), slots)
            return r.rd(slots), r.rd(DATA + 12), r.trace

        for action, handle, result, events in [(0, 0, -1, []), (1, 0, -1, []), (2, 0, -12, []),
                                                (2, 7, 0, [('UpdateSoundEvent__FPvi', DATA, 7)]),
                                                (3, 7, 0, [('EndSoundEvent__FPvi', DATA, 7)]),
                                                (4, 7, -12, [])]:
            self.check('sound_dispatch', case, (result & 0xffffffff, 88 if action == 4 else 44, events))

    def test_aems_sender_survives_soldier_query(self):
        def case(r):
            r.wr(DATA, 6, 0, 0, 88)
            r.wr(NODE, NVT)
            r.slot(NVT, 352, lambda: r.tracecall('soldier', r.rr(3)) or soldier)
            r.at('__10SoundEntry', lambda: r.rr(3))
            r.at('_._10SoundEntry', lambda: None)
            r.at('SendSoundEvent__FPvP10ISceneNodeR8CVector3',
                 lambda: r.tracecall('send', r.rr(3), r.rr(4)) or 7)
            stack, slots = r.script([1, DATA, 0, 1, 0, 0x3f000000])
            r.call('BIFunc_AEMSEvent__FPPiPv', stack, NODE)
            self.assertEqual(r.rd(stack), slots)
            return r.rd(slots), r.trace

        for soldier in (0, NODE, RIGHT):
            with self.subTest(soldier=soldier):
                self.check('sound_dispatch', case, (7, [('soldier', NODE), ('send', DATA, NODE)]))
