"""Isolated viewport and GameCube font checks with GX and display services stubbed."""
import json
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import ROOT, Run, addr, memory, native, trace

VIEW, CONTEXT, PRIVATE, MODE, OLD, NEXT, VT, FONT, GLYPH, BATCH, STATES, CLUT = [
    0x10100000 + i * 0x10000 for i in range(12)
]
VIEW_UNIT = 'eagl_viewport_sphere_private'
FIRST = '_Q24EAGL17ViewPortExtension.gpFirstViewPort'
SCREEN = '_Q212EAGLInternal15ViewPortPrivate.gScreenColour'
GET_VIEW = 'GetCurrentViewPort__CQ24EAGL17RenderContextBase'
PROJ = '_Q24EAGL8EAGLFont.projection'
SAVED = '_Q24EAGL8EAGLFont.savestate'
ACTIVE = '_Q24EAGL21GeoPrimStateExtension.gCurrentState'
ARRAY = 'drawarray__Q24EAGL8EAGLFontP4FONTP11FONTCHARBUFi'


def graphics(r, unit):
    config = ROOT / 'config/GR8E69' / (unit + '.json')
    for name in json.loads(config.read_text())['externals']:
        if name.startswith('GX') or 'GeoPrimState' in name and not name.startswith('_Q'):
            trace(r, name)
    trace(r, 'C_MTXOrtho')
    for name, count in [('GXSetProjection', 2), ('GXSetColorUpdate', 1), ('GXSetZMode', 3),
                        ('GXBegin', 3), ('GXInitTexObjLOD', 3), ('GXLoadTlut', 2)]:
        trace(r, name, count)


def fifo(r):
    from unicorn import UC_HOOK_MEM_WRITE
    words = []
    port = 0xCC008000
    r.u.mem_map(port, 0x1000)
    r.u.hook_add(UC_HOOK_MEM_WRITE, lambda u, op, a, size, v, data: words.append(v & 0xFFFFFFFF),
                 begin=port, end=port + 3)
    return words


def begin(r, previous, jitter):
    def size():
        r.wf(r.rr(4), 640)
        r.wf(r.rr(5), 480)

    def transform(name):
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), 64))
        r.tracecall(name, r.rr(4))

    def viewport():
        r.tracecall('view', *(r.fr(i) for i in range(1, 7)), r.rr(3) if jitter else None)

    r.wr(addr(FIRST), previous)
    r.wr(CONTEXT + 4, 0, PRIVATE, VT)
    r.wr(CONTEXT + 76, MODE)
    r.u.mem_write(MODE + 24, bytes([jitter]))
    r.wr(PRIVATE + 8, previous)
    r.slot(VT, 24, size)
    r.wr(OLD + 4, NEXT)
    r.wr(OLD + 408, 1)
    r.wr(VIEW + 12, CONTEXT, 1)
    r.wf(VIEW + 24, *range(16))
    r.wf(VIEW + 88, *range(16, 32))
    r.wr(VIEW + 216, -20, 10, 400, 600)
    r.wf(VIEW + 232, 0.25, 0.75)
    r.wr(VIEW + 328, 10, 11, 200, 600)
    r.at(GET_VIEW, lambda: previous)
    r.at('EndView__Q24EAGL8ViewPort', lambda: r.wr(OLD + 4, 0))
    r.at('BuildMatrix__Q24EAGL9TransformPC7MATRIX4', lambda: transform('build'))
    r.at('AppendMatrix__Q24EAGL9TransformPC7MATRIX4', lambda: transform('append'))
    trace(r, 'VIGetNextField', 0, 1)
    r.at('GXSetViewport', viewport)
    r.at('GXSetViewportJitter', viewport)
    trace(r, 'GXSetScissor', 4)
    trace(r, 'EnactFogSettings__Q212EAGLInternal15ViewPortPrivate', 1)
    r.call('BeginView__Q24EAGL8ViewPort', VIEW)
    return (r.rd(addr(FIRST)), r.rd(VIEW + 4), r.rd(OLD + 4), r.rd(VIEW + 408), r.rd(PRIVATE + 8),
            r.rf(addr('_12EAGLInternal.gGlobalViewProjectionMatrix'), 16), r.trace)


