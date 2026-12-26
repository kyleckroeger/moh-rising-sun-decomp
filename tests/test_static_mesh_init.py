"""Compare isolated GR8E69 static mesh initialization with its native reconstruction."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

(OBJ, IMAGE, VT, ROOT, ENTRY, SHAPES, NAMES, FILE, BLOCK, LOADER, DYNAMIC, MODEL,
 GROUP, VAR, MATERIAL, TABLE, VECTOR, HEAP) = [0x10100000 + i * 0x10000 for i in range(18)]


def run(r, *, nodes=0, model=False, texture=False, material=None, stream_blocks=True):
    r.string_stubs()
    r.wr(OBJ, IMAGE, 1, 1, ENTRY + 20, 11, 12)
    r.wr(IMAGE, 99, 4096, NAMES, 12, BLOCK if model else 0, 129 if model else 0)
    r.wr(IMAGE + 32, 0, 0xdeadbeef)
    r.wr(IMAGE + 48, nodes, 3, 4, 5, TABLE if material else 0)
    r.wr(addr('g_animShapesMap') + 4, ROOT)
    r.wr(ROOT + 4, ENTRY)
    r.wr(ENTRY + 16, IMAGE, SHAPES, SHAPES, 0, SHAPES + 60)
    r.wr(NAMES, int(texture))
    r.cstring(NAMES + 4, 'leaf.shp')
    r.wr(TABLE, 1, MATERIAL)
    r.wr(MATERIAL + 24, 0, 0, 7, 2)
    r.wr(MODEL, VAR, 1)
    r.wr(MODEL + 156, 1, GROUP)
    r.wr(GROUP, GROUP + 16)
    r.cstring(GROUP + 16, 'leaves')
    r.wr(VAR + 12, VAR + 128)
    r.at('RegisterAllTextures__11CStaticMesh', lambda: r.tracecall('register'))

    def stream():
        r.tracecall('stream', r.rr(4), r.rr(5))
        r.wr(r.rr(3), VT, r.rr(4), r.rr(5), 0)
        return r.rr(3)

    def pointer():
        r.tracecall('pointer', r.rr(4), r.rr(5))
        return bool(r.rr(5)) and stream_blocks

    r.at('__Q29Serialize2InPcUi', stream)
    r.slot(VT, 16, lambda: r.tracecall('read', r.rr(4), r.rr(5), r.rr(6)))
    r.slot(VT, 24, pointer)
    r.slot(VT, 32, lambda: r.tracecall('start', r.rr(4), r.rr(5), r.rr(6)))
    r.slot(VT, 40, lambda: r.tracecall('finish', r.rr(4)))
    allocations = iter((HEAP, HEAP + 128))
    r.at('__builtin_new', lambda: next(allocations))
    r.at('__builtin_delete', lambda: r.tracecall('delete', r.rr(3)))
    r.at('TLT_LoadFileFromLevelBigFile__FPCcPi', lambda: FILE)

    def shape():
        r.tracecall('texture', r.rr(4))
        r.cstring(r.rr(3), 'LEAF')
        r.wr(r.rr(3) + 36, r.rr(4))
        return r.rr(3)

    def copy():
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), 60))
        return r.rr(3)

    r.at('__9AnimShapeR9ShapeFile', shape)
    r.at('__9AnimShapeRC9AnimShape', copy)
    r.at('_._9AnimShape', lambda: None)
    r.at('SHAPE_name', lambda: r.cstring(r.rr(5), 'LEAF'))
    r.at('GetRegisteredVar__Q24EAGL13DynamicLoaderPCcRb', lambda: r.wr(r.rr(4), 1))
    r.at('UnRegisterVar__Q24EAGL13DynamicLoaderPCc', lambda: r.tracecall('remove', r.text(r.rr(3))))

    def load():
        r.tracecall('load', r.rr(4), r.rr(5), r.rr(6))
        r.wr(r.rr(3), LOADER)
        r.wr(LOADER, 1, 0, DYNAMIC)

    def lookup():
        r.tracecall('lookup', r.rr(3), r.text(r.rr(4)), r.rd(r.rr(5)))
        r.wr(r.rr(6) + 8, MODEL)
        return 1

    r.at('TLT_GetRelocationTable__Fi', lambda: BLOCK + r.rr(3))
    r.at('LoadFromMemory__Q24EALA10EAGLLoaderPvUiT1PCc', load)
    r.at('GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol', lookup)
    r.at('Release__Q24EAGL13DynamicLoader', lambda: r.tracecall('release', r.rr(3)))

    def targets():
        r.tracecall('targets', r.rr(4), r.text(r.rr(5)))
        r.wr(r.rr(3), 0, 1, 4, FILE, 0)

    r.at('GetTARList__CQ24EAGL5ModelPCc', targets)
    r.at('__Q44EAGL5Model10ModelShape12TAR_iteratorPPciiiPQ212EAGLInternal8BitField', lambda: None)
    r.at('__ml__CQ44EAGL5Model10ModelShape12TAR_iterator', lambda: FILE + 80)
    r.at('RegisterTAR__9AnimShapeRQ24EAGL3TAR', lambda: r.tracecall('bind', r.rr(3), r.rr(4)))

    def format_name():
        r.cstring(r.rr(3), r.text(r.rr(4)) % (r.text(r.rr(5)), r.rr(6)))

    def variable():
        r.tracecall('variable', r.rr(4), r.text(r.rr(5)))
        r.wr(r.rr(3), VAR + 16 if material == 'missing' else VAR)

    r.at('DWI_alloc', lambda: VECTOR)
    r.at('sprintf', format_name)
    r.at('find_first__CQ34EAGL5Model13VariableTablePCc', variable)
    r.at('IsModifiable__CQ34EAGL5Model8Variable', lambda: material == 'writable')
    r.at('Orthonormalize__7CMatrix', lambda: r.tracecall('node', r.rr(3)))
    r.call('Init__11CStaticMesh', OBJ)
    return (r.trace, memory(r, OBJ, 24), memory(r, IMAGE, 80), r.rd(LOADER),
            r.rd(ENTRY + 24), r.rd(MATERIAL + 20), r.rd(HEAP + 128))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class StaticMeshInit(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, **options):
        path = native('staticmesh')
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build staticmesh first')
        original = run(Run(), **options)
        self.assertEqual(original, run(Run(path), **options))
        return original

    def test_node_stride_and_empty_parts(self):
        calls, obj, image, *_ = self.check(nodes=2)
        self.assertIn(('start', IMAGE, 240, 4), calls)
        self.assertEqual([c[1] for c in calls if c[0] == 'node'], [IMAGE + 80, IMAGE + 160])
        self.assertEqual(obj[16:24], b'\xff' * 8)
        self.assertEqual(image[32:40], bytes(8))

    def test_model_and_texture(self):
        calls, _, _, refs, end, _, _ = self.check(model=True, texture=True)
        self.assertIn(('start', NAMES, 128, 128), calls)
        self.assertIn(('start', BLOCK, 256, 128), calls)
        self.assertIn(('load', BLOCK, 129, BLOCK + 3), calls)
        self.assertIn(('lookup', DYNAMIC, 'Model', 0), calls)
        self.assertIn(('remove', 'shape_LEAF'), calls)
        self.assertIn(('bind', SHAPES, FILE + 80), calls)
        self.assertEqual((refs, end), (1, SHAPES + 60))

    def test_skipped_blocks(self):
        calls = self.check(model=True, stream_blocks=False)[0]
        self.assertEqual([c for c in calls if c[0] == 'start'], [('start', IMAGE, 80, 4)])

    def test_material_variables(self):
        for mode in ('writable', 'readonly', 'missing'):
            with self.subTest(mode=mode):
                calls, _, _, _, _, vector, matrix = self.check(model=True, material=mode)
                self.assertIn(('start', MATERIAL, 68, 4), calls)
                self.assertIn(('read', MATERIAL + 92, 4, 1), calls)
                self.assertIn(('variable', MODEL, 'MOHMatrix::leaves::MatAnim7'), calls)
                self.assertEqual(vector, VECTOR)
                self.assertEqual(matrix, VAR + 128 if mode == 'writable' else 0)
