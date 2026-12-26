"""Isolated GR8E69 checks for conversion, font layout and RCMP subtitles.

These use the pinned executable and native units. The draw driver, locale,
allocation and selected font/shape helpers are deterministic stubs.
"""
import json
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import ROOT, Run, addr, memory, native


OBJ, TABLE, TEXT, OUT, BUFFER, DRIVER = [0x10100000 + (i << 16) for i in range(6)]


def encode(value, wide):
    return (value + '\0').encode('utf-16-be' if wide else 'latin-1')


def read_text(r, address, wide):
    step = 2 if wide else 1
    data = bytearray()
    while len(data) < 1024:
        char = memory(r, address + len(data), step)
        if char == bytes(step):
            return data.decode('utf-16-be' if wide else 'latin-1')
        data += char
    raise AssertionError('Unterminated fixture string')


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class FontAndConversions(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def path(self, unit):
        path = native(unit)
        if not (path / 'compiled.elf').is_file():
            self.skipTest('Run reconstruction and comparisons first')
        return path

    def test_conversions(self):
        seen = set()
        for unit in ('endian', 'ai_AIFilter',
                     'propdat', 'script_bsfile', 'script_bsbifunc',
                     'flexprop', 'sprite', 'geometry_cdbobject', 'ai_AreaPathNode'):
            cfg = json.loads((ROOT / 'config/GR8E69' / (unit + '.json')).read_text())
            r = Run(self.path(unit))
            for fn in cfg['functions']:
                name = fn['name']
                if unit in ('propdat', 'script_bsfile', 'script_bsbifunc', 'flexprop', 'sprite', 'geometry_cdbobject', 'ai_AIFilter', 'ai_AreaPathNode') and not name.startswith(('ChangeEndian__', 'offsetPtr__')):
                    continue
                seen.add(name)
                with self.subTest(function=name):
                    if name.startswith('offsetPtr__'):
                        for offset in (0, 0x60):
                            r.wr(OBJ, offset)
                            r.call(name, OBJ, TABLE)
                            self.assertEqual(r.rd(OBJ), TABLE + offset if offset else 0)
                    else:
                        self.assertTrue(name.startswith('ChangeEndian__'))
                        size = 2 if name in ('ChangeEndian__FRUs', 'ChangeEndian__FRs') else 4
                        data = bytes.fromhex('1234face 76543210')
                        r.u.mem_write(OBJ, data)
                        r.call(name, OBJ)
                        self.assertEqual(memory(r, OBJ, 8), data[:size][::-1] + data[size:])
                        r.call(name, OBJ)
                        self.assertEqual(memory(r, OBJ, 8), data)
        self.assertEqual(len(seen), 48)

    def font(self, wide):
        r = Run(self.path('ea_fontdraw'))
        r.rw(13, addr('FONTcurrentdriver') + 0x8000)
        r.wr(addr('FONTcurrentdriver'), DRIVER)
        r.wr(addr('FONTcurrentdriverext') + 4, 0)
        r.wr(OBJ + 8, 96, 0x40000 if wide else 0, 0x0307, TABLE - OBJ)
        r.wf(OBJ + 56, 1, 1)
        for ch in (65, 127):
            glyph = TABLE + (ch - 32) * (16 if wide else 12)
            r.u.mem_write(glyph, struct.pack('>HBB4xbbb3xh', ch, 3, 5, 4, -1, 2, 300))

        def kern():
            r.tracecall('kern', r.rr(5))
            return int(r.rr(5) == 127)

        r.at('FONT_bsearch', lambda: 0)
        r.at('FONT_getkern', kern)
        return r

    def test_fallback_and_line_spacing(self):
        for wide in (False, True):
            r = self.font(wide)
            kind = 'Us' if wide else 'Uc'
            r.u.mem_write(TEXT, encode('a~A\nA', wide))
            r.call('FONT_getrectx__H1Z' + kind + '_P4FONTPCX01PfN32_v',
                   OBJ, TEXT, OUT, OUT + 4, OUT + 8, OUT + 12)
            self.assertEqual(r.rf(OUT, 4), (-1, 2, 604 if wide else 12, 15))
            self.assertEqual(r.trace, [('kern', ch) for ch in (0, 65, 127, 0)])

    def test_font_batches(self):
        r = self.font(False)
        ext = addr('FONTcurrentdriverext')
        r.wr(ext + 4, 1)  # Batch support present, user hook selected below.
        r.wr(ext + 12, 0x80001800)
        r.hooks[0x80001800] = lambda: r.tracecall('batch', r.rr(5), r.rr(6), r.rr(7),
                                                    r.rf(r.rr(4) + 4, 2))
        r.u.mem_write(TEXT, encode('A' * 129, False))
        r.fw(1, 2)
        r.fw(2, 3)
        r.call('FONT_drawtextx__H1ZUc_P4FONTffPCX01Pv_v', OBJ, TEXT, OUT)
        self.assertEqual([t for t in r.trace if t[0] == 'batch'],
                         [('batch', 128, OUT, 1, (2, 3)), ('batch', 1, OUT, 0, (514, 3))])

    def test_frame_boundaries(self):
        r = Run(self.path('ea_avsubtitle'))
        name = 'FindSubtitle__Q24RCMP17AV_SUBTITLE_ARRAYUi'
        r.wr(OBJ, TABLE, 0)
        self.assertEqual(r.call(name, OBJ, 100), 0)
        r.wr(OBJ + 4, 3)
        for i, frame in enumerate((5, 10, 30)):
            r.wr(TABLE + 52 * i + 20, frame)
        for frame, index in ((0, 0), (5, 0), (10, 0), (11, 1), (30, 1), (31, 2)):
            self.assertEqual(r.call(name, OBJ, frame), TABLE + index * 52)

    def wrap(self, wide, value, limit):
        r = Run(self.path('ea_wordwrap'))
        r.u.mem_write(TEXT, encode(value, wide))
        r.wr(addr('_4RCMP.rcmp_sys'), 0x80001800, 0, 123)

        def allocate():
            self.assertEqual(r.text(r.rr(3)), 'RCMP::WordWrapString')
            self.assertEqual((r.rr(5), r.rr(6), r.rr(7)), (0, 0, 123))
            r.tracecall('alloc', r.rr(4))
            return BUFFER

        def copy():
            r.u.mem_write(r.rr(3), memory(r, r.rr(4), r.rr(5)))

        def measure():
            r.wf(r.rr(7), len(read_text(r, r.rr(4), wide)))

        r.hooks[0x80001800] = allocate
        r.at('MEM_copy', copy)
        r.at('MEM_move', copy)
        r.at('USTR_length' if wide else 'strlen',
             lambda: len(read_text(r, r.rr(3), wide)))
        r.at('FONT_getrectw' if wide else 'FONT_getrecta', measure)
        r.fw(1, limit)
        kind = 'Us' if wide else 'c'
        r.call('WordWrapStringT__H1Z' + kind + '_P4FONTfPX01PPX01Pb_v', OBJ, TEXT, OUT, OUT + 4)
        self.assertEqual(read_text(r, TEXT, wide), value)
        return r.rd(OUT), r.rd(OUT + 4), read_text(r, r.rd(OUT), wide), r.trace

    def test_word_wrap(self):
        for wide in (False, True):
            for text, expected in (('ABC', 'ABC'), ('AB CD', 'AB\nCD'),
                                   ('ABCD', 'ABC\nD'), ('ABCDE FG', 'ABC\nDE\nFG')):
                with self.subTest(wide=wide, text=text):
                    owned = expected != text
                    trace = [('alloc', len(encode(expected, wide)))] if owned else []
                    self.assertEqual(self.wrap(wide, text, 4),
                                     (BUFFER if owned else TEXT, owned, expected, trace))

    def subtitle(self, path, wide, owned, pair, valid, *, coordinates=(42, 9, 80, 33),
                 shape_index=0, shapes=True):
        r = Run(path)
        r.wr(OBJ + 16, DRIVER, BUFFER, TABLE if shapes else 0, TABLE, OUT, 1, int(wide))
        r.wr(TABLE + 8, 0x80000000)
        r.wr(TABLE + 16, 2 if valid else 3)
        r.wr(TABLE + 32, shape_index, 0, 0, 0x1111, 0x2222)
        r.wr(OUT, BUFFER)
        r.wr(OUT + 4, 2 if pair else 1, *coordinates)
        r.at('GetNumberOfSubtitle__Q24RCMP17AV_SUBTITLE_ARRAY', lambda: 1)
        r.at('GetSubtitle__Q24RCMP17AV_SUBTITLE_ARRAYUi', lambda: TABLE)
        r.at('GetShape__CQ24EAGL3TAR', lambda: DRIVER)
        r.at('SHAPE_hotspots', lambda: OUT + 8)
        r.at('LOCALE_getstate', lambda: 3)
        r.at('LOCALE_getstr', lambda: TEXT)

        def wrap():
            r.tracecall('wide' if wide else 'narrow', r.rr(3), r.rr(4), r.fr(1))
            r.wr(r.rr(5), BUFFER if owned else TEXT)
            r.wr(r.rr(6), int(owned))

        suffix = 'PUsPPUsPb' if wide else 'PcPPcPb'
        r.at('WordWrapString__FP4FONTf' + suffix, wrap)
        r.call('CreateWrappedStrings__Q24RCMP11VD_SUBTITLE', OBJ)
        return r.trace, r.rd(TABLE + 40), r.rd(TABLE + 44), r.rd(TABLE + 48)

    def test_subtitle_hotspot_width_and_fallback(self):
        for shapes, index, width in ((True, 0, -35), (False, 0, 2**31), (True, 1, 2**31)):
            with self.subTest(shapes=shapes, index=index):
                for path in (None, self.path('ea_subtitlevd')):
                    result = self.subtitle(path, False, False, True, True, coordinates=(12, 7, -23, 40),
                                           shape_index=index, shapes=shapes)
                    self.assertEqual(result, ([('narrow', BUFFER, TEXT, width)], BUFFER if index == 0 else 0,
                                              TEXT, 0))

    def test_subtitle_ownership(self):
        for wide in (False, True):
            for owned, pair, valid in ((True, True, True), (False, False, True), (False, True, False)):
                with self.subTest(wide=wide, owned=owned, pair=pair, valid=valid):
                    trace = [('wide' if wide else 'narrow', BUFFER, TEXT, 38 if pair else 2**31)]
                    expected = (trace if valid else [], BUFFER, TEXT if valid else 0,
                                BUFFER if owned and valid else 0)
                    for path in (None, self.path('ea_subtitlevd')):
                        self.assertEqual(self.subtitle(path, wide, owned, pair, valid), expected)
