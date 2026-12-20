"""PowerPC checks for sprite and loading screen geometry with stubbed GPU calls."""
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

SPRITE, SCREEN, BUFFER, VERTS, UV, COLOURS, CONTEXT, TABLE = [
    0x10100000 + i * 0x10000 for i in range(8)
]
POLY = '__7CSpriteP15_spritepolyvertiQ27CSprite13EPolyPrimType'
QUAD = '__7CSpriteP6COORD4PQ24EAGL6Colour'
# Local symbols in sprite.cpp. Other translation units have similarly named draw pointers.
DRAW_TEX, DRAW_PLAIN, COUNTER = 0x802C1BD8, 0x802C1BDC, 0x802C1BE0


def screen(r, mode):
    r.wr(addr('_7CScreen.m_sWidth'), 640)
    r.wr(addr('_7CScreen.m_sHeight'), 480)
    r.wf(addr('_7CScreen.m_sWidthScale'), 1.25)
    r.wf(addr('_7CScreen.m_sHeightScale'), 0.75)
    r.wr(addr('_7CScreen.m_sVideoMode'), mode)


def draw(r, kind, scale, full, space):
    screen(r, 0)
    r.wr(SPRITE, 0, 123, 12, 20)
    r.wf(SPRITE + 16, 0.5, 0.25)
    r.wr(SPRITE + 28, scale, scale)
    r.wf(addr('_7CScreen.m_2dXScale'), 1.5, 0.75, 1.25, -0.75)
    r.wr(DRAW_TEX, 111, 222)
    r.wr(BUFFER, VERTS, VERTS, space)
    trace(r, 'Get__Q24EAGL6Device')
    trace(r, 'GetCurrentRenderContext__CQ24EAGL6Device')
    trace(r, 'GetCurrentVolatileBuffer__Q24EAGL22RenderContextExtension', result=BUFFER)
    trace(r, 'SetTexture__Q24EAGL12DrawTexturedPQ24EAGL3TAR', 2)
    r.at('floorf', lambda: r.fw(1, math.floor(r.fr(1))))
    for name, tex in [('12DrawTextured', True), ('11DrawGouraud', False)]:
        target = '__Q24EAGL' + name
        trace(r, 'Begin' + target + 'Q24EAGL13PrimitiveType', 2)
        trace(r, 'End' + target, 1)
        trace(r, 'InternalFlush' + target, 1)
        entry = 'AddVertex' + target + 'RC6COORD3RCQ24EAGL6Colour' + ('RC6COORD2' if tex else '')

        def vertex(textured=tex):
            r.tracecall('vertex', r.rr(3), r.rf(r.rr(4)), r.rd(r.rr(5)),
                        r.rf(r.rr(6), 2) if textured else None)
        r.at(entry, vertex)

    if kind == 'Draw':
        r.wr(COLOURS, 0x10203040)
        r.fw(1, 2.5)
        r.fw(2, -11.5)
        r.call('Draw__7CSpriteffG6CColor', SPRITE, COLOURS)
    elif kind.startswith('DrawQuad'):
        for i, (x, y) in enumerate([(0, 0), (640, 0), (640, 480), (0, 480)]):
            r.wf(VERTS + 16 * i, x if full else x - 0.5, y, 1, 1)
            r.wf(UV + 8 * i, x / 640, y / 480)
            r.wr(COLOURS + 4 * i, i)
        entry = kind + QUAD + ('P6COORD2' if kind == 'DrawQuad' else '')
        r.call(entry, SPRITE, VERTS, COLOURS, UV)
    else:
        for i in range(5):
            r.wf(VERTS + 24 * i, i, i * 2, 10 + i, 20 - i, 1)
            r.wr(VERTS + 24 * i + 20, i)
        params = (VERTS, 5, 5 if full else 4)
        r.call(kind + POLY, *((SPRITE, *params) if kind == 'DrawPoly' else params))
    return r.trace


