"""Original and rebuilt EAGL model code with isolated rendering and symbol services."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

MODEL, MATRIX, PRIMS, ARRAYS, LIST, ARRAY, GEO, METHOD, PATCH, OTHER, VIEW, STRINGS, CHILD = [
    0x10100000 + 0x10000 * i for i in range(13)
]
DM = 'Q24EAGL12DynamicModel'
M = 'Q24EAGL5Model'
E = 'Q24EAGL22RenderContextExtension'
GEO_OPT = 'Optimize__Q24EAGL7GeoPrimi'
FRAME = '_Q24EAGL13RenderContext.gCurrentFrameNumber'
CLEAN = '_Q24EAGL12RenderMethod.gCleanUpFunction'
VAR = '_12EAGLInternal.CurrentVariation'
BUILD = 'BuildMatrix__Q24EAGL9TransformPC7MATRIX4'
PREPEND = 'PrependMatrix__Q24EAGL9TransformPC7MATRIX4'
DRAW = 'Draw__Q24EAGL5ModelRC7MATRIX4'
ARRAY_DRAW = 'Draw__Q24EAGL9DrawArrayi'


def create(r):
    r.u.mem_write(MODEL, b'\x55' * 88)
    r.call('__' + DM, MODEL)
    return r.rf(MODEL, 16), memory(r, MODEL + 64, 24)


def grow(r, capacity, count):
    def allocate():
        target = next(storage)
        r.tracecall('alloc', r.rr(3), r.text(r.rr(4)))
        r.u.mem_write(target, b'\x55' * r.rr(3))
        return target

    def clear():
        r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5))
        return r.rr(3)

    storage = iter([PRIMS, ARRAYS])
    r.wr(MODEL + 68, capacity, count, LIST if capacity else 0, OTHER if capacity else 0)
    r.wr(LIST, *range(16))
    r.wr(OTHER, *range(10, 26))
    r.wr(addr('_12EAGLInternal.EAGLMalloc'), r.callback(0x80001200, allocate))
    r.wr(addr('_12EAGLInternal.EAGLFree'), 0x80001204)
    r.hooks[0x80001204] = lambda: r.tracecall('free', r.rr(3), r.rr(4))
    r.at('memset', clear)
    index = r.call('AddGeoPrim__' + DM + 'PQ24EAGL7GeoPrim', MODEL, GEO)
    p, a = r.rd(MODEL + 76), r.rd(MODEL + 80)
    return (index, r.rd(MODEL + 68), r.rd(MODEL + 72), p, a,
            [r.rd(p + 4 * i) for i in range(count + 1)],
            [r.rd(a + 4 * i) for i in range(r.rd(MODEL + 68))], r.trace)


def release(r):
    r.wf(MATRIX, *range(16))
    r.call('SetModelMatrix__' + DM + 'RC7MATRIX4', MODEL, MATRIX)
    r.wr(MODEL + 68, 16, 2, PRIMS, ARRAYS)
    r.wr(ARRAYS, 0, ARRAY)
    r.wr(addr('_12EAGLInternal.EAGLFree'), 0x80001204)
    r.hooks[0x80001204] = lambda: r.tracecall('free', r.rr(3), r.rr(4))
    trace(r, '_._Q24EAGL9DrawArray', 2)
    r.call('_._' + DM, MODEL, 1)
    return r.rf(MODEL, 16), memory(r, MODEL + 76, 8), r.rd(ARRAYS + 4), r.trace


def render_stubs(r):
    def build():
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), 64))
        r.tracecall('build', r.rr(4))

    r.at(BUILD, build)
    trace(r, PREPEND, 2)
    trace(r, 'GetDebugTokenEnable__' + E, 0, 1)
    trace(r, 'SendDebugToken__' + E)
    r.wr(addr(CLEAN), r.callback(0x80001208, lambda: r.tracecall('clean')))
    r.wr(addr(VAR), 55)
    r.wr(METHOD, r.callback(0x8000120C, lambda: r.tracecall('direct', r.rr(3))))
    r.wr(GEO, METHOD)
    r.wr(OTHER, METHOD)
    r.wf(MATRIX, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 5, 7, 9, 1)


def dynamic_draw(r):
    render_stubs(r)
    r.u.mem_write(MODEL, memory(r, MATRIX, 64))
    r.wr(MODEL + 72, 2, PRIMS, ARRAYS)
    r.wr(PRIMS, GEO, OTHER)
    r.wr(ARRAYS, 0, ARRAY)
    r.wr(ARRAY + 52, 27)
    trace(r, 'SetLocalMatrix__Q24EAGL9DrawArrayRC7MATRIX4', 2)
    trace(r, ARRAY_DRAW, 2)
    r.call('Draw__' + DM, MODEL)
    return r.rd(addr(CLEAN)), r.rd(addr(VAR)), r.trace


def draw(r, enabled, sphere, grouped):
    def visible():
        r.tracecall('sphere', *r.rf(r.rr(4)), r.fr(1))
        return sphere

    render_stubs(r)
    r.wr(addr(FRAME), 77)
    r.wf(MODEL + 140, 1, 2, 3, 4)
    r.wr(MODEL + 156, 2 if grouped else 0)
    r.wr(MODEL + 192, 7, ARRAYS, enabled, LIST, PATCH)
    r.wr(ARRAYS, 0, 0, 1)
    if grouped:
        r.wr(LIST, 0, 1, OTHER, 1, GEO)
    else:
        r.wr(LIST, 0, 2, OTHER, GEO)
    trace(r, 'Get__Q24EAGL6Device', 0, VIEW)
    trace(r, 'GetCurrentContext__CQ24EAGL6Device', 0, VIEW)
    trace(r, 'GetCurrentViewPort__CQ24EAGL17RenderContextBase', 0, VIEW)
    trace(r, 'GetEnableModelSphereCull__Q24EAGL8ViewPort', 0, int(sphere is not None))
    r.at('IsSphereInView__Q24EAGL8ViewPortRC6COORD3f', visible)
    trace(r, 'Patch__' + M + 'PQ24EAGL9Variation', 2)
    trace(r, 'ModelSetScale__12EAGLInternalRC6COORD4T1', 2)
    # Disabled children return early. Observe recursive arguments at entry.
    from unicorn import UC_HOOK_CODE
    entry = addr(DRAW)

    def child(u, pc, size, data):
        if r.rr(3) != MODEL:
            r.tracecall('child', r.rr(3), r.rr(4), r.rf(r.rr(4), 1)[0])

    r.u.hook_add(UC_HOOK_CODE, child, begin=entry, end=entry)
    r.wr(MODEL + 164, CHILD, CHILD + 256, CHILD + 512)
    r.wf(CHILD + 268, 17)
    r.wf(CHILD + 524, 21)
    r.call(DRAW, MODEL, MATRIX)
    return r.rd(MODEL + 220), r.rd(addr(VAR)), r.rd(addr(CLEAN)), r.trace


def optimize(r, groups, skip):
    r.wr(MODEL + 156, groups)
    r.wr(MODEL + 204, LIST)
    r.wr(LIST, skip, 2, GEO, OTHER, 1, ARRAY)
    r.wr(addr(FRAME), 3)
    trace(r, GEO_OPT, 2)
    trace(r, 'CheckIfSafeToDelete__' + M, 1)
    r.call('ModelConstructor__12EAGLInternalPvPQ24EAGL13DynamicLoaderPCc', MODEL, 0, 0)
    r.wr(PATCH, 2, ARRAY, 23, ARRAY + 4, 32)
    for ptr in [0, PATCH]:
        r.call('Patch__' + M + 'PQ24EAGL9Variation', MODEL, ptr)
    r.call('ModelDestructor__12EAGLInternalPv', MODEL)
    return r.rd(MODEL + 220), r.rd(ARRAY), r.rd(ARRAY + 4), r.trace


def wait(r, frame):
    r.wr(addr(FRAME), 0)
    r.wr(MODEL + 220, frame)
    trace(r, 'WaitForDrawsToComplete__' + E)
    r.call('CheckIfSafeToDelete__' + M, MODEL)
    return r.trace


def shapes(r, remove):
    r.string_stubs()
    r.wr(MODEL + 8, 3)
    for i, offset in enumerate((100, 200, 300)):
        r.wr(MODEL + 20 + 8 * i, offset)
    names = iter(['muchlonger', 'xy'])
    symbols = iter([MODEL + 100, OTHER, 0] if remove else [0, OTHER, 0])

    def long_name():
        if r.rr(3) == MODEL + 100:
            return 0
        r.cstring(STRINGS, next(names))
        return STRINGS

    def search():
        result = next(symbols)
        r.wr(r.rr(5), int(bool(result)))
        r.tracecall('search', r.text(r.rr(4)))
        return result

    r.at('SHAPE_name', lambda: r.u.mem_write(r.rr(5), [b'a   ', b'bcde', b'fgh\0'][r.rr(4)]))
    r.at('SHAPE_longname', long_name)
    r.at('strncpy', lambda: r.u.mem_write(r.rr(3), r.text(r.rr(4)).encode().ljust(4, b'\0')))
    r.at('Search__Q24EAGL10SymbolPoolPCcRb', search)
    r.at('RemoveSymbol__Q24EAGL10SymbolPoolPCc', lambda: r.tracecall('remove', r.text(r.rr(4))))
    r.at('AddSymbol__Q24EAGL10SymbolPoolPCcPv', lambda: r.tracecall('add', r.text(r.rr(4)), r.rr(5)))
    r.call(('UnRegister' if remove else 'Register') + 'Shapes__Q24EAGL13DynamicLoaderPc', MODEL)
    return r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class ModelTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, fn, *args):
        if not (native(unit) / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        result = fn(Run(), *args)
        self.assertEqual(result, fn(Run(native(unit)), *args))
        return result

    def test_create(self):
        matrix, tail = self.check('eagl_dynamic_model_init', create)
        self.assertEqual(matrix, tuple(int(i % 5 == 0) for i in range(16)))
        self.assertEqual(tail, bytes(20) + b'\x55' * 4)

    def test_add_primitive(self):
        for cap, n in ((0, 0), (16, 3), (16, 16)):
            index, new, size, p, a, primitives, arrays, log = self.check(
                'eagl_dynamic_model_add', grow, cap, n)
            self.assertEqual((index, new, size), (n, 32 if n == 16 else 16, n + 1))
            self.assertEqual((p, a), (LIST, OTHER) if n < cap else (PRIMS, ARRAYS))
            self.assertEqual(primitives, list(range(n)) + [GEO])
            if cap == n:
                self.assertEqual(arrays, list(range(10, 10 + n)) + [0] * (new - n))
                self.assertEqual([c[1] for c in log if c[0] == 'alloc'], [4 * new] * 2)
            else:
                self.assertEqual(log, [])

    def test_destroy(self):
        matrix, slots, deleted, log = self.check('eagl_dynamic_model_destroy', release)
        self.assertEqual(matrix, tuple(range(16)))
        self.assertEqual((slots, deleted), (bytes(8), 0))
        self.assertEqual(log, [('free', PRIMS, 64), ('_._Q24EAGL9DrawArray', ARRAY, 3),
                               ('free', ARRAYS, 64), ('free', MODEL, 88)])

    def test_dynamic_draw(self):
        clean, variant, log = self.check('eagl_dynamic_model_draw', dynamic_draw)
        self.assertEqual((clean, variant), (0, 0))
        self.assertEqual(log[-4:], [('direct', GEO), ('SetLocalMatrix__Q24EAGL9DrawArrayRC7MATRIX4',
                                                      ARRAY, MODEL), (ARRAY_DRAW, ARRAY, 27), ('clean',)])

    def test_draw(self):
        for enabled, sphere, grouped in [(0, None, 0), (1, False, 0), (1, True, 0), (1, None, 1)]:
            frame, variation, cleanup, log = self.check('eagl_model_draw', draw, enabled, sphere, grouped)
            if sphere is not None:
                self.assertIn(('sphere', 6, 9, 12, 4), log)
            if not enabled or sphere is False:
                self.assertEqual((frame, variation, cleanup), (0, 55, 0x80001208))
                continue
            self.assertEqual((frame, variation, cleanup), (77, 7, 0))
            self.assertEqual([c[1] for c in log if c[0] == 'direct'], [GEO] if grouped else [OTHER, GEO])
            children = [c[1:] for c in log if c[0] == 'child']
            self.assertEqual(children[:2], [(CHILD, MATRIX, 1), (CHILD + 256, CHILD + 268, 17)])
            self.assertEqual((children[2][0], children[2][2]), (CHILD + 512, 21))
            self.assertIn((PREPEND, children[2][1], MATRIX), log)

    def test_model_load(self):
        for groups, skip in [(0, 0), (2, 0), (2, 1)]:
            frame, x, y, log = self.check('eagl_model_optimize', optimize, groups, skip)
            self.assertEqual((frame, x, y), (0xFFFFFFFE, 23, 32))
            calls = [(GEO_OPT, GEO, 0), (GEO_OPT, OTHER, 1)]
            if groups:
                calls.append((GEO_OPT, ARRAY, 0))
            self.assertEqual(log[:-1], [] if skip else calls)
            self.assertEqual(log[-1], ('CheckIfSafeToDelete__' + M, MODEL))

    def test_wait_before_delete(self):
        for frame in (0, -1, -2):
            self.assertEqual(len(self.check('eagl_model_wait', wait, frame)), int(frame >= -1))

    def test_shape_symbols(self):
        self.assertEqual(self.check('eagl_loader_shapes', shapes, False),
                         [('search', 'shape_a'), ('add', 'shape_a', MODEL + 100),
                          ('search', 'shape_bcde'), ('search', 'shape_xy'), ('add', 'shape_xy', MODEL + 300)])
        self.assertEqual(self.check('eagl_loader_shapes', shapes, True),
                         [('search', 'shape_a   '), ('remove', 'shape_a   '),
                          ('search', 'shape_bcde'), ('search', 'shape_fgh ')])
