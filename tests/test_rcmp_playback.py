"""Isolated original/native PowerPC checks for RCMP playback and subtitles."""
import re
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import ROOT, Run, addr, memory, native, trace

PLAYER, VIDEO, AUDIO, FRAME, CODEC, TABLE, DECODER, OUT, POOL = [
    0x10100000 + i * 0x10000 for i in range(9)
]
SYS = '_4RCMP.rcmp_sys'
CHOOSE = 'ChooseCodec__Q24RCMP7DECODERPQ24RCMP5CODECPQ24RCMP5CHUNK'
CREATE = 'Init__Q24RCMP9AV_PLAYERPCciiT1iiQ34RCMP9AV_PLAYER9LOAD_ENUMQ34RCMP9AV_PLAYER10SOUND_ENUM'
PARSE = 'Init__Q24RCMP17AV_SUBTITLE_ARRAYPvUi'
GET = 'GetFrame__Q24RCMP7DECODERUi'
READ = 'GetRCMPChunk__Q24RCMP9AV_PLAYERPQ24RCMP7DECODERPPQ24RCMP5CHUNK'
FREE = 'FreeChosenCodec__Q24RCMP7DECODER'
START = 'StartSound__Q24RCMP12AUDIO_PLAYER'
SPEED = 'SetSpeed__Q24RCMP9AV_PLAYERUi'


def allocator(r):
    blocks = iter(POOL + i * 4096 for i in range(4))

    def allocate():
        ptr = next(blocks)
        r.tracecall('allocate', r.text(r.rr(3)), r.rr(4), ptr)
        return ptr

    r.wr(addr(SYS), 0x80001300, 0x80001304, 9)
    r.hooks[0x80001300] = allocate
    r.hooks[0x80001304] = lambda: r.tracecall('free', r.rr(3))


def numbers(r):
    def strtol():
        start = r.rr(3)
        digits = re.match(r'\s*[+-]?\d+', r.text(start))
        r.wr(r.rr(4), start + (digits.end() if digits else 0))
        return int(digits.group()) if digits else 0

    r.at('strtol', strtol)
    r.at('strlen', lambda: len(r.text(r.rr(3))))


def parse(r, script):
    allocator(r)
    numbers(r)
    r.cstring(VIDEO, script)
    r.wr(OUT, 1, 2)
    r.call(PARSE, OUT, VIDEO, len(script))
    entries, count = r.rd(OUT), r.rd(OUT + 4)
    rows = [struct.unpack('>ii7I4B3I', memory(r, entries + 52 * i, 52)) for i in range(count)]
    return entries, rows, memory(r, VIDEO, len(script)), r.trace


def number(r, s):
    numbers(r)
    r.cstring(VIDEO, s)
    r.wr(OUT, VIDEO, len(s), 101)
    result = r.call('ReadNumber__FPPcPUiPi', OUT, OUT + 4, OUT + 8)
    return result, r.rd(OUT), r.rd(OUT + 4), r.rd(OUT + 8), memory(r, VIDEO, len(s))


def init(r, separate, load, enabled, sound, valid=True):
    allocator(r)
    if not valid:
        r.wr(addr(SYS) + 4, 0)
    r.u.mem_write(PLAYER, b'\xaa' * 120)
    r.at('SNDSYS_inited', lambda: int(enabled))
    r.at('MEM_fill', lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)))
    streams = iter([10, 20])
    r.at('STREAM_create', lambda: next(streams))
    trace(r, 'STREAM_taphandle', 2, 30)
    trace(r, 'STREAM_setfilter', 5)
    trace(r, 'STREAM_setpriority', 3)
    trace(r, 'DEBUG_break')
    trace(r, 'STREAM_queuefile', 4, 100)
    trace(r, 'ASYNCFILE_load', 2, 200)
    trace(r, 'STREAM_queuemem', 4, 300)
    # The ninth argument including this is passed on the stack.
    r.wr(0x10FF0008, sound)
    r.call(CREATE, PLAYER, VIDEO, 600, 800, AUDIO if separate else 0, 100, 400, load)
    return struct.unpack('>30I', memory(r, PLAYER, 120)), r.trace


