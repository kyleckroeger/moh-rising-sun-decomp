"""GR8E69 compartment initialization under Unicorn with isolated loader and scene calls."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, memory, native

(OBJ, IMAGE, VT, HEADER, MAIN, TEXTURES, FILE, PARTS, BLOCK, PARTITION, RTC, SHAPES,
 MODELS, LOADERS, LOADER, DYNAMIC, MODEL, GROUPS, ANIMS, ANIM, PRIMERS, BINDS, SYMBOLS,
 INSTANCES, SWAPS, SWAP, VARIABLE) = [0x10100000 + i * 0x10000 for i in range(27)]


def run(r, *, detail=False, texture=False, model=False, material=False, skip=False,
        rtc=RTC, swap=None, second_model=False, group=1, binding=FILE + 96):
    r.string_stubs()
    r.wr(OBJ + 0xa8, IMAGE)
    r.wr(IMAGE, 9, 4096, MAIN if detail else 0, 17 if detail else 0)
    r.wr(IMAGE + 20, TEXTURES if texture else 0)
    r.wr(IMAGE + 28, TEXTURES if swap else 0)
    r.wr(IMAGE + 36, SWAPS if swap else 0)
    r.wr(SWAPS, 1, SWAP, 52)
    r.cstring(SWAP, swap or '')
    r.cstring(SWAP + 4, str(group))
    r.wr(SWAP + 44, 0x01000000 if second_model else 0, -1)
    r.wr(IMAGE + 44, PARTS if model else 0)
    r.wr(IMAGE + 52, INSTANCES if detail else 0)
    r.wr(IMAGE + 60, ANIMS if material else 0)
    r.wr(IMAGE + 68, PRIMERS if material else 0, 0, PARTITION, 2048 if detail else 0)
    r.wr(IMAGE + 2048 + 4, 512)
    r.wr(TEXTURES, 1, FILE, 44)
    r.wr(FILE + 20, 28)
    if second_model:
        r.wr(PARTS, 2, BLOCK, 129, BLOCK + 256, 129)
    else:
        r.wr(PARTS, 1, BLOCK, 129)
    r.wr(MODEL, VARIABLE, 2 if second_model else 1)
    r.wr(VARIABLE + 12, binding)
    r.wr(VARIABLE + 28, FILE + 128)
    r.wr(MODEL + 156, 2, GROUPS + 32)
    r.wr(MODEL + 196, GROUPS)
    r.wr(GROUPS, 0x10001, 0x20001, 0x30001)
    r.wr(GROUPS + 32, GROUPS + 64, GROUPS + 80)
    r.cstring(GROUPS + 64, 'wall')
    r.cstring(GROUPS + 80, 'door')
    r.wr(ANIMS, 1, ANIM)
    r.wr(ANIM + 24, 0, 0, 6, 1)
    if detail:
        r.wr(INSTANCES, 1, INSTANCES + 16)
        r.wr(INSTANCES + 16, PARTS, 2, 7)
    r.wr(PRIMERS, 0, 2, 8, 0, 0, 0, 4)
    r.at('DWI_getallocid', lambda: 55)
    r.at('DWI_setallocid', lambda: r.tracecall('allocid', r.rr(3)))
    r.at('Init__10CCDBObjectP3CDB', lambda: r.tracecall('detail', r.rr(3), r.rr(4)))

    def stream():
        r.tracecall('stream', r.rr(4), r.rr(5))
        r.wr(r.rr(3), VT, r.rr(4), r.rr(5), 0)
        return r.rr(3)

    def pointer():
        r.tracecall('pointer', r.rr(4), r.rr(5))
        return bool(r.rr(5)) and not skip

    r.at('__Q29Serialize2InPcUi', stream)
    r.slot(VT, 16, lambda: r.tracecall('read', r.rr(4), r.rr(5), r.rr(6)))
    r.slot(VT, 24, pointer)
    r.slot(VT, 32, lambda: r.tracecall('start', r.rr(4), r.rr(5), r.rr(6)))
    r.slot(VT, 40, lambda: r.tracecall('finish', r.rr(4)))
    r.at('__builtin_new', lambda: HEADER)
    r.at('__builtin_delete', lambda: r.tracecall('delete', r.rr(3)))
    r.at('__ls__FRQ29Serialize3AnyRP12Serializable', lambda: r.tracecall('object', r.rr(4)))

    def reserve(buffer, stride):
        def allocate():
            r.tracecall('reserve', r.rr(3), r.rr(4))
            r.wr(r.rr(3), buffer, buffer, 0, buffer + stride * r.rr(4))
        return allocate

    prefix = 'reserve__Q24_STLt6vector2Z'
    for kind, buffer, stride in [('9AnimShape', SHAPES, 60), ('PQ24EAGL5Model', MODELS, 4),
                                 ('Q34EALA8Resourcet7Pointer1ZQ24EALA10EAGLLoader', LOADERS, 4),
                                 ('Pv', BINDS + 16, 4)]:
        r.at(prefix + kind + 'ZQ24_STLt9allocator1Z' + kind + 'Ui', reserve(buffer, stride))

    def shape():
        r.cstring(r.rr(3), 'LEAF')
        r.wr(r.rr(3) + 36, r.rr(4))
        return r.rr(3)

    def copy():
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), 60))
        return r.rr(3)

    r.at('__9AnimShapeR9ShapeFile', shape)
    r.at('__9AnimShapeRC9AnimShape', copy)
    r.at('_._9AnimShape', lambda: None)
    r.at('SHAPE_name', lambda: r.u.mem_write(r.rr(5), b'LEAF'))
    r.at('GetRegisteredVar__Q24EAGL13DynamicLoaderPCcRb', lambda: r.wr(r.rr(4), 0))
    r.at('RegisterVar__Q24EAGL13DynamicLoaderPCcPv',
         lambda: r.tracecall('register', r.text(r.rr(3)), r.rr(4)))
    r.at('RegisterShapes__Q24EAGL13DynamicLoaderPc', lambda: r.tracecall('shapes', r.rr(3)))
    r.at('UnRegisterShapes__Q24EAGL13DynamicLoaderPc', lambda: r.tracecall('remove', r.rr(3)))

    def relocate():
        r.tracecall('relocate', r.rr(3), r.rd(r.rr(4)))
        r.wr(r.rr(4) + 4, BLOCK + 512)
        return 1

    def load():
        r.tracecall('load', r.rr(4), r.rr(5), r.rr(6), r.rr(7))
        r.wr(r.rr(3), LOADER)
        r.wr(LOADER, 1, 0, DYNAMIC)

    # The optional first model has no groups. Only the second model owns the swap.
    model_addresses = iter((MODEL + 512, MODEL) if second_model else (MODEL,))

    def lookup():
        r.tracecall('lookup', r.rr(3), r.text(r.rr(4)), r.rd(r.rr(5)))
        r.wr(r.rr(6) + 8, next(model_addresses))
        return 1

    r.at('GetRelocationTable__C8CRtcFileR15RelocationTable', relocate)
    r.at('LoadFromMemory__Q24EALA10EAGLLoaderPvUiT1PCc', load)
    r.at('GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol', lookup)
    r.at('Release__Q24EAGL13DynamicLoader', lambda: r.tracecall('release', r.rr(3)))
    r.at('InitGeomExt__12CCompartmentP13PartitionNode', lambda: r.tracecall('geometry', r.rr(3), r.rr(4)))
    r.at('InitInstances__12CCompartmentP8CRtcFile', lambda: r.tracecall('instances', r.rr(3), r.rr(4)))

    def targets():
        r.tracecall('targets', r.rr(4), r.text(r.rr(5)))
        r.wr(r.rr(3), 0, 1, 4, FILE, 0)

    r.at('GetTARList__CQ24EAGL5ModelPCc', targets)
    r.at('__Q44EAGL5Model10ModelShape12TAR_iteratorPPciiiPQ212EAGLInternal8BitField', lambda: None)
    r.at('__ml__CQ44EAGL5Model10ModelShape12TAR_iterator', lambda: FILE + 80)
    r.at('RegisterTAR__9AnimShapeRQ24EAGL3TAR', lambda: r.tracecall('bind', r.rr(3), r.rr(4)))

    def format_name():
        spec = r.text(r.rr(4))
        args = (r.text(r.rr(5)), r.rr(6)) if '%d' in spec else (r.text(r.rr(5)),)
        r.cstring(r.rr(3), spec % args)

    variables = iter((VARIABLE, VARIABLE + 32, VARIABLE + 16))

    def texture_variable():
        name = r.text(r.rr(5))
        r.tracecall('texture', name)
        if second_model:
            r.tracecall('table', r.rr(4))
            # A valid binding, the end iterator, then a read-only variable.
            r.wr(r.rr(3), next(variables))
        else:
            r.wr(r.rr(3), VARIABLE)

    r.at('Init__9AnimShapeR9ShapeFile', shape)
    r.at('StepToNextFrame__9AnimShape',
         lambda: r.tracecall('step', r.rr(3), memory(r, r.rr(3) + 5, 1)))
    r.at('atoi', lambda: int(r.text(r.rr(3))))
    r.at('find_first__CQ34EAGL5Model13VariableTablePCc', texture_variable)

    def modifiable():
        r.tracecall('modifiable', r.rr(3))
        return r.rr(3) == VARIABLE

    r.at('IsModifiable__CQ34EAGL5Model8Variable', modifiable)

    def find():
        r.tracecall('variable', r.text(r.rr(5)), r.rr(6), r.rr(7))
        r.wr(r.rr(4), MODEL + (4 if r.text(r.rr(5)).startswith('MOHMatrix::wall') else 8))

    r.at('BuildSymbolLookup__12CCompartment', lambda: r.wr(OBJ + 56, SYMBOLS))
    r.at('DWI_alloc', lambda: BINDS)
    r.at('_GetGeomRangeEnd__FRC11PrimerTablei', lambda: 2)
    r.at('sprintf', format_name)
    r.at('GetVariableFromSymbolLookup__H1ZPv_12CCompartmentRX01PCcT2i_v', find)
    r.call('Init__12CCompartmentP8CRtcFile', OBJ, rtc)
    return (r.trace, memory(r, OBJ, 300), memory(r, IMAGE, 84), r.rd(LOADER),
            memory(r, GROUPS, 12), r.rd(BINDS + 16), r.rd(BINDS + 20))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class CompartmentSetup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, **options):
        path = native('geometry_compartment')
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build geometry_compartment first')
        original = run(Run(), **options)
        self.assertEqual(original, run(Run(path), **options))
        return original

    def test_empty_tables(self):
        calls, obj, *_ = self.check()
        self.assertIn(('start', IMAGE, 84, 4), calls)
        self.assertIn(('object', IMAGE + 76), calls)
        self.assertEqual(obj[180:184], (1).to_bytes(4, 'big'))
        self.assertEqual(calls[-1], ('allocid', 55))

    def test_detail_and_instances(self):
        calls = self.check(detail=True, skip=True)[0]
        self.assertIn(('detail', OBJ + 112, IMAGE + 2048), calls)
        self.assertIn(('stream', IMAGE, 3584), calls)
        self.assertIn(('shapes', MAIN), calls)
        self.assertIn(('instances', OBJ, RTC), calls)

    def test_nested_instance_stream(self):
        calls = self.check(detail=True)[0]
        self.assertIn(('start', INSTANCES + 16, 96, 4), calls)
        self.assertIn(('start', PARTS, 12, 4), calls)
        self.assertIn(('start', BLOCK, 256, 128), calls)
        for i in (0, 1):
            base = INSTANCES + 32 + 80 * i
            self.assertIn(('read', base + 68, 4, 1), calls)
            self.assertNotIn(('read', base + 72, 4, 1), calls)

    def test_shape_and_model(self):
        for rtc in (0, RTC):
            with self.subTest(rtc=rtc):
                calls, _, _, refs, flags, *_ = self.check(model=True, texture=True, rtc=rtc)
                self.assertIn(('start', FILE, 128, 128), calls)
                self.assertIn(('start', BLOCK, 256, 128), calls)
                self.assertIn(('register', 'shape_LEAF', FILE + 28), calls)
                self.assertIn(('load', BLOCK, 129, BLOCK + 512 if rtc else 0, 0), calls)
                self.assertIn(('geometry', OBJ, PARTITION), calls)
                self.assertIn(('remove', FILE), calls)
                self.assertIn(('bind', SHAPES, FILE + 80), calls)
                self.assertEqual(refs, 1)
                self.assertEqual(flags.hex(), '000100010002000000030000')

    def test_texture_swap(self):
        for tag in ('LEAF', 'BARK'):
            calls = self.check(model=True, swap=tag)[0]
            if tag == 'LEAF':
                self.assertIn(('step', SHAPES, b'O'), calls)
                self.assertEqual([c[1] for c in calls if c[0] == 'texture'],
                                 ['TAR::VId_0::door::Texture' + suffix for suffix in ('', '1', '2')])
                self.assertEqual(calls.count(('bind', SHAPES, FILE + 96)), 3)
            else:
                self.assertFalse(any(c[0] in ('step', 'texture', 'bind') for c in calls))

    def test_texture_swap_second_model(self):
        calls = self.check(model=True, swap='LEAF', second_model=True)[0]
        self.assertEqual([c[1] for c in calls if c[0] == 'texture'],
                         ['TAR::VId_0::door::Texture' + suffix for suffix in ('', '1', '2')])
        self.assertEqual([c[1] for c in calls if c[0] == 'table'], [MODEL] * 3)
        self.assertEqual([c for c in calls if c[0] in ('modifiable', 'bind')],
                         [('modifiable', VARIABLE), ('bind', SHAPES, FILE + 96), ('modifiable', VARIABLE + 16)])

    def test_texture_swap_missing_group(self):
        for group in (-1, 2):
            with self.subTest(group=group):
                calls = self.check(model=True, swap='LEAF', group=group)[0]
                self.assertEqual([c[1] for c in calls if c[0] == 'texture'],
                                 ['TAR::VId_0::%s::Texture' + suffix for suffix in ('', '1', '2')])

    def test_texture_swap_no_binding(self):
        calls = self.check(model=True, swap='LEAF', second_model=True, binding=0)[0]
        self.assertEqual([c for c in calls if c[0] in ('modifiable', 'bind')],
                         [('modifiable', VARIABLE), ('modifiable', VARIABLE + 16)])

    def test_material_range(self):
        calls, _, _, _, _, first, second = self.check(model=True, material=True)
        self.assertIn(('start', PRIMERS, 52, 4), calls)
        self.assertIn(('read', PRIMERS + 24, 4, 1), calls)
        self.assertIn(('variable', 'MOHMatrix::wall::MatAnim6', 0, 0), calls)
        self.assertIn(('variable', 'MOHMatrix::door::MatAnim6', 0, 0), calls)
        self.assertIn(('delete', SYMBOLS), calls)
        self.assertEqual((first, second), (MODEL + 4, MODEL + 8))
