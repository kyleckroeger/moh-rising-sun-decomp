"""Original and rebuilt PowerPC volume checks with deterministic joint and line stubs."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, DATA, OWNER, WORLD, JOINTS, BOXES, OUTPUT = [0x10100000 + i * 0x10000 for i in range(7)]


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class VolumeBounds(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, action, *args):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        actual = action(Run(path), *args)
        self.assertEqual(actual, action(Run(), *args))
        return actual

    def test_rotated_box_and_reversed_endpoints(self):
        def bounds(r, kind):
            r.u.mem_write(OUTPUT, b'\xa5' * 32)
            if kind == '7CVolBox':
                r.wf(OBJ + 4, 2, 3, 4)
                r.wf(OBJ + 16, 0, -1, 0, 1, 0, 0, 1, 1, -1, 0, 0, 1, 10, 20, 30)
            else:
                r.wf(OBJ + 12, 2, 5, -7, 3, 1, 1, 8, 3)
            r.call('GetExtents__C' + kind + 'R8CVector3T1', OBJ, OUTPUT, OUTPUT + 16)
            return memory(r, OUTPUT, 32)

        for unit, kind, lo, hi in [
            ('box', '7CVolBox', (6, 18, 27), (14, 22, 33)),
            ('fiber', '9CVolFiber', (1, -7, 3), (5, 8, 3)),
            ('capsule', '11CVolCapsule', (-1, -9, 1), (7, 10, 5)),
        ]:
            with self.subTest(unit=unit):
                buf = self.check('geometry_' + unit, bounds, kind)
                self.assertEqual(struct.unpack_from('>3f', buf), lo)
                self.assertEqual(struct.unpack_from('>3f', buf, 16), hi)
                self.assertEqual(buf[12:16] + buf[28:], b'\xa5' * 8)

    def test_joint_boxes_allocate_reuse_and_replace(self):
        def transform(r, existing, count):
            vt = addr('_vt.7CVolBox')
            r.wr(OBJ + 36, DATA if count else 0, OUTPUT + 8 if existing else 0, existing, OWNER)
            r.wr(OUTPUT, existing)
            for i in range(existing):
                r.wr(OUTPUT + 8 + 80 * i, vt)
            r.wr(DATA, count << 8)
            for i in range(count):
                r.wr(DATA + 72 + 76 * i, DATA + 0x200 + i)
            r.wr(WORLD, 100)
            r.wr(JOINTS, 10)
            r.wr(JOINTS + 64, 20)

            def joint():
                r.tracecall('joint', r.rr(3), r.rr(4))
                r.rw(3, 1 - (r.rr(4) - DATA - 0x200))

            def copy():
                r.wr(r.rr(3), r.rd(r.rr(4)))

            def box():
                r.wr(r.rr(3) + 4, r.rr(4) - DATA)

            def apply():
                r.wr(r.rr(3) + 4, r.rd(r.rr(4) + 4) + r.rd(r.rr(5)))

            r.at('__as__7CMatrixRC7CMatrix', copy)
            r.at('FindJoint__CQ34EALA9Character8SkeletonPCc', joint)
            r.at('TibToMOHFL__7CMatrix', lambda: r.wr(r.rr(3), r.rd(r.rr(3)) + 1))
            r.at('GetVolumeBox__CQ34EALA9Character12CollisionBox', box)
            r.at('TransformedCopy__7CVolBoxRC7IVolumeRC7CMatrix', apply)
            r.slot(vt, 24, apply)
            r.slot(vt, 8, lambda: r.tracecall('destroy', r.rr(3)))
            trace(r, '__builtin_vec_delete', 1)
            trace(r, 'DWI_alloc', 3, BOXES)
            r.call('TransformSubVols__15CAnimatedVolumePC7CMatrixUiRC7CMatrix', OBJ, JOINTS, 2, WORLD)
            dst = r.rd(OBJ + 40)
            return (r.trace, r.rd(OBJ + 32), dst, r.rd(OBJ + 44),
                    [r.rd(dst + 80 * i + 4) for i in range(count)])

        for old, count in [(0, 0), (0, 2), (2, 2), (2, 1)]:
            calls, flag, dst, size, values = self.check('geometry_animated_volume', transform, old, count)
            self.assertEqual((flag, size), (1, count))
            self.assertEqual(values, [125, 191][:count])
            if old == count:
                self.assertEqual(dst, OUTPUT + 8 if old else 0)
                self.assertTrue(all(row[0] == 'joint' for row in calls))
            else:
                self.assertEqual(dst, BOXES + 8)
                self.assertEqual(next(c[2:] for c in calls if c[0] == 'DWI_alloc'), (8 + count * 80, 1024))
                if old:
                    self.assertEqual(calls[:3], [('destroy', OUTPUT + 88), ('destroy', OUTPUT + 8),
                                                  ('__builtin_vec_delete', OUTPUT)])

    def test_frustum_planes_clip_fallback_and_radius(self):
        def setup(r, params):
            def intersect():
                ray = r.rr(4)
                r.tracecall('corner', r.rr(3), r.rf(ray), r.rf(ray + 16), r.rf(ray + 32))
                r.wf(r.rr(5), 3, 4, 0)
                r.rw(3, 1)

            r.wf(OBJ + 16, 1, 2, 3)
            r.at('sqrtf', r.sqrt)
            r.at('FindIntersection__FRC6CPlaneRC6CLine3R8CVector3', intersect)
            for i, x in enumerate(params, 1):
                r.fw(i, x)
            r.call('Set__11CVolFrustumffff', OBJ)
            return r.trace, memory(r, OBJ, 304)

        for params, expected in [((2, 3, 1, 7), (2, 3, 1, 7)), ((0, 0, -1, -5), (.1, .1, .1, 1.1))]:
            calls, out = self.check('geometry_frustum', setup, params)
            self.assertEqual(calls[0][1:3], (OBJ + 112, (1, 2, 3)))
            for got, want in zip(struct.unpack_from('>4f', out, 276), expected):
                self.assertAlmostEqual(got, want)
            middle = (expected[2] + expected[3]) / 2
            self.assertAlmostEqual(struct.unpack_from('>f', out, 52)[0], middle)
            radius = (9 + (4 - middle) ** 2) ** .5
            self.assertAlmostEqual(struct.unpack_from('>f', out, 272)[0], radius, places=5)