def first(r, separate, sound, stream):
    allocator(r)
    r.wr(PLAYER + 20, separate, 1, int(not sound), 0, 7, 0, 8 if separate else 0, 10, 20)
    # The timer divides by a bus clock ratio through libgcc's small-data table.
    r.rw(13, addr('_SDA_BASE_'))
    r.wr(0x800000F8, 162000000)

    def release():
        r.wr(r.rr(4), VIDEO if r.rr(3) == 7 else AUDIO)
        r.wr(r.rr(5), 800 if r.rr(3) == 7 else 400)

    def queue():
        r.tracecall('queue', r.rr(3), r.rr(4), r.rr(5))
        return 100 + r.rr(3)

    def audio():
        r.tracecall('audio', r.rr(4), r.rr(5))
        r.wr(r.rr(3) + 12, stream)
        return r.rr(3)

    def clock():
        r.rw(4, 250)
        return 0

    r.at('ASYNCFILE_release', release)
    r.at('STREAM_queuemem', queue)
    r.at('__Q24RCMP12AUDIO_PLAYERii', audio)
    r.at('OSGetTime', clock)
    r.at('Update__Q24RCMP11AV_MS_TIMER', lambda: r.wr(r.rr(3) + 8, 0, 405000))
    trace(r, 'STREAM_setpriority', 3)
    trace(r, GET, 2, FRAME)
    trace(r, START, 1)
    trace(r, SPEED, 2)
    result = r.call('GetFirstFrame__Q24RCMP9AV_PLAYERUii', PLAYER, 3, 47)
    return result, struct.unpack('>30I', memory(r, PLAYER, 120)), r.trace


