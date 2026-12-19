"""Compare isolated PowerPC render routines with display, allocator and GPU stubs."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_eagl_viewport_font import fifo, graphics
from test_sound_controls import Run, addr, memory, native, trace

CTX, TAR, SHAPE, OLD, BUFFER, FRAME, FIFO = [0x10100000 + 0x10000 * i for i in range(7)]
PRIVATE = CTX + 56
EXT = CTX + 16
P = 'Q212EAGLInternal20RenderContextPrivate'
E = 'Q24EAGL22RenderContextExtension'
C = 'Q24EAGL13RenderContext'
DRAW = 'DrawMotionBlurPoly__' + P
GET = 'GetShape__CQ24EAGL3TAR'
WAIT = '_' + P + '.gWaitingForEndFrameToken'


def token(r, value):
    def metrics():
        for i, count in enumerate((13, 5, 19, 7, 9, 10)):
            r.wr(r.rr(3 + i), count)

    def short(name, index=0):
        return struct.unpack('>H', memory(r, addr('_' + P + '.' + name) + index * 2, 2))[0]

    r.wr(addr(WAIT), 1)
    r.wr(addr('_' + P + '.gLastToken'), 0)
    i = value & 4095
    r.at('GXReadPixMetric', metrics)
    trace(r, 'ReleaseGPBreakPoint__' + P)
    r.call('ReceiveToken__' + P + 'Us', value)
    return (r.rd(addr(WAIT)), short('gLastToken'), short('gPixPassedZTest', i),
            short('gPixSubmitted', i), memory(r, addr('_' + P + '.gVisibilityValid') + i, 1), r.trace)


def enable(r, previous, half):
    r.wr(EXT + 32, CTX)
    r.wf(PRIVATE + 28, 640, 448)
    r.wr(PRIVATE + 148, TAR if previous is not None else 0)
    r.wr(PRIVATE + 160, int(bool(previous)))
    r.wr(SHAPE + 12, 9)
    r.wr(addr('_12EAGLInternal.EAGLMalloc'), 0x80001300)
    r.hooks[0x80001300] = lambda: TAR
    trace(r, 'SHAPE_create', 8, SHAPE)
    trace(r, '__Q24EAGL3TARPC5SHAPE', 2, TAR)
    trace(r, GET, 1, OLD)
    trace(r, 'MEM_free', 1)
    trace(r, 'SwapShape__Q24EAGL3TARPC5SHAPE', 2)
    r.fw(1, 0.625)
    r.call('EnableMotionBlur__' + E + 'fb', EXT, half)
    return (r.rd(PRIVATE + 148), r.rf(PRIVATE + 152, 1)[0], r.rd(PRIVATE + 160),
            r.rd(SHAPE + 12), r.trace)


def draw(r, amount):
    graphics(r, 'eagl_rendercontext_blur')
    words = fifo(r)
    r.wf(PRIVATE + 28, 640, 448)
    r.wr(PRIVATE + 148, TAR)
    r.wf(PRIVATE + 152, amount)
    for name in ('Use__Q24EAGL3TAR', '__Q24EAGL8TevStage', 'Use__CQ24EAGL8TevStageUi',
                 'SetNumActiveStages__Q24EAGL8TevStageUc', 'SetHardware__Q24EAGL8TevStage'):
        trace(r, name)
    r.call(DRAW, PRIVATE)
    return list(struct.iter_unpack('>fffIff', struct.pack('>' + 'I' * len(words), *words))), r.trace


def end(r, texture, amount, ready, black, peak):
    frame = addr('_' + C + '.gCurrentFrameNumber')
    index = addr('_' + E + '.gCurrentVolatileBuffer')
    nest = addr('_' + P + '.gBeginEndNestLevel')
    r.wr(frame, 32)
    r.wr(index, 1)
    r.wr(nest, 1)
    r.wr(PRIVATE + 128, FRAME, black)
    r.wr(PRIVATE + 148, texture)
    r.wf(PRIVATE + 152, amount)
    r.wr(PRIVATE + 156, ready, 1, 1)
    r.wf(PRIVATE + 28, 640, 448)
    r.wr(SHAPE + 4, 320 << 16 | 224)
    r.wr(BUFFER, FIFO, FIFO + 128, 256, peak)
    trace(r, GET, 1, SHAPE)
    trace(r, 'GetCurrentVolatileBuffer__' + E, 0, BUFFER)
    trace(r, 'SetEFBCopy__' + E + 'iiiiii9_GXTexFmtUc', 8)
    trace(r, 'GetEFBAsTAR__' + E + 'PQ24EAGL3TARbN22', 5)
    trace(r, 'SetGPBreakPoint__' + P + 'UiPFUi_v', 2)
    for name in ('ProcessProfile__Q24EAGL8Profiler', DRAW, 'GXSetColorUpdate', 'GXSetZMode',
                 'OSReceiveMessage', 'GXSetDrawSync', 'GXCopyDisp', 'GXFlush'):
        trace(r, name, 1 if name in (DRAW, 'GXSetDrawSync', 'GXCopyDisp') else 0)
    r.call('EndFrame__' + C, CTX)
    return (r.rd(PRIVATE + 156), r.rd(BUFFER + 4), r.rd(BUFFER + 12), r.rd(frame), r.rd(index),
            r.rd(nest), r.rd(addr(WAIT)), r.trace)


def destroy(r, allocated):
    buffers = addr('_' + E + '.gVolatileBuffers')
    initialized = addr('_' + P + '.gFrameBuffersInitialized')
    r.wr(initialized, 1)
    r.wr(CTX + 8, PRIVATE)
    r.wr(PRIVATE + 12, 0)
    r.wr(buffers, 0, 0)
    if allocated:
        r.wr(buffers, BUFFER, BUFFER + 16)
        r.wr(BUFFER, OLD, OLD, 256, 0, TAR, TAR, 512, 0)
        r.wr(PRIVATE + 60, 8192)
        r.wr(PRIVATE + 124, FIFO, FRAME)
        r.wr(PRIVATE + 140, 4096)
    r.wr(addr('_12EAGLInternal.EAGLFree'), 0x80001300)
    r.hooks[0x80001300] = lambda: r.tracecall('free', r.rr(3), r.rr(4))
    trace(r, '__dl__Q24EAGL8GCBufferPvUi', 2)
    trace(r, '_._' + P, 1)
    trace(r, '_._' + E, 1)
    r.call('_._' + C, CTX, 0)
    return (r.rd(initialized), r.rd(PRIVATE + 124), r.rd(PRIVATE + 128), memory(r, buffers, 8), r.trace)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class RenderContext(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, suffix, fn, *args):
        unit = 'eagl_rendercontext_' + suffix
        if not (native(unit) / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        result = fn(Run(), *args)
        self.assertEqual(result, fn(Run(native(unit)), *args))
        return result

    def test_receive_token(self):
        self.assertEqual(self.check('receive', token, 0x8000), (0, 0, 0, 0, b'\0', []))
        self.assertEqual(self.check('receive', token, 0x5001), (1, 0x5001, 0, 0, b'\0', []))
        self.assertEqual(self.check('receive', token, 0x4FFF),
                         (1, 0x4FFF, 12, 32, b'\1', [('ReleaseGPBreakPoint__' + P,)]))

    def test_enable_motion_blur(self):
        for previous, half in [(None, 1), (1, 0), (0, 0)]:
            *fields, flags, log = self.check('enableblur', enable, previous, half)
            self.assertEqual(fields, [TAR, 0.625, half])
            self.assertEqual(flags, 9 if previous == half else 0x20000009)
            if previous == half:
                self.assertEqual(log, [])
            else:
                self.assertIn(('SHAPE_create', 640 >> half, 448 >> half, 16, 0, 0, 0, 0, 0), log)
                self.assertEqual(('MEM_free', OLD) in log, previous is not None)

    def test_draw_blur_poly(self):
        self.assertEqual(self.check('blur', draw, 0.001), ([], []))
        vertices, log = self.check('blur', draw, 0.5)
        self.assertIn(('GXBegin', 128, 5, 4), log)
        self.assertEqual(vertices, [(640 * u, 448 * v, 0, 0xFFFFFF70, u, v)
                                    for u, v in [(0, 0), (1, 0), (1, 1), (0, 1)]])

    def test_end_frame(self):
        for texture, amount, ready, black, peak in [
            (0, 1, 1, 0, 0), (TAR, 0, 1, 0, 0), (TAR, 1, 0, 1, 0),
            (TAR, 1, 0, 0, 0), (TAR, 1, 1, 0, 200),
        ]:
            *fields, log = self.check('end', end, texture, amount, ready, black, peak)
            copy = bool(texture and amount)
            self.assertEqual(fields, [int(copy and not black), FIFO, max(128, peak), 33, 0, 0, 1])
            self.assertEqual((DRAW, PRIVATE) in log, copy and ready)
            self.assertEqual(any(c[0].startswith('SetEFBCopy') and c[1:8] ==
                                 (EXT, 0, 0, 640, 448, 320, 224) for c in log), copy)
            self.assertIn(('GXSetDrawSync', 0x8000), log)
            self.assertIn(('GXCopyDisp', FRAME), log)

    def test_destroy(self):
        for allocated in [False, True]:
            *fields, log = self.check('destroy', destroy, allocated)
            self.assertEqual(fields, [0, 0, 0, bytes(8)])
            self.assertEqual([c[1:] for c in log if c[0] == 'free'],
                             [(OLD, 256), (TAR, 512), (FRAME, 8192), (FIFO, 4096)] if allocated else [])
