"""Isolated PowerPC tests for the single-draw buffers. GPU calls are stubbed."""
import unittest
from itertools import product

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, MODEL, GEO, VAR, METHOD, LIST, DATA = [0x10100000 + i * 0x10000 for i in range(7)]
SETUP = 'SetUpGeoPrim__Q24EAGL9DrawArrayi'
DRAW = 'Draw__Q24EAGL12DynamicModel'
WAIT = 'WaitForDrawsToComplete__Q24EAGL22RenderContextExtension'
KINDS = [('gouraud', '11DrawGouraud', 12), ('textured', '12DrawTextured', 16)]


def array(r, base, primitive=0x90, editing=False):
    r.wr(base, primitive, MODEL, GEO, VAR, 3, 0, editing, 0, 6, 4, 6, -1, 2, 0, LIST)
    r.wr(LIST, -1)
    r.wr(GEO, METHOD, 0)
    r.wr(METHOD, 0, METHOD + 32, METHOD + 64)
    r.wr(METHOD + 32, DATA, DATA + 32, DATA + 64, 0)
    r.wr(METHOD + 64, 12, 4, 8)
    for i, name in enumerate(['position', 'colour', 'uv']):
        r.cstring(DATA + 32 * i, name)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SingleDraw(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def linked(self, unit, *dependencies):
        path = native('eagl_' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build the draw units first')
        r = Run(path)
        for name in dependencies:
            # Additional exact fragments retain their original entry points.
            linked = ppc.Elf32((native('eagl_' + name) / 'compiled.elf').read_bytes())
            for s in linked.sections:
                if s['flags'] & 2 and s['size']:
                    data = bytes(s['size']) if s['type'] == 8 else linked.contents(s)
                    r.u.mem_write(s['address'], data)
        return r

    def test_lifecycle(self):
        r = self.linked('draw_array', 'draw_geometry')
        array(r, OBJ)
        allocations = []

        def alloc():
            allocations.append((r.rr(3), r.text(r.rr(4)) if r.rr(4) else None))
            return [MODEL, LIST, VAR][len(allocations) - 1]

        r.wr(addr('_12EAGLInternal.EAGLMalloc'), r.callback(0x80001900, alloc))
        r.wr(addr('_12EAGLInternal.EAGLFree'),
             r.callback(0x80001904, lambda: r.tracecall('free', r.rr(3), r.rr(4))))
        r.at('__Q24EAGL12DynamicModel', lambda: r.rr(3))
        trace(r, 'AddGeoPrim__Q24EAGL12DynamicModelPQ24EAGL7GeoPrim', 2)
        trace(r, '_._Q24EAGL12DynamicModel', 2)
        r.wr(LIST, 0)
        r.call('__Q24EAGL9DrawArray', OBJ)
        self.assertEqual((r.rd(OBJ), r.rd(LIST)), (0xb8, 0xffffffff))
        self.assertEqual(r.call('SetGeoPrim__Q24EAGL9DrawArrayPQ24EAGL7GeoPrim', OBJ, GEO), 1)
        self.assertEqual(allocations, [(88, None), (260, None), (40, 'mUserVarData')])
        self.assertEqual((r.rd(VAR), r.rd(OBJ + 12), r.rd(OBJ + 16)), (36, VAR + 4, 3))
        for i in range(3):
            self.assertEqual(r.rd(VAR + 12 * (i + 1)), 0xffffffff)
        r.call('_._Q24EAGL9DrawArray', OBJ, 1)
        self.assertEqual(r.trace[1:], [('free', VAR, 40), ('_._Q24EAGL12DynamicModel', MODEL, 3),
                                       ('free', LIST, 260), ('free', OBJ, 60)])

    def test_single_draw_construction_and_deletion(self):
        for kind, symbol, offset in KINDS:
            with self.subTest(kind=kind):
                r = self.linked(kind + '_lifetime')
                base = OBJ + offset
                textured = kind == 'textured'
                size = 220 if textured else 200
                state = OBJ + (144 if textured else 124)
                method = 'rm_SingleDrawTexture' if textured else 'rm_SingleDrawGouraud'
                blocks = iter([MODEL, LIST])

                def allocate():
                    r.tracecall('alloc', r.rr(3), r.rr(4))
                    return next(blocks)

                def matrix():
                    r.tracecall('lookup', r.text(r.rr(3)))
                    r.wr(r.rr(4), 1)
                    return DATA

                r.wr(addr('_12EAGLInternal.EAGLMalloc'), r.callback(0x80001900, allocate))
                r.wr(addr('_12EAGLInternal.EAGLFree'),
                     r.callback(0x80001904, lambda: r.tracecall('free', r.rr(3), r.rr(4))))
                r.at('GetRegisteredVar__Q24EAGL13DynamicLoaderPCcRb', matrix)
                r.at('__Q24EAGL12DynamicModel', lambda: r.rr(3))
                r.at('__Q24EAGL12GeoPrimState', lambda: r.rr(3))
                trace(r, '_._Q24EAGL12DynamicModel', 2)
                trace(r, '_._Q24EAGL12GeoPrimState', 2)
                r.u.mem_write(OBJ, b'\xa5' * size)
                r.call('__Q24EAGL' + symbol, OBJ)
                self.assertEqual(r.trace, [('alloc', 88, 0), ('alloc', 260, 0),
                                           ('lookup', 'EAGL::ViewPort::gpModelViewMatrix')])
                self.assertEqual(memory(r, OBJ, offset), bytes(offset))
                self.assertEqual(r.rd(base + 60), 0x98 if textured else 0xb8)
                self.assertEqual(r.rd(base + 64), addr(method))
                self.assertEqual((r.rd(base + 80), r.rd(base + 84)), (1, DATA))
                sizes = [2304, 768] + ([1536] if textured else [])
                for i, length in enumerate(sizes):
                    block = VAR + i * 4096
                    r.wr(block, length)
                    r.wr(OBJ + 4 * i, block + 4)
                r.call('_._Q24EAGL' + symbol, OBJ, 1)
                expected = [('free', VAR + i * 4096, length + 4) for i, length in enumerate(sizes)]
                expected += [('_._Q24EAGL12GeoPrimState', state, 2),
                             ('_._Q24EAGL12DynamicModel', MODEL, 3),
                             ('free', LIST, 260), ('free', OBJ, size)]
                self.assertEqual(r.trace[3:], expected)

    def test_single_draw_initialization(self):
        def initialize(r, textured, offset, symbol, missing):
            base = OBJ + offset
            state = OBJ + (144 if textured else 124)
            primitive = 0x98 if textured else 0xb8
            r.wr(base - 4, 99)
            r.wr(base + 4, MODEL)
            r.wr(base + 60, primitive, METHOD)
            r.wr(addr('_Q24EAGL8ViewPort.gpModelViewProjectionMatrix'), LIST)
            bindings = [('State', state, 0), ('Colours', DATA + 4100, 4),
                        ('Parameters', state + 60, 0), ('Coordinates', DATA + 4, 12),
                        ('MVMatrix', LIST, 0)]
            if textured:
                bindings.extend([('Texture', 0, 0), ('UV', DATA + 8196, 8)])
            r.wr(METHOD + 4, METHOD + 32)
            for i, (name, _, _) in enumerate(bindings):
                slot = METHOD + 256 + i * 32
                r.cstring(slot, 'Unused' if missing and i == 2 else name)
                r.wr(METHOD + 32 + i * 4, slot)
            r.wr(METHOD + 32 + len(bindings) * 4, 0)
            buffers = [DATA, DATA + 4096] + ([DATA + 8192] if textured else [])
            allocations = []

            def allocate():
                allocations.append((r.rr(3), r.text(r.rr(4))))
                return (buffers + [VAR])[len(allocations) - 1]

            r.wr(addr('_12EAGLInternal.EAGLMalloc'), r.callback(0x80001900, allocate))
            trace(r, 'SetPrimitiveType__Q24EAGL12GeoPrimStateQ24EAGL13PrimitiveType', 2)
            trace(r, 'AddGeoPrim__Q24EAGL12DynamicModelPQ24EAGL7GeoPrim', 2)
            r.string_stubs()
            self.assertEqual(r.call('Init__Q24EAGL' + symbol, OBJ), 1)
            self.assertEqual([v[0] for v in allocations],
                             [2308, 772] + ([1540] if textured else []) + [4 + 12 * len(bindings)])
            self.assertEqual((r.rd(base - 4), r.rd(base + 44), r.rd(base + 48)),
                             (0, 0xffffffff if missing else 2, 2 if textured else 0))
            for i, buf in enumerate(buffers):
                self.assertEqual(r.rd(OBJ + i * 4), buf + 4)
                self.assertEqual(r.rd(buf), allocations[i][0] - 4)
            for i, (_, value, stride) in enumerate(bindings):
                record = VAR + 4 + i * 12
                self.assertEqual((r.rd(record), r.rd(record + 4), r.rd(record + 8)),
                                 (0 if missing and i == 2 else value, stride, 0xffffffff))
            return allocations, r.trace, memory(r, OBJ, 220), memory(r, VAR, 88)

        for (kind, symbol, offset), missing in product(KINDS, (False, True)):
            with self.subTest(kind=kind, missing=missing):
                args = kind == 'textured', offset, symbol, missing
                original = initialize(Run(), *args)
                linked = self.linked(kind + '_init', 'draw_variable')
                self.assertEqual(original, initialize(linked, *args))

    def test_texture_flush_precedes_rebinding(self):
        for count in (0, 3):
            r = self.linked('textured_bind', 'draw_variable')
            base = OBJ + 16
            array(r, base)
            r.wr(OBJ + 12, count)
            r.cstring(DATA + 32, 'Texture')
            r.string_stubs()
            trace(r, SETUP, 2)
            r.at(DRAW, lambda: r.tracecall('draw', r.rd(GEO + 20)))
            r.wr(GEO + 20, 55)
            r.call('SetTexture__Q24EAGL12DrawTexturedPQ24EAGL3TAR', OBJ, DATA + 1024)
            self.assertEqual(r.trace, [(SETUP, base, 0), ('draw', 55)] if count else [])
            self.assertEqual(r.rd(OBJ + 12), 0)
            self.assertEqual((r.rd(GEO + 16), r.rd(GEO + 20)), (1, DATA + 1024))

    def test_binding_and_alignment(self):
        r = self.linked('draw_parameters', 'draw_variable')
        array(r, OBJ)
        r.at('strcmp', lambda: int(r.text(r.rr(3)) != r.text(r.rr(4))))
        r.at('PrintMessage__4EAGLiPCce', lambda: r.tracecall('alignment', r.text(r.rr(5)), r.rr(6)))
        r.cstring(DATA + 96, 'missing')
        for offset, expected in [(96, -1), (32, 1)]:
            status = r.call('SetParamName__Q24EAGL9DrawArrayPCc', OBJ, DATA + offset)
            self.assertEqual((status, r.rd(OBJ + 44)), (int(expected != -1), expected & 0xffffffff))
            status = r.call('SetVar__Q24EAGL9DrawArrayPCcPvii', OBJ, DATA + offset, DATA + 1, 0, 0)
            self.assertEqual(status, int(expected != -1))
        self.assertEqual(r.trace, [('alignment', 'colour', 4)])
        self.assertEqual((r.rd(GEO + 16), r.rd(GEO + 20)), (1, DATA + 1))
        r.call('SetVar__Q24EAGL9DrawArrayiPvii', OBJ, 2, DATA, 8, 30)
        self.assertEqual((r.rd(VAR + 24), r.rd(VAR + 28), r.rd(VAR + 32)), (DATA, 8, 30))

    def test_setup_and_overlap(self):
        r = self.linked('draw_setup')
        array(r, OBJ)
        r.wr(OBJ + 28, 11)
        r.wr(OBJ + 44, 2)
        r.wr(VAR, DATA, 12, -1, DATA + 256, 4, 10, DATA + 512, 0, -1)
        for i, n in enumerate([6, 6, 3]):
            r.call(SETUP, OBJ, i)
            self.assertEqual((r.rd(GEO + 8), r.rd(GEO + 12)), (n, DATA + i * 48))
            self.assertEqual((r.rd(GEO + 16), r.rd(GEO + 20)), (10, DATA + 256 + i * 16))
            self.assertEqual((r.rd(GEO + 24), r.rd(r.rd(GEO + 28))), (1, n))

    def test_display_list_selection(self):
        for word, editing in product([-1, 0x90000000, 0x98000000], [0, 1]):
            r = self.linked('draw_flush')
            array(r, OBJ, editing=editing)
            r.wr(LIST, word)
            ptr, size = addr('gpDisplayList'), addr('gDisplayListSize')
            r.wr(ptr, 0)
            r.wr(size, 0)
            trace(r, SETUP, 2)
            r.at(DRAW, lambda: r.tracecall('draw', r.rr(3), r.rd(ptr), r.rd(size)))
            status = r.call('Draw__Q24EAGL9DrawArrayi', OBJ, 11)
            self.assertEqual(status, 1 - editing)
            binding = (LIST, 260) if word != 0x98000000 else (0, 0)
            expected = []
            if not editing:
                for i in range(3):
                    expected.extend([(SETUP, OBJ, i), ('draw', MODEL, *binding)])
            self.assertEqual(r.trace, expected)
            self.assertEqual((r.rd(ptr), r.rd(size)), (0, 0))

    def test_vertex_rollover(self):
        for (kind, symbol, offset), (primitive, kept), full in product(
                KINDS, [(0x90, 0), (0x98, 2), (0xb0, 1)], [False, True]):
            with self.subTest(kind=kind, primitive=primitive, full=full):
                r = self.linked(kind + '_vertices')
                base = OBJ + offset
                array(r, base, primitive, True)
                r.wr(base + 60, primitive)
                r.wr(base + 36, 192)
                r.wr(VAR, DATA, 12, 192, DATA + 4096, 4, -1, DATA + 8192, 0, 192)
                buffers = [(DATA, 12), (DATA + 4096, 4)]
                if kind == 'textured':
                    buffers.append((DATA + 8192, 8))
                r.wr(OBJ, *(a for a, size in buffers), 192 if full else 0)
                args = []
                for a, size in buffers:
                    r.u.mem_write(a + 190 * size, bytes([190]) * size + bytes([191]) * size)
                    r.u.mem_write(a + 204 * size, bytes([87]) * size)
                    args.append(a + 204 * size)
                trace(r, SETUP, 2)
                trace(r, DRAW, 1)
                trace(r, 'DCStoreRangeNoSync', 2)
                for name in ('GXInvalidateVtxCache', 'PPCSync', WAIT):
                    trace(r, name)
                name = 'AddVertex__Q24EAGL' + symbol + 'RC6COORD3RCQ24EAGL6Colour'
                r.call(name + ('RC6COORD2' if kind == 'textured' else ''), OBJ, *args)
                expected = [('DCStoreRangeNoSync', DATA, 2304), ('GXInvalidateVtxCache',),
                            ('PPCSync',), (SETUP, base, 0), (DRAW, MODEL), (WAIT,)]
                self.assertEqual(r.trace, expected if full else [])
                carry = kept if full else 0
                self.assertEqual(r.rd(base - 4), 1 + carry)
                for a, size in buffers:
                    for i, value in enumerate([*range(192 - carry, 192), 87]):
                        self.assertEqual(memory(r, a + i * size, size), bytes([value]) * size)
                r.call('End__Q24EAGL' + symbol, OBJ)
                self.assertEqual((r.rd(base - 4), r.rd(base + 24)), (0, 0))
                self.assertEqual(r.trace[-1], (DRAW, MODEL))

    def test_primitive_comparisons(self):
        types = (-4, 0x80, 0x90, 0x98, 0xa0, 0xa8, 0xb0, 0xb8, 0xff)
        for primitive in types:
            states = []
            supported = primitive in (-4, 0x80, 0x90, 0x98, 0xa8, 0xb8)
            overlap = 2 if primitive == 0x98 else 0
            for r in (Run(), self.linked('draw_primitive')):
                array(r, OBJ)
                result = r.call('SetPrimitiveType__Q24EAGL9DrawArrayQ24EAGL13PrimitiveType',
                                OBJ, primitive)
                self.assertEqual(result, int(supported))
                self.assertEqual(r.rd(OBJ + 48), overlap if supported else 0xffffffff)
                self.assertEqual(r.rd(OBJ), (primitive & 0xffffffff) if supported else 0x90)
                limits = (65535, 65535 - overlap, 65535) if supported else (6, 4, 6)
                self.assertEqual(tuple(r.rd(OBJ + i) for i in (32, 36, 40)), limits)
                states.append((result, memory(r, OBJ, 60)))
            self.assertEqual(*states)
        for (kind, symbol, offset), primitive in product(KINDS, types):
            with self.subTest(kind=kind, primitive=primitive):
                states = []
                for r in (Run(), self.linked(kind + '_begin')):
                    base = OBJ + offset
                    array(r, base)
                    r.wr(base + 60, 0x90)
                    r.wr(base - 4, 5)
                    trace(r, SETUP, 2)
                    trace(r, DRAW, 1)
                    trace(r, WAIT)
                    trace(r, 'SetPrimitiveType__Q24EAGL12GeoPrimStateQ24EAGL13PrimitiveType', 2)
                    r.call('Begin__Q24EAGL' + symbol + 'Q24EAGL13PrimitiveType', OBJ, primitive)
                    self.assertEqual(r.rd(base + 24), 1)
                    states.append((r.trace, memory(r, OBJ, 96)))
                self.assertEqual(*states)