def chunk(r, accepted, previous, status):
    allocator(r)
    r.wr(PLAYER + 48, 10)
    r.wr(DECODER + 20, previous)
    r.wr(OUT, 42)
    r.u.mem_write(VIDEO, b'MADk\x34\x12\x00\x00')
    r.u.mem_write(AUDIO, b'SCxx')
    data = iter([AUDIO, 0, VIDEO] if accepted else [AUDIO, 0])
    done = iter([0, int(not accepted)])
    r.at('STREAM_get', lambda: next(data))
    r.at('STREAM_isendofstream', lambda: next(done))
    trace(r, 'SYNCTASK_run', 1)
    trace(r, 'STREAM_release', 2)
    r.at('MAD_CODEC_is_chunk_for_codec__4RCMPUi', lambda: int(r.rr(3) == 0x4D41446B))
    trace(r, 'MAD_CODEC_create__4RCMPv', 0, CODEC)
    trace(r, CHOOSE, 3, status)
    trace(r, FREE, 1)
    r.call(READ, PLAYER, DECODER, OUT)
    return r.rd(OUT), struct.unpack('>III', memory(r, POOL, 12)), r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class Playback(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, fn, *args):
        path = native(unit) if unit else ROOT / 'build/reconstruction/units/ea_subtitle_parser'
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + path.name + ' first')
        result = fn(Run(), *args)
        self.assertEqual(result, fn(Run(path), *args))
        return result

    def test_system_and_selection(self):
        def system(r):
            r.wr(PLAYER, 1, 2, 3, 4)
            r.call('__Q24RCMP11RCMP_SYSTEM', PLAYER)
            return struct.unpack('>4I', memory(r, PLAYER, 16))

        def choose(r):
            r.wr(CODEC, TABLE)
            r.slot(TABLE, 16, lambda: 2 if (r.rr(3), r.rr(4), r.rr(5)) == (CODEC, DECODER, VIDEO) else 1)
            result = r.call(CHOOSE, DECODER, CODEC, VIDEO)
            return result, r.rd(DECODER), r.rd(DECODER + 20)

        self.assertEqual(self.check('rcmpbase_system', system), (0, 0, 3, addr('_vt.Q24RCMP11RCMP_SYSTEM')))
        self.assertEqual(self.check('rcmpbase_choose', choose), (2, VIDEO, CODEC))

    def test_subtitle_numbers(self):
        self.assertEqual(self.check(None, number, '17\tX'), (1, VIDEO, 2, 17, b'17\0X'))
        self.assertEqual(self.check(None, number, '17\tXY'), (1, VIDEO, 3, 17, b'17\tXY'))
        self.assertEqual(self.check(None, number, 'bad\n'), (0, VIDEO, 4, 101, b'bad\n'))

    def test_subtitle_columns(self):
        script = ('FRAME\tSTRINGID\tWIDTH\tHEIGHT\tJUSTIFY_X\tJUSTIFY_Y\tSHAPE\tX\tY\tA\tR\tG\tB\n'
                  '12\t7\t240\t32\tLeft\tTOP\t1\t-15\t11\t220\t55\t33\t11\n'
                  '25\t9\t\t\tCENTER\tbad\t0\t0\t22\t255\t0\t66\t77\n')
        entries, rows, data, log = self.check('ea_subtitle_parser', parse, script)
        self.assertEqual((entries, data), (POOL + 8, script.encode()))
        self.assertEqual(log, [('allocate', '', 112, POOL)])
        self.assertEqual(rows, [(-15, 11, 240, 32, 7, 12, 3, 1, 1, 220, 55, 33, 11, 0, 0, 0),
                                (0, 22, 240, 32, 9, 25, 2, 1, 0, 255, 0, 66, 77, 0, 0, 0)])
        self.assertEqual(self.check('ea_subtitle_parser', parse, '  \n'), (0, [], b'  \n', []))

    def test_subtitle_header_scan(self):
        unit = 'ea_subtitle_parser'
        self.assertEqual(self.check(unit, parse, ''), (0, [], b'', []))
        script = 'B\tY\tX\tSTRINGID\tFRAME\n33\t-6\t18\t41\t7\n'
        entries, rows, data, log = self.check(unit, parse, script)
        self.assertEqual((entries, data), (POOL + 8, script.encode()))
        self.assertEqual(log, [('allocate', '', 60, POOL)])
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0][:2], (18, -6))
        self.assertEqual(rows[0][4:6], (41, 7))
        self.assertEqual(rows[0][12], 33)

        # The search crosses newlines. A preamble becomes the header row.
        _, rows, _, log = self.check(unit, parse, 'intro\n\n' + script)
        self.assertEqual(log, [('allocate', '', 164, POOL)])
        self.assertEqual([row[12] for row in rows], [255, 255, 33])
        self.assertEqual(rows[2][4:6], (0xFFFFFFFF, 0xFFFFFFFF))

    def test_stream_modes(self):
        for separate in (0, 1):
            for load, service in enumerate(('STREAM_queuefile', 'ASYNCFILE_load', 'STREAM_queuemem')):
                for enabled, sound in ((1, 0), (0, 0), (1, 1)):
                    fields, log = self.check('ea_avplayer_init', init, separate, load, enabled, sound)
                    muted = int(not enabled or sound)
                    self.assertEqual(fields[5:8], (separate, load, muted))
                    self.assertEqual(fields[12:14], (10, 20 if separate else 30))
                    self.assertEqual(sum(c[0] == service for c in log), 1 + separate)
                    audio_filter = [c for c in log if c[0] == 'STREAM_setfilter' and c[3] == 0xFFFF]
                    self.assertEqual(audio_filter[0][-1], 0xFFFFFFFF if muted else (1 if separate else 2))
        _, log = self.check('ea_avplayer_init', init, 0, 0, 1, 0, False)
        self.assertEqual(log, [('DEBUG_break',)])

    def test_first_frame(self):
        for separate in (0, 1):
            for sound, stream in ((1, 42), (1, -1), (0, -1)):
                result, fields, log = self.check('ea_avplayer_first_frame', first, separate, sound, stream)
                self.assertEqual((result, fields[29]), (FRAME, FRAME))
                self.assertEqual(fields[14:17], (110, 120 if separate else 110, 47))
                self.assertEqual(fields[19:23], (10, 0, int(sound and stream >= 0), 0))
                self.assertEqual(fields[24], PLAYER)
                self.assertEqual(sum(c[0] == START for c in log), sound)
                self.assertEqual(log[-1], (SPEED, PLAYER, 4096))

    def test_frame_time(self):
        def get(r, frame):
            r.wr(PLAYER + 100, DECODER)
            trace(r, GET, 2, FRAME)
            trace(r, 'GetCurrentFrameNumber__Q24RCMP7DECODER', 1, 31)
            r.fw(1, frame)
            result = r.call('GetFrame__Q24RCMP9AV_PLAYERf', PLAYER)
            return result, r.rf(PLAYER + 72, 1)[0], r.rd(PLAYER + 68), r.trace[0]
        for frame in (4.75, 2147483648.0):
            self.assertEqual(self.check('ea_avplayer_get_frame', get, frame),
                             (FRAME, frame, 31, (GET, DECODER, int(frame))))

    def test_stream_chunks(self):
        for accepted, previous, status in ((0, 0, 0), (1, CODEC, 0), (1, 0, 1), (1, 0, 2)):
            obj, words, log = self.check('ea_avplayer_get_chunk', chunk, accepted, previous, status)
            self.assertEqual(obj, POOL if accepted else 0)
            if accepted:
                self.assertEqual(words, (VIDEO, VIDEO, 0x1234))
            self.assertIn(('STREAM_release', 10, AUDIO), log)
            self.assertEqual((CHOOSE, DECODER, CODEC, POOL) in log, bool(accepted and not previous))
            self.assertEqual((FREE, DECODER) in log, bool(accepted and not previous and status != 2))


if __name__ == '__main__':
    unittest.main()