def loading(r, name, mode, sprites, frame):
    screen(r, mode)
    r.wr(SPRITE, SCREEN, 111 if sprites else 0, 222 if sprites else 0, frame)
    r.wr(SCREEN + 100, TABLE)
    r.wr(CONTEXT + 548, TABLE + 0x200)
    r.slot(TABLE, 88, lambda: CONTEXT)
    r.slot(TABLE + 0x200, 16, lambda: r.tracecall('begin', r.rr(3), r.rr(4)))
    r.slot(TABLE + 0x200, 24, lambda: r.tracecall('end', r.rr(3)))
    trace(r, 'WaitScreen__Fv')
    for entry, func in [('sinf', math.sin), ('cosf', math.cos)]:
        def trig(label=entry, operation=func):
            r.tracecall(label, r.fr(1))
            r.fw(1, operation(r.fr(1)))
        r.at(entry, trig)

    def clear():
        r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5))
        return r.rr(3)

    r.at('memset', clear)
    r.at('DrawPoly' + POLY, lambda: r.tracecall(
        'poly', r.rr(3), r.rr(5), r.rr(6), memory(r, r.rr(4), 96)))
    r.at('DrawQuadNoTex' + QUAD, lambda: r.tracecall(
        'quad', r.rr(3), memory(r, r.rr(4), 64), memory(r, r.rr(5), 16)))
    r.fw(1, 0.375)
    sig = 'fPc' if name == 'Progress' else 'R7CSprite'
    r.call('DrawLoading' + name + '__13CStaticScreen' + sig, SPRITE, BUFFER)
    return r.trace, r.rd(SPRITE + 12)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SpriteLoading(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def linked(self, primary, *extra):
        if not all((native(n) / 'compiled.elf').exists() for n in (primary, *extra)):
            self.skipTest('Build the sprite and loading screen units first')
        r = Run(native(primary))
        for name in extra:
            e = ppc.Elf32((native(name) / 'compiled.elf').read_bytes())
            for s in e.sections:
                if s['flags'] & 2 and s['size']:
                    r.u.mem_write(s['address'], e.contents(s))
        return r

    def test_shape_pointer_and_signed_dimensions(self):
        def init(r):
            r.wr(BUFFER + 20, 0x40)
            r.u.mem_write(BUFFER + 0x44, struct.pack('>hh', 128, -32))
            r.wr(COUNTER, 6)
            r.wr(addr('_12EAGLInternal.EAGLMalloc'), 0x80001500)
            r.hooks[0x80001500] = lambda: UV if r.rr(3) == 88 else 0

            def construct():
                r.tracecall('TAR', r.rr(3), r.rr(4))
                return r.rr(3)
            r.at('__Q24EAGL3TARPC5SHAPE', construct)
            trace(r, 'SetClampMode__Q24EAGL3TARQ24EAGL9ClampMode', 2)
            r.call('Init__7CSpriteP9ShapeFile', SPRITE, BUFFER)
            return r.trace, memory(r, SPRITE, 36), r.rd(COUNTER)

        result = init(self.linked('game_sprite_setup'))
        self.assertEqual(result, init(Run()))
        self.assertEqual(result[0][0], ('TAR', UV, BUFFER + 0x40))
        self.assertEqual(result[2], 7)

    def test_strip_order_and_buffer_limit(self):
        for method in ('Draw', 'DrawQuad', 'DrawQuadNoTex', 'DrawPoly', 'DrawPolyNoTex'):
            minimum = 1024 * (1 if method == 'Draw' else 4 if 'Quad' in method else 5)
            for scale, full, space in [(True, True, minimum), (True, False, 8192),
                                       (True, True, 8192), (False, True, 8192)]:
                with self.subTest(method=method, scale=scale, full=full, space=space):
                    candidate = self.linked(*['game_sprite_' + unit for unit in
                                              ('prims', 'draw', 'coord', 'vertex', 'fullscreen', 'stq')])
                    args = method, scale, full, space
                    actual = draw(candidate, *args)
                    self.assertEqual(actual, draw(Run(), *args))
                    vertices = [item for item in actual if item[0] == 'vertex']
                    if space == minimum:
                        self.assertFalse(vertices)
                    elif 'Poly' in method:
                        order = [0, 4, 1, 3, 2] if full else list(range(5))
                        self.assertEqual([v[3] for v in vertices], order)
                    elif 'Quad' in method:
                        self.assertEqual([v[3] for v in vertices], [0, 1, 3, 2])
                        if full:
                            self.assertEqual(vertices[0][2], (0, 0, 1))
                    else:
                        self.assertEqual(len(vertices), 4)

    def test_loading_geometry_and_frame_wrap(self):
        for name, unit in [('Screen', 'loading'), ('ScreenFull', 'loading_full'), ('Progress', 'progress')]:
            for mode, sprites, frame in [(0, True, 0), (1, True, 32), (0, False, 16)]:
                with self.subTest(name=name, mode=mode, sprites=sprites):
                    args = name, mode, sprites, frame
                    actual = loading(self.linked('static_' + unit), *args)
                    self.assertEqual(actual, loading(Run(), *args))
                    if name == 'Progress' and sprites:
                        self.assertEqual(actual[1], (frame + 1) % 33)
                        self.assertEqual(sum(row[0] == 'quad' for row in actual[0]), 2)