def clear(r, flags, cached):
    words = fifo(r)
    r.wr(VIEW + 20, 0x1234ABCD)
    r.wr(VIEW + 216, 2, 4, 320, 200)
    r.wr(VIEW + 412, 1)
    r.wr(addr(FIRST), VIEW)
    r.wr(addr(SCREEN), 0x1234ABCD if cached else 0)
    trace(r, 'GetScreenClearOptimization__Q24EAGL22RenderContextExtension', 0, 1)
    r.at('GXSetCopyClear', lambda: r.tracecall('copy', r.rd(r.rr(3)), r.rr(4)))
    r.call('ClearViewPort__Q24EAGL8ViewPortQ24EAGL10ClearFlags', VIEW, flags)
    return words, r.trace


def remove(r, head):
    r.wr(CONTEXT + 8, PRIVATE)
    r.wr(PRIVATE + 8, VIEW, VIEW if head else OLD)
    r.wr(OLD + 420, VIEW)
    r.wr(VIEW + 420, NEXT)
    trace(r, '_._Q24EAGL8ViewPort', 2)
    r.call('DeleteViewPort__Q24EAGL17RenderContextBasePQ24EAGL8ViewPort', CONTEXT, VIEW)
    return r.rd(PRIVATE + 8), r.rd(PRIVATE + 12 if head else OLD + 420), r.trace


def texture(r, fmt, palette, existing):
    shape = FONT + 256
    r.wr(FONT + 28, 256)
    r.wr(FONT + 124, existing)
    r.wr(shape, fmt << 24, (128 << 16) | 64, 0, 0x10000000, 96)
    r.wr(CLUT, palette << 24, 256 << 16, 0, 0)
    trace(r, 'SHAPE_clut', 1, CLUT if palette else 0)
    trace(r, 'MEM_alloc', 3, STATES)
    trace(r, 'GXInitTexObj', 5)
    trace(r, 'GXInitTexObjCI', 5)
    trace(r, 'GXInitTlutObj', 4)
    r.call('createfont__Q24EAGL8EAGLFontP4FONT', FONT)
    return r.rd(FONT + 124), r.rd(STATES + 72), r.rd(STATES + 76), r.rf(FONT + 56, 4), r.trace


def glyphs(r):
    words = fifo(r)
    r.wr(FONT + 32, 0xFF00FF80)
    r.wf(FONT + 40, 0.25)
    r.wf(FONT + 48, 0, 0, 2, 1, 1/64, 1/128)
    r.u.mem_write(GLYPH, struct.pack('>HBBHHbbbB', 65, 7, 9, 16, 32, 10, -1, 2, 0))
    for i in (0, 1):
        r.wr(BATCH + 12 * i, GLYPH)
        r.wf(BATCH + 12 * i + 4, 20 + 16 * i, 10)
    r.call(ARRAY, FONT, BATCH, 2)
    return words, r.trace


def font_start(r, filtered, depth):
    r.wr(FONT + 124, STATES)
    r.wr(FONT + 72, filtered, depth)
    r.wr(STATES + 72, CLUT)
    r.u.mem_write(addr(ACTIVE), bytes(range(60)))
    r.wr(VIEW + 16, 1)
    r.wr(VIEW + 216, 0, 0, 640, 480)
    trace(r, 'Get__Q24EAGL6Device', 0, PRIVATE)
    trace(r, 'GetCurrentContext__CQ24EAGL6Device', 1, CONTEXT)
    trace(r, GET_VIEW, 1, VIEW)
    r.call('startdraw__Q24EAGL8EAGLFontP4FONT', FONT)
    return memory(r, addr(SAVED), 60), r.rd(addr(PROJ)), r.trace


