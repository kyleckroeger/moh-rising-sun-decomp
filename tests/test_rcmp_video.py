"""Isolated PowerPC checks for the RCMP video driver. GX calls are stubbed."""
import json
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import ROOT, Run, addr, memory, native, trace

DRIVER, A, B, C, FRAME, IMAGE, MODE, DECODER = [0x10100000 + 0x10000 * i for i in range(8)]
FIFO = 0xCC008000
NEW_MAP = 'NEW_tBigSwizzlerTexture__FP9_GXTexObj'
DELETE_MAP = 'DELETE_tBigSwizzler__FP12tBigSwizzler'
NEW_YUV = 'NEW_tBigYUVSwizzlerTexture__FP9_GXTexObjN20'
DELETE_YUV = 'DELETE_tBigYUVSwizzler__FP15tBigYUVSwizzler'
SETUP = 'tBigYUVSwizzler_DrawSetup__FP15tBigYUVSwizzlerP9_GXTexObjN21'
CREATE = 'EAGL_VD_create__4RCMPPQ24RCMP7DECODERPQ24RCMP5FRAMEPQ24EAGL6DevicePQ24EAGL13RenderContext'
XFB = 'GetXFBInformation__CQ24EAGL22RenderContextExtensionRPvRP16_GXRenderModeObj'
RELEASE = 'ReleaseFrame__Q24RCMP7DECODERPQ24RCMP5FRAME'


def hooks(r, unit):
    allocations = iter((DRIVER, A, B))

    def allocate():
        r.tracecall('allocate', r.text(r.rr(3)), r.rr(4), r.rr(7))
        return next(allocations)

    r.wr(addr('_4RCMP.rcmp_sys'), 0x80001300, 0x80001304, 42)
    r.hooks[0x80001300] = allocate
    r.hooks[0x80001304] = lambda: r.tracecall('release', r.rr(3))
    config = ROOT / 'config/GR8E69' / (unit + '.json')
    for symbol in json.loads(config.read_text())['externals']:
        if symbol.startswith('GX') or 'GeoPrimState' in symbol:
            trace(r, symbol)
    trace(r, 'DCFlushRange', 2)
    trace(r, 'GXInitTexObjCI', 5)


def calls(log, name):
    return [args[1:] for args in log if args[0] == name]


def tile_maps(r, fmt, width):
    r.at('GXGetTexObjWidth', lambda: width)
    r.at('GXGetTexObjHeight', lambda: 24)
    r.at('GXGetTexObjFmt', lambda: fmt)
    trace(r, 'GXInitTexObj', 5)
    obj = r.call(NEW_MAP, C)
    tw, th = r.rd(obj), r.rd(obj + 4)
    tables = tuple(memory(r, r.rd(obj + offset), width * th * 2) for offset in (16, 60))
    r.call(DELETE_MAP, obj)
    return tw, th, tables, r.trace


def palettes(r):
    trace(r, 'GXInitTlutObj', 4)
    trace(r, DELETE_MAP, 1)
    r.at(NEW_MAP, lambda: r.rr(3) + 128)
    obj = r.call(NEW_YUV, A, B, C)
    tables = [memory(r, obj + 512 * i, 512) for i in range(3)]
    r.call(DELETE_YUV, obj)
    return tables, r.trace


def setup(r):
    r.wr(DRIVER + 1536, A, B)
    r.wr(A, 8, 8)
    r.wr(B, 8, 4)
    r.at('GXSetIndTexMtx', lambda: r.tracecall('matrix', r.rr(3), r.rf(r.rr(4), 6), r.rr(5)))
    for name, count in [('GXLoadTexObj', 2), ('GXLoadTlut', 2), ('GXSetNumTevStages', 1),
                        ('GXSetNumIndStages', 1), ('GXSetTevOrder', 4), ('GXSetTevIndirect', 5)]:
        trace(r, name, count)
    r.call(SETUP, DRIVER, FRAME, IMAGE, MODE)
    return r.trace


def create(r, w, h):
    r.at(XFB, lambda: r.wr(r.rr(5), MODE))
    r.wr(MODE + 4, (640 << 16) | 480)
    r.wr(FRAME + 4, IMAGE)
    r.wr(IMAGE + 4, (w << 16) | h)
    trace(r, NEW_YUV, 3, B)
    obj = r.call(CREATE, DECODER, FRAME, 0, A)
    return (obj, r.rd(obj), r.rd(obj + 4), r.rd(obj + 8), r.rd(obj + 108),
            r.rf(obj + 112, 9), r.rd(obj + 148), r.trace)


def destroy(r, frame, delete):
    r.wr(DRIVER, DECODER, addr('_vt.7GCHW_VD'), B)
    r.wr(DRIVER + 108, frame)
    trace(r, DELETE_YUV, 1)
    trace(r, RELEASE, 2)
    r.call('_._7GCHW_VD', DRIVER, delete)
    return r.rd(DRIVER + 4), r.trace


