"""Original/native PowerPC checks for model traversal, mesh bounds and camera planes."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, IMAGE, PART_A, PART_B, DATA, TABLE = [0x10100000 + i * 0x10000 for i in range(6)]


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class MeshFrustum(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def linked(self, name):
        path = native(name)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build the mesh and frustum units first')
        return Run(path)

    def test_basis_uses_both_parts(self):
        def basis(r, first, second):
            r.wr(OBJ, IMAGE)
            r.wr(IMAGE + 32, first, second)
            r.wf(PART_A + 108, -3, 1, -5, 1, 3, 11, 1, 1)
            r.wf(PART_B + 108, -1, -1, -1, 1, 9, 3, 3, 1)
            r.u.mem_write(DATA, b'\xa5' * 48)
            r.call('GetBasis__C11CStaticMeshR8CVector3N21', OBJ, DATA, DATA + 16, DATA + 32)
            return memory(r, DATA, 48)

        for a, b, half in [(PART_A, 0, (3, 5, 3)), (0, PART_B, (5, 2, 2)), (PART_A, PART_B, (6, 6, 4))]:
            actual = basis(self.linked('mesh_basis'), a, b)
            self.assertEqual(actual, basis(Run(), a, b))
            for i in range(3):
                expected = [0.0, 0.0, 0.0]
                expected[i] = half[i]
                self.assertEqual(struct.unpack_from('>3f', actual, 16 * i), tuple(expected))
                self.assertEqual(actual[16 * i + 12:16 * i + 16], b'\xa5' * 4)

    def test_shape_mask_and_empty_part(self):
        def clamp(r):
            r.wr(OBJ, IMAGE)
            r.wr(IMAGE + 32, 0, PART_B)
            r.wr(PART_B + 188, DATA, 2)
            # Two records, each followed by a 16-bit count, one mask byte and padding.
            r.wr(DATA, TABLE, 2, PART_A, PART_A + 0x100, 0x00020200)
            r.wr(DATA + 20, TABLE + 4, 1, PART_A + 0x200, 0x00010100, 0)
            trace(r, 'SetClampMode__Q24EAGL3TARQ24EAGL9ClampMode', 2)
            r.call('SetAllShapesClamped__11CStaticMesh', OBJ)
            return [row[1:] for row in r.trace]

        actual = clamp(self.linked('mesh_clamp'))
        self.assertEqual(actual, clamp(Run()))
        self.assertEqual(actual, [(PART_A, 0), (PART_A + 0x100 + 2 * 96, 0), (PART_A + 0x200 + 2 * 96, 0)])

    def test_mesh_release(self):
        def release(r):
            r.wr(OBJ, IMAGE)
            r.wr(IMAGE + 40, PART_A, PART_B)
            r.wr(PART_A, 1, TABLE)
            r.wr(PART_B, 2, TABLE)
            r.slot(TABLE, 8, lambda: r.tracecall('release', r.rr(3), r.rr(4)))
            r.wr(IMAGE + 64, DATA)
            r.wr(DATA, 1, DATA + 64)
            r.wr(DATA + 64 + 20, DATA + 128)
            r.wr(DATA + 128, DATA + 256, DATA + 256, DATA + 256)
            trace(r, '__builtin_delete', 1)
            r.call('_._11CStaticMesh', OBJ, 0)
            return r.trace, memory(r, IMAGE + 40, 8), r.rd(PART_B), r.rd(DATA + 84)

        actual = release(self.linked('mesh_dtor'))
        self.assertEqual(actual, release(Run()))
        self.assertEqual(actual[1:], (bytes(8), 1, 0))
        self.assertEqual(actual[0][-1], ('release', PART_A, 3))

    def test_quaternion_transform_round_trip(self):
        def build(r, q):
            r.wf(DATA, *q)
            r.wf(DATA + 16, 1.5, -2.25, 0.25, 0.75)
            r.u.mem_write(OBJ, b'\xa5' * 64)
            r.call('BuildQuatTrans__Q24EAGL9TransformPC6COORD4T1', OBJ, DATA, DATA + 16)
            return memory(r, OBJ, 64)

        def extract(r, matrix):
            r.u.mem_write(OBJ, matrix)
            r.u.mem_write(DATA, b'\xa5' * 32)
            r.at('sqrtf', r.sqrt)
            r.call('ExtractQuatTrans__CQ24EAGL9TransformP6COORD4T1', OBJ, DATA, DATA + 16)
            return r.rf(DATA, 4), r.rf(DATA + 16, 4)

        # Positive trace, a high diagonal on each axis, and a tie between the first two.
        for q in [(0, 0, 0, 1), (0.6, 0, 0, 0.8), (1, 0, 0, 0), (0, 1, 0, 0),
                  (0, 0, 1, 0), (0.5 ** 0.5, 0.5 ** 0.5, 0, 0)]:
            with self.subTest(q=q):
                matrix = build(self.linked('eagl_transform_quat'), q)
                self.assertEqual(matrix, build(Run(), q))
                rotation, translation = extract(self.linked('eagl_transform_extract'), matrix)
                self.assertEqual((rotation, translation), extract(Run(), matrix))
                self.assertEqual(translation, (1.5, -2.25, 0.25, 0.75))
                for actual, expected in zip(rotation, q):
                    self.assertAlmostEqual(actual, expected, places=6)

    def test_frustum_allocation(self):
        def create(r):
            def allocate():
                r.tracecall(r.text(r.rr(3)), r.rr(4), r.rr(5))
                return DATA

            r.u.mem_write(DATA, b'\xa5' * 304)
            r.at('DWI_alloc', allocate)
            result = r.call('Create__C11CVolFrustum', OBJ)
            return result, memory(r, DATA, 304), r.trace

        result, obj, calls = create(self.linked('volfrustum_create'))
        self.assertEqual((result, obj, calls), create(Run()))
        self.assertEqual(calls, [('source/volume/frustum.h:20', 304, 1024)])
        self.assertEqual(result, DATA)
        self.assertEqual(struct.unpack_from('>I', obj)[0], addr('_vt.11CVolFrustum'))
        for offset in [28, 44, 60, 76] + [92 + 32 * i for i in range(6)]:
            self.assertEqual(struct.unpack_from('>f', obj, offset)[0], 1)

    def test_ten_planes_preserve_padding(self):
        def setup(r, x, y):
            r.wr(addr('_7CScreen.m_sWidth'), 640)
            r.wr(addr('_7CScreen.m_sHeight'), 480)
            r.wf(IMAGE + 56, 0.25, 500.0, x, y)
            r.u.mem_write(OBJ, b'\xa5' * 320)
            r.at('sqrtf', r.sqrt)
            r.call('Set__8CFrustumRC7CCameraR7CScreenR9CViewport', OBJ, IMAGE, DATA, PART_A)
            return memory(r, OBJ, 320)

        for x, y in ((1.5, 0.5), (0.75, 1.25), (1.0, 1.0)):
            actual = setup(self.linked('frustum_set'), x, y)
            self.assertEqual(actual, setup(Run(), x, y))
            for i in range(10):
                normal = struct.unpack_from('>3f', actual, i * 32)
                self.assertAlmostEqual(sum(v * v for v in normal), 1.0, places=5)
                distance = struct.unpack_from('>f', actual, i * 32 + 16)[0]
                self.assertEqual(distance, [-0.25, 500.0][i] if i < 2 else 0.0)
                self.assertEqual(actual[i * 32 + 12:i * 32 + 16], b'\xa5' * 4)
                self.assertEqual(actual[i * 32 + 20:i * 32 + 32], b'\xa5' * 12)