def font_end(r, active):
    def batch():
        entry = r.rr(4)
        r.tracecall('glyph', r.rd(entry), *r.rf(entry + 4, 2), r.rr(5))

    r.wr(addr('_Q24EAGL8EAGLFont.viewport'), VIEW)
    r.wr(addr(PROJ), 0)
    r.wr(VIEW + 416, active)
    r.wr(FONT + 124, STATES)
    r.at(ARRAY, batch)
    trace(r, 'MEM_free', 1)
    r.fw(1, 3.5)
    r.fw(2, 2)
    r.call('draw__Q24EAGL8EAGLFontP4FONTPC8FONTCHARff', FONT, GLYPH)
    r.call('enddraw__Q24EAGL8EAGLFontP4FONT', FONT)
    r.call('destroyfont__Q24EAGL8EAGLFontP4FONT', FONT)
    r.call('destroyfont__Q24EAGL8EAGLFontP4FONT', FONT)
    return r.rd(FONT + 124), r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class ViewPortFont(unittest.TestCase):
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
        original, candidate = Run(), Run(native(unit))
        for r in (original, candidate):
            graphics(r, unit)
        result = fn(original, *args)
        self.assertEqual(result, fn(candidate, *args))
        return result

    def test_begin(self):
        for old, jitter in ((OLD, 0), (0, 1)):
            *fields, log = self.check(VIEW_UNIT, begin, old, jitter)
            self.assertEqual(fields, [old or VIEW, old or 1, NEXT, 1, VIEW, tuple(range(16, 32))])
            self.assertIn(('view', -20, 10, 400, 600, 0.25, 0.75, 1 if jitter else None), log)
            self.assertIn(('GXSetScissor', 0, 21, 190, 459), log)

    def test_clear(self):
        self.assertEqual(self.check(VIEW_UNIT, clear, 3, True)[0], [])
        for flags in (1, 2, 3):
            words, log = self.check(VIEW_UNIT, clear, flags, False)
            self.assertEqual(len(words), 16)
            for i, (x, y) in enumerate([(2, 4), (322, 4), (322, 204), (2, 204)]):
                a, b, z, color = struct.unpack('>fffI', struct.pack('>4I', *words[i*4:i*4+4]))
                self.assertEqual((a, b, z, color), (x, y, 1 - 2**-23, 0x1234ABCD))
            depth = int(bool(flags & 2))
            self.assertIn(('GXSetZMode', depth, 7, depth), log)
            self.assertEqual(('GXSetColorUpdate', 0) in log, flags == 2)
            self.assertEqual(('copy', 0x1234ABCD, 0xFFFFFF) in log, flags == 3)

    def test_remove(self):
        for head in (True, False):
            self.assertEqual(self.check('eagl_rendercontext_deleteviewport', remove, head),
                             (0, NEXT, [('_._Q24EAGL8ViewPort', VIEW, 3)]))

    def test_texture_and_palette(self):
        formats = [(0x15, 4, 0, 0), (0x1E, 14, 0, STATES), (0x18, 8, 0x32, 0), (0x19, 9, 0x30, STATES)]
        for fmt, gx, palette, existing in formats:
            *fields, log = self.check('eagl_font_texture', texture, fmt, palette, existing)
            self.assertEqual(fields, [STATES, CLUT if palette else 0, FONT + 256, (1, 1, 1/64, 1/128)])
            self.assertEqual(sum(c[0] == 'MEM_alloc' for c in log), int(not existing))
            self.assertIn(('GXInitTexObjCI' if palette else 'GXInitTexObj',
                           STATES + 40, FONT + 352, 128, 64, gx), log)
            if palette:
                self.assertIn(('GXInitTlutObj', STATES + 28, CLUT + 16, palette - 0x30, 256), log)

    def test_glyph_quads(self):
        words, log = self.check('eagl_font_texture', glyphs)
        self.assertIn(('GXBegin', 128, 7, 8), log)
        self.assertEqual(len(words), 48)
        for i in range(8):
            u, v = [(0, 0), (1, 0), (1, 1), (0, 1)][i % 4]
            vertex = struct.unpack('>fffIff', struct.pack('>6I', *words[6*i:6*i+6]))
            self.assertEqual(vertex, (17.5 + 16 * (i // 4 + u), 11.5 + 10 * v, 0.25,
                                      0xFF00FF80, (15.5 + 8*u)/128, (31.5 + 10*v)/64))

    def test_font_state(self):
        for filtered, depth in ((0, 1), (1, 0)):
            saved, proj, log = self.check('eagl_font_start', font_start, filtered, depth)
            self.assertEqual((saved, proj), (bytes(range(60)), 1))
            self.assertIn(('GXInitTexObjLOD', STATES + 40, filtered, filtered), log)
            self.assertIn(('GXLoadTlut', STATES + 28, 0), log)
            self.assertEqual(any(c[0].startswith('SetZWritesEnable') for c in log), not depth)

    def test_font_lifetime(self):
        for active in (0, 1):
            state, log = self.check('eagl_font_draw', font_end, active)
            self.assertEqual(state, 0)
            self.assertEqual(log.count(('MEM_free', STATES)), 1)
            self.assertIn(('glyph', GLYPH, 3.5, 2, 1), log)
            self.assertEqual(('GXSetProjection', VIEW + 344, 0) in log, not active)


if __name__ == '__main__':
    unittest.main()