def draw(r, offset):
    from unicorn import UC_HOOK_MEM_WRITE

    def get_format():
        attr = r.rr(4)
        r.wr(r.rr(5), 0)
        r.wr(r.rr(6), 3)
        r.u.mem_write(r.rr(7), bytes([attr - 8]))

    fifo = []
    r.u.mem_map(FIFO, 0x1000)
    r.u.hook_add(UC_HOOK_MEM_WRITE, lambda u, op, a, size, v, data: fifo.append(v & 0xFFFFFFFF),
                 begin=FIFO, end=FIFO + 3)
    r.wr(DRIVER + 8, A)
    r.wr(DRIVER + 108, FRAME)
    r.wf(DRIVER + 120, 0.5, 2, 3, 322, 243)
    r.wr(FRAME + 4, IMAGE)
    r.wr(IMAGE + 4, (320 << 16) | 240)
    r.wr(IMAGE + 12, 0x10000000 if offset else 0, offset)
    r.at('GXGetVtxAttrFmt', get_format)
    for name, count in [('DCFlushRangeNoSync', 2), (SETUP, 4), ('PPCSync', 0),
                        ('GXBegin', 3), ('GXSetVtxAttrFmt', 5), ('GXSetNumIndStages', 1)]:
        trace(r, name, count)
    r.call('iDraw__7GCHW_VD', DRIVER)
    return fifo, r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class VideoDriver(unittest.TestCase):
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
            hooks(r, unit)
        result = fn(original, *args)
        self.assertEqual(result, fn(candidate, *args))
        return result

    def test_tile_maps(self):
        for fmt in (0, 1, 2, 3, 4, 5, 8, 9):
            width = 16 if fmt < 4 else 24
            tw, th, (tiles, offsets), log = self.check('bigswizzler', tile_maps, fmt, width)
            self.assertEqual(tw, 4 if fmt in (3, 4, 5) else 8)
            self.assertEqual(th, 8 if fmt in (0, 8) else 4)
            size = width * th * 2
            self.assertEqual(calls(log, 'DCFlushRange'), [(A, size), (B, size)])
            self.assertEqual(calls(log, 'release'), [(A,), (B,), (DRIVER,)])
            for y in range(th):
                for x in range(width):
                    # Read the IA8 output in GX 4x4 blocks.
                    i = 2 * ((y // 4 * (width // 4) + x // 4) * 16 + y % 4 * 4 + x % 4)
                    tile, pixel = divmod(y * width + x, tw * th)
                    self.assertEqual(tiles[i:i + 2], bytes([tile, 0]))
                    self.assertEqual(offsets[i:i + 2], bytes([pixel % tw, 128 + pixel // tw - y]))

    def test_yuv_tables(self):
        tables, log = self.check('bigyuvswizzler', palettes)
        self.assertEqual([tuple(t[256:258]) for t in tables], [(255, 128), (128, 85), (42, 128)])
        self.assertEqual(tables[0][1::2], bytes(range(256)))
        self.assertEqual(calls(log, 'DCFlushRange'), [(DRIVER + 512 * i, 512) for i in range(3)])
        self.assertEqual(calls(log, DELETE_MAP), [(A + 128,), (B + 128,)])
        self.assertEqual(calls(log, 'release'), [(DRIVER,)])

    def test_yuv_stages(self):
        log = self.check('bigyuvswizzler', setup)
        self.assertEqual(calls(log, 'GXLoadTexObj'), list(zip(
            [MODE, IMAGE, FRAME, B + 20, B + 64, A + 20, A + 64], range(7))))
        self.assertEqual(calls(log, 'matrix'), [(1, (0.5, 0, 0, 0, 0.25, 0), 4),
                                                (2, (1/16, 0, 0, 0, 1/16, 0), 4)])
        self.assertEqual(calls(log, 'GXSetNumIndStages'), [(4,)])
        self.assertEqual(calls(log, 'GXSetNumTevStages'), [(5,)])
        self.assertEqual([c[2] for c in calls(log, 'GXSetTevOrder')], [0, 0, 1, 2, 2])

    def test_center_and_size(self):
        for w, h, left, top in [(320, 240, 160, 120), (643, 483, -1, -1)]:
            *fields, log = self.check('ea_hwvideodisplaylist', create, w, h)
            self.assertEqual(fields, [DRIVER, DECODER, addr('_vt.7GCHW_VD'), B, 0,
                                      (w, h, 0, left, top, left + w, top + h, 1, 1), MODE])
            self.assertEqual(calls(log, NEW_YUV), [(DRIVER + 12, DRIVER + 76, DRIVER + 44)])
            self.assertEqual([c[2:4] for c in calls(log, 'GXInitTexObjCI')],
                             [(w, h), (w // 2, h // 2), (w // 2, h // 2)])

    def test_release(self):
        for frame in (FRAME, 0):
            for delete in (0, 1):
                vt, log = self.check('ea_hwvideodisplaylist', destroy, frame, delete)
                self.assertEqual(vt, addr('_vt.Q24RCMP12VIDEO_DRIVER'))
                self.assertEqual(log, [(DELETE_YUV, B)] + ([(RELEASE, DECODER, FRAME)] if frame else [])
                                 + ([('release', DRIVER)] if delete else []))

    def test_draw(self):
        for offset in (0, 64):
            fifo, log = self.check('ea_hwvideodisplaylist', draw, offset)
            start, size = IMAGE + (offset or 16), 320 * 240
            self.assertEqual(calls(log, 'DCFlushRangeNoSync'),
                             [(start, size), (start + size * 5 // 4, size // 4), (start + size, size // 4)])
            self.assertEqual(calls(log, SETUP), [(A, DRIVER + 12, DRIVER + 76, DRIVER + 44)])
            self.assertEqual(calls(log, 'GXBegin'), [(0x80, 0, 4)])
            self.assertEqual(calls(log, 'GXSetNumIndStages'), [(0,)])
            self.assertEqual(calls(log, 'GXSetVtxAttrFmt')[-3:], [(0, i, 0, 3, i - 8) for i in (9, 11, 13)])
            vertices = [struct.unpack('>fffIff', struct.pack('>6I', *fifo[i:i + 6]))
                        for i in range(0, len(fifo), 6)]
            self.assertEqual(vertices, [(2 + 320 * u, 3 + 240 * v, 0.5, 0xFFFFFFFF, u, v)
                                        for u, v in [(0, 0), (1, 0), (1, 1), (0, 1)]])


if __name__ == '__main__':
    unittest.main()
