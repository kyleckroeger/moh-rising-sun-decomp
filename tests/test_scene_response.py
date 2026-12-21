"""Original/native PowerPC checks for light blending, bump events and thrown response.

The draw list, virtual light position, math and memory helpers use fixed stubs.
"""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, OLD, NEW, LIGHT, TABLE, CTX, VIEW, LIST = [0x10100000 + i * 0x10000 for i in range(8)]


def volume(r, address, lights):
    p = address + 256
    r.wr(address + 32, len(lights), p)
    for kind, direction, color, intensity in lights:
        r.wr(p, kind)
        r.wf(p + 16, *direction, *color, intensity)
        p += 48


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SceneResponse(unittest.TestCase):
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

    def test_crossfade_ambient_color_direction_and_fallback(self):
        def execute(r):
            name = 'GetVolume__C19CLightVolumeManager'
            r.at('GetDefaultLightVolume__6CLight', lambda: NEW)
            r.at('sqrtf', r.sqrt)
            self.assertEqual(r.call(name, OBJ), NEW)
            r.wr(OBJ, OLD)
            self.assertEqual(r.call(name, OBJ), OLD)
            volume(r, OLD, [(1, (0, 0, 0), (1, 0, 0), 1), (2, (1, 0, 0), (0, 1, 0), 1)])
            volume(r, NEW, [(2, (0, 1, 0), (1, 0, 0), 1), (1, (0, 0, 0), (0, 0, 1), 0.5)])
            r.wr(OBJ, 0)
            r.wr(OBJ + 16, OLD)
            r.wf(OBJ + 20, 1, 2)
            result = r.call(name, OBJ)
            self.assertEqual(r.rd(result + 32), 4)
            lights = r.rd(result + 36)
            self.assertEqual(r.rf(lights + 28, 4), (0.5, 0, 0.25, 1))
            self.assertEqual(r.rf(lights + 48 + 28, 4), (0.5, 0.5, 0, 1))
            for axis in r.rf(lights + 48 + 16, 2):
                self.assertAlmostEqual(axis, 2**-0.5, places=6)
            self.assertEqual(r.rf(lights + 96 + 28, 4), (0, 0, 0, 0))
            return memory(r, lights, 240)

        self.check('lighting_LightVolumeBlend', execute)

    def test_fill_clamp_attenuation_and_empty_slots(self):
        def execute(r):
            def clear():
                r.u.mem_write(r.rr(3), bytes(r.rr(5)))
                return r.rr(3)

            r.at('memset', clear)
            r.at('sqrtf', r.sqrt)
            r.at('Clamp0to1__FRCf', lambda: r.fw(1, min(1, max(0, r.rf(r.rr(3), 1)[0]))))
            r.at('DistanceSquared__C8CVector3RC8CVector3',
                 lambda: r.fw(1, sum((x - y)**2 for x, y in zip(r.rf(r.rr(3)), r.rf(r.rr(4))))))
            name = 'SetLightBlock__6CLightP14BPDLightVolumeP12CDrawContextf'
            block = addr('g_MOHLightBlock')
            ambient = (1, (0, 0, 0), (0.5, 1, -1), 1)
            volume(r, NEW, [ambient, (2, (0, 1, 0), (1, 0, 0), 0.5)])
            r.fw(1, 2)
            r.call(name, NEW, 0)
            self.assertEqual(r.rf(block + 96, 4), (0.25, 0.5, 0, 1))
            self.assertEqual(r.rf(block + 48, 4), (0.5, 0, 0, 1))
            self.assertEqual(r.rf(block + 64, 4), (0.875, 1, 0, 1))
            self.assertEqual(r.rf(block + 80, 4), (0, 0, 0, 1))
            r.wr(CTX + 192, VIEW)
            r.wr(CTX + 240, LIST)
            r.wr(LIST, LIST + 32, 1, 1)
            r.wr(LIST + 32, LIGHT)
            r.wr(LIGHT, TABLE)
            r.wf(LIGHT + 200, 0, 255, 0)
            r.wf(LIGHT + 220, 2)
            r.slot(TABLE, 168, lambda: r.wf(r.rr(4), 1, 0, 0))
            r.fw(1, 0.5)
            r.call(name, NEW, CTX)
            self.assertEqual(r.rf(block + 32, 4), (1, 0, 0, 1))
            self.assertAlmostEqual(r.rf(block + 80, 4)[1], 0.75, places=5)
            self.assertEqual(r.rf(block + 80, 4)[3], 0.5)
            # A stronger ambient fill replaces the weaker directional slot.
            volume(r, NEW, [ambient, (2, (0, 1, 0), (1, 0, 0), 0.5),
                            (2, (1, 0, 0), (0, 1, 0), 0.5)])
            r.fw(1, 1)
            r.call(name, NEW, 0)
            self.assertEqual(r.rf(block + 48, 4), (0.875, 1, 0, 1))
            self.assertEqual(r.rf(block + 64, 4), (0, 0.5, 0, 1))
            return memory(r, block, 112)

        self.check('lighting_LightBlock', execute)

    def test_bump_event_categories(self):
        def execute(r):
            ids = (2, 13, 1, 5, 7, 25, -1, 99)
            categories = (0, 0, 1, 1, 2, 2, 2, None)
            results = []
            for left, a in zip(ids, categories):
                for right, b in zip(ids, categories):
                    value = r.call('BumpType__F7EClsnIdT0', left, right)
                    if None in (a, b):
                        self.assertEqual(value, 0xffffffff)
                    elif 2 in (a, b):
                        self.assertEqual(value, 191)
                    else:
                        self.assertEqual(value, 190 if a == b else 189)
                    results.append(value)
            return results

        self.check('scene_BumpType', execute)

    def test_thrown_reflection_restitution_and_friction(self):
        def execute(r):
            r.at('sqrtf', r.sqrt)
            r.wr(OBJ + 0x350, OLD)
            r.wr(OLD + 8, NEW)
            r.wr(NEW + 60, CTX, VIEW)
            r.wf(CTX + 8, 0.5)
            r.wf(VIEW + 8, 0.25)
            states = []
            for dt, flags, sound, z, result in [
                (0.5, 0x60000000, 0, -4, (8, 0, -4)),
                (1, 0x60000000, 1, -4, (4, 0, 1)),
                (1, 0x20000000, 1, -4, (8, 0, 4)),
                (1, 0x20000000, 0, -4, (0.03125, 0, 1)),
                (1, 0x60000000, 0, -0.01, (4, 0, 0)),
                (1, 0x60000000, 0, 4, (8, 0, 4)),
            ]:
                r.wr(OBJ + 0x394, flags, 0, sound)
                r.wf(OBJ + 0x320, 0, 0, 2)
                r.wf(OBJ + 0x190, 8, 0, z)
                r.fw(1, dt)
                self.assertEqual(r.call('Constrain__13CThrownObjectf', OBJ), 1)
                self.assertEqual(r.rf(OBJ + 0x190), result)
                self.assertEqual(r.rd(OBJ + 0x394), flags if z < 0 else flags & ~0x20000000)
                states.append(memory(r, OBJ, 0x3a4))
            return states

        self.check('bullets_ThrownConstrain', execute)
