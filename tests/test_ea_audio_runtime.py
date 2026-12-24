"""Isolated PowerPC checks for the REAL and EA sound routines in GR8E69."""

import itertools
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

EXACT = ppc.ROOT / "build/reconstruction/units"
VOICES, PLAYER, BUF = 0x10020000, 0x10024000, 0x10028000


def addr(name):
    return ppc.symbols[name]["address"]


def memory(r, start, size):
    return bytes(r.u.mem_read(start, size))


def put(r, a, fmt, *values):
    r.u.mem_write(a, struct.pack(">" + fmt, *values))


def voices(r, rows):
    gs = addr("sndgs")
    r.wr(gs + 496, VOICES)
    put(r, gs + 382, "hI", len(rows), 0x11223344)
    for i, (state, priority, age) in enumerate(rows):
        a = VOICES + 140 * i
        r.wr(a, 0x800 + i)
        put(r, a + 40, "hB", -1, priority)
        r.wr(a + 44, age)
        put(r, a + 105, "B", state)
    return gs


def reserve(r, case):
    gs = voices(r, [(1, 8, 20), (0, 0, 30), (1, 101, 1), (0, 0, 10), (1, 8, 5)])
    r.at("SNDstop", lambda: r.tracecall("stop", r.rr(3)))
    put(r, gs + 60, "B", int(case == "equal"))
    if case == "secondary":
        r.wr(VOICES + 4 * 140, -1)
        put(r, VOICES + 4 * 140 + 40, "h", 0)
    if case == "wrap":
        r.wr(addr("lasthandle.33"), 0x7fffff00)
    count = 2 if case in ("free", "wrap") else 3
    priority = 8 if case in ("equal", "protected") else 9
    r.wr(BUF, -1)
    result = r.call("SNDVOICEI_alloc__FiiPiii", count, priority, BUF, 0, 5)
    if case == "protected":
        assert result == 0xfffffff7 and r.rd(BUF) == 0xffffffff and not r.trace
    else:
        assert result == 1 and r.rd(BUF) == (1 if case == "wrap" else 257)
        expected = (1, 3) if count == 2 else (1, 3, 4)
        assert memory(r, VOICES + 144, count * 2) == struct.pack(">" + "h" * count, *expected)
        assert r.trace == ([] if count == 2 else [("stop", 0x800 if case == "secondary" else 0x804)])
        for i in expected:
            assert r.rd(VOICES + i * 140 + 44) == 0x11223344
    return result, r.rd(BUF), r.trace, memory(r, VOICES, 700)


def release(r, case):
    voices(r, [(1, 8, 10)] * 3)
    for i in range(case):
        put(r, VOICES + i * 140 + 38, "BB", 7, int(i == case - 1))
    order = [0] if case <= 1 else list(reversed(range(case)))
    snapshots = []
    for i in order:
        r.call("SNDVOICEI_free__Fi", i)
        snapshots.append(memory(r, VOICES, 420))
    if case > 1:
        assert snapshots[0][140 * (case - 1) + 105] == 2
    assert all(snapshots[-1][140 * i + 105] == 0 for i in order)
    return snapshots


def equal_power(r, angles):
    r.at("SNDI_sin__Ff", lambda: r.fw(1, math.sin(r.fr(1))))
    r.at("SNDI_cos__Ff", lambda: r.fw(1, math.cos(r.fr(1))))
    r.call("SNDI_equalpower__FP11SNDGAINPAIRiii", BUF, *angles)
    return memory(r, BUF, 8)


def speakers(r, layout):
    gs = addr("sndgs")
    n = len(layout)
    put(r, gs + 71, "B", n)
    put(r, gs + 108 + 12 * n, "H" * n, *layout)
    r.at("SNDSYS_entercritical", lambda: r.tracecall("enter"))
    r.at("SNDSYS_leavecritical", lambda: r.tracecall("leave"))
    r.at("SNDMEMI_allocz__Fi", lambda: r.tracecall("size", r.rr(3)) or BUF)
    r.at("SNDI_sin__Ff", lambda: r.fw(1, math.sin(r.fr(1))))
    r.at("SNDI_cos__Ff", lambda: r.fw(1, math.cos(r.fr(1))))
    r.call("SNDI_precalcaztospkrvol__Fv")
    assert r.trace == [("enter",), ("size", n * 256), ("leave",)]
    assert [r.rd(addr("sndaztospkr") + 4 * i) for i in range(n)] == [BUF + 256 * i for i in range(n)]
    result = memory(r, BUF, n * 256)
    if n == 1:
        assert result == bytes([127]) * 256
    else:
        for i, angle in enumerate(layout):
            assert result[i * 256 + (angle >> 8)] == 255
    return result


def create(r, case):
    table = addr("sndpps") + 772
    put(r, addr("sndgs") + 70, "B", 2)
    r.wr(table, PLAYER, PLAYER if case == "full" else 0)
    r.at("SNDSYS_entercritical", lambda: r.tracecall("enter"))
    r.at("SNDSYS_leavecritical", lambda: r.tracecall("leave"))
    r.at("SNDPLATFORM_packetoverhead__Fv", lambda: 256)
    r.at("SNDPLATFORM_packetplaycreate__FiPv", lambda: -9 if case == "failed" else 0)
    result = r.call("SNDPKTPLAY_create", 11, 22, 33, BUF, 256 + 156 + 32 * 7)
    assert r.trace == [("enter",), ("leave",)]
    assert result == {"full": 0xfffffff7, "failed": 0xfffffffa, "ok": 1}[case]
    if case == "ok":
        assert r.rd(table + 4) == BUF + 256 and memory(r, BUF + 320, 2) == b"\x00\x07"
        assert memory(r, BUF + 336, 16) == struct.pack(">4I", BUF, 11, 22, 33)
    return result, memory(r, table, 8), memory(r, BUF + 256, 156)


def start(r, case):
    gs = voices(r, [(0, 0, 0)] * 4)
    r.wr(addr("sndpps") + 772, PLAYER)
    r.wr(PLAYER, -1)
    put(r, gs + 76, "BBHH", 2, 0, 0x220, 0x24)
    put(r, gs + 51, "B", 2)
    fmt, attr, opts = BUF, BUF + 32, BUF + 128
    put(r, fmt, "HBB", 32000, 2, 5)
    put(r, attr, "h6BH", -33, 0, 44, 0, 80, 2, 0, 0x80 if case == "no-mode" else 0)
    put(r, attr + 12, "HH", 0x4000, 0xc000)
    r.wr(attr + 24, BUF + 512, BUF + 1024)
    put(r, opts, "6B", 100, 50, 0, 0, 120, 74)
    put(r, opts + 12, "6H", 4096, 7, 0, 9, 10, 11)

    def play():
        r.tracecall("play", *(r.rr(i) for i in range(3, 9)))
        return -6 if case == "failed" or (case == "retry" and len(r.trace) == 1) else 0

    # Use the real render-mode, voice-range, allocation, release and channel helpers.
    for name in ("iSNDcalcpitch__Fi", "iSNDcalcvol__Fi", "SNDI_calcfxlevel__Fii"):
        r.at(name, lambda: None)
    r.at("SNDPLATFORM_packetplay__FiiiiiiP15SNDSAMPLEFORMATP13SNDSAMPLEATTR", play)
    result = r.call("SNDPKTPLAY_start", 0, fmt, attr, opts)
    expected = {"ok": 256, "retry": 514, "failed": 0xfffffffa, "no-mode": 0xffffffff}
    assert result == expected[case] and r.rd(PLAYER) == result, (result, r.trace)
    assert len(r.trace) == {"ok": 1, "retry": 2, "failed": 2, "no-mode": 0}[case]
    if case in ("failed", "retry"):
        assert memory(r, VOICES + 105, 1) == b"\0"
    return result, r.trace, memory(r, PLAYER, 156), memory(r, VOICES, 560)


def print_channels(r):
    r.rw(13, addr("_SDA_BASE_"))
    r.wr(addr("PRINTinitialized"), 0)
    devices, channels = addr("PRINTdevicelist"), addr("PRINTchannellist")
    r.wr(devices + 16, r.callback(0x1000a000, lambda: r.tracecall("console", r.rr(3), r.text(r.rr(4)))))
    r.wr(devices + 28, r.callback(0x1000a010, lambda: r.tracecall("debugger", r.rr(3), r.text(r.rr(4)))))
    r.at("vsprintf", lambda: r.cstring(r.rr(3), "ok"))
    r.call("PRINT_vstring", 2, BUF, BUF)
    r.call("PRINT_vstring", 3, BUF, BUF)
    r.call("PRINT_setdevicestate", 2, 1)
    r.call("PRINT_setchannelstate", 0, 0)
    r.wr(channels + 28, 0x40000005)
    r.call("PRINT_setchannelstate", 1, 3)
    r.call("PRINT_init")
    r.call("PRINT_vstring", 3, BUF, BUF)
    assert r.rd(channels + 28) == 0xc0000005
    assert r.trace == [("console", 2, "ok"), ("console", 3, "ok"), ("debugger", 3, "ok")]
    return r.trace, memory(r, devices, 96), memory(r, channels, 512)


def pitch(r, case):
    voices(r, [(1, 5, 0)])
    put(r, VOICES + 100, "B", 72)
    put(r, VOICES + 104, "B", 2)
    put(r, VOICES + 128, "HhhHH", 200, -300, 32, 2048 if case == "cached" else 0, 8192)
    if case == "tables":
        r.wr(VOICES + 116, BUF)
        r.wr(VOICES + 124, BUF + 128)
        # The table returns signed -106. Both wheel paths then subtract 64.
        put(r, BUF + 72, "B", 150)
        put(r, BUF + 130, "B", 96)

    def convert():
        r.tracecall("detune", struct.unpack(">i", struct.pack(">I", r.rr(3)))[0])
        return 4096

    r.at("iSNDdetunetolinear__Fi", convert)
    r.call("iSNDcalcpitch__Fi", 0)
    expected = {"cached": [], "plain": [("detune", -6)], "tables": [("detune", 928)]}
    assert r.trace == expected[case], r.trace
    assert memory(r, VOICES + 138, 2) == struct.pack(">H", 4096 if case == "cached" else 8192)
    return r.trace, memory(r, VOICES, 140)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class AudioRuntime(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        return Run(), Run(unit)

    def paired(self, unit, fn, cases):
        for case in cases:
            with self.subTest(case=case):
                first, second = self.runs(unit)
                self.assertEqual(fn(first, case), fn(second, case))

    def test_voice_reservation(self):
        self.paired(EXACT / "sound_salloc_alloc", reserve,
                    ["free", "protected", "equal", "secondary", "wrap"])

    def test_voice_release(self):
        self.paired(ppc.built_unit("sound_salloc_free"), release, range(4))

    def test_equal_power(self):
        self.paired(EXACT / "sound_equalpower", equal_power,
                    [(16384, -16383, 0), (8192, 0, 0), (8192, 0, 8192), (32768, 49152, 36000)])

    def test_speaker_tables(self):
        self.paired(ppc.built_unit("sound_satospkr_table"), speakers,
                    [(0,), (0x4000, 0xc000), (0x4000, 0x8000, 0xc000),
                     (0x2000, 0x6000, 0xa000, 0xe000),
                     # Exercise the branch for more than four channels with synthetic layouts.
                     (0x2000, 0x5000, 0x8000, 0xb000, 0xe000),
                     (0x1000, 0x3000, 0x5000, 0x7000, 0x9000, 0xb000)])

    def test_packet_creation(self):
        self.paired(ppc.built_unit("sound_spktplay"), create, ["ok", "failed", "full"])

    def test_packet_start(self):
        self.paired(ppc.built_unit("sound_spktplay_start"), start, ["ok", "retry", "failed", "no-mode"])

    def test_print_channels(self):
        first, second = self.runs(EXACT / "ea_printstr")
        self.assertEqual(print_channels(first), print_channels(second))

    def test_pitch_modulation(self):
        self.paired(EXACT / "sound_scalcpitch", pitch, ["cached", "plain", "tables"])

    def test_master_lookup(self):
        for r in self.runs(EXACT / "sound_sdrv_master"):
            gs = voices(r, [(1, 0, 0)] * 5)
            put(r, gs + 51, "B", 2)
            put(r, VOICES + 4 * 140 + 40, "h", 2)
            self.assertEqual(r.call("SNDDRV_getmastervoice__Fi", 1), 3)
            self.assertEqual(r.call("SNDDRV_getmastervoice__Fi", 2), 2)

    def test_memory_class_queries(self):
        for r in self.runs(EXACT / "ea_memclass"):
            table = addr("memclass")
            for first in (2, 3, 63, 64):
                r.wr(table, *[BUF if n < first else 0 for n in range(64)])
                self.assertEqual(r.call("MEMCLASS_getfree"), first)

        for r in self.runs(EXACT / "ea_memunused"):
            # The original resolves mb_default through the small-data base.
            r.rw(13, addr("mb_default") + 32716)
            r.wr(addr("mb_default"), 3)
            r.wr(addr("memclass") + 12, VOICES, PLAYER)
            r.wr(BUF, 0, 4096)

            def largest():
                self.assertEqual((r.rr(4), r.rr(5)), (0, 0))
                return BUF if r.rr(3) == VOICES else 0

            r.at("FREE_findlargest__FP8MEMCLASSii", largest)
            for flags, value in ((0, 4096), (0x203, 4096), (4, 0)):
                self.assertEqual(r.call("MEM_largestunused", flags), value)

        for r in self.runs(EXACT / "ea_memstd"):
            self.assertEqual(r.call("MEM_name", BUF), 0)

    def test_prime_delays(self):
        for r in self.runs(EXACT / "sound_SNDI_findprime"):
            for n in (0, 1, 2, 3, 4, 15, 16, 17, 48, 49, 50, 3200):
                self.assertEqual(r.call("SNDI_cheapsqrt__Fi", n), math.isqrt(n))
                prime = max(3, n)
                while any(prime % i == 0 for i in range(2, math.isqrt(prime) + 1)):
                    prime += 1
                self.assertEqual(r.call("SNDI_findprime__Fii", 1000, n), prime)

    def test_timer_callbacks(self):
        for r in self.runs(EXACT / "sound_sserver_timer"):
            gs = addr("sndgs")
            callback = r.callback(0x1000b000, lambda: r.tracecall("tick", r.rr(3)))
            r.wr(gs + 436, BUF)
            r.wr(BUF, BUF + 16, 0, callback, 55, 0, 0, callback, 66)
            for tick in (0, 1, 1, 3):
                r.wr(gs + 448, tick)
                r.call("SNDSYSI_variabletimerservice__Fv")
            self.assertEqual(r.trace, [("tick", 55), ("tick", 66)] * 2)

    def test_patch_key_wrap(self):
        for r in self.runs(EXACT / "sound_stagpat_key"):
            voices(r, [(1, 8, 1), (0, 8, 1)])
            put(r, VOICES + 38, "B", 1)
            put(r, VOICES + 140 + 38, "B", 2)
            put(r, addr("freekey.30"), "B", 255)
            self.assertEqual(r.call("SNDBANKI_findfreekey__Fv"), 2)
            self.assertEqual(r.call("SNDBANKI_findfreekey__Fv"), 3)

    def test_forward_copy_alignment_and_tails(self):
        pattern = bytes(range(128))
        for unit, name in [("ea_memcopy", "MEM_copy"), ("sound_smemcpy", "SNDI_memcpy")]:
            for r in self.runs(EXACT / unit):
                for src, dst, length in itertools.product(range(4), range(4), [-1, *range(34)]):
                    expected = bytearray(pattern)
                    n = max(0, length)
                    expected[dst:dst+n] = pattern[64+src:64+src+n]
                    r.u.mem_write(BUF, pattern)
                    r.call(name, BUF + dst, BUF + 64 + src, length)
                    self.assertEqual(memory(r, BUF, 128), expected, (unit, src, dst, length))
                r.call(name, BUF, BUF, 16)
                self.assertEqual(memory(r, BUF, 128), expected)

    def test_remaining_voice_time(self):
        for r in self.runs(EXACT / "sound_sover_time"):
            voices(r, [(1, 2, 3)] * 2)
            r.at("SNDVOICEI_get__Fi", lambda: 0 if r.rr(3) == 17 else -1)

            def next_key():
                key = r.rr(4)
                n = (r.rd(key) + 1) & 0xffffffff
                r.wr(key, n)
                return int(n < 2)

            r.at("iSNDpatchkey__FiPi", next_key)
            r.at("SNDPLATFORM_getcurframe__Fi", lambda: 100)
            for i, scale in enumerate([4096, 2048]):
                v = VOICES + 140 * i
                r.wr(v + 20, 400, 0)
                put(r, v + 32, "H", 1000)
                put(r, v + 106, "H", scale)
                put(r, v + 138, "H", 4096)
            self.assertEqual(r.call("SNDtimeremaining", 0), 0xfffffff9)
            self.assertEqual(r.call("SNDtimeremaining", 17), 60)
            r.wr(VOICES + 140 + 24, 1)
            self.assertEqual(r.call("SNDtimeremaining", 17), 30)
            put(r, VOICES + 138, "H", 16)
            self.assertEqual(r.call("SNDtimeremaining", 17), 0x7fffffff)

    def test_async_patch_modes(self):
        for r in self.runs(EXACT / "sound_sresopat"):
            def parse():
                cursor, header = r.rr(3), r.rr(4)
                i = (r.rd(cursor) - BUF - 4) // 16
                self.assertIn(i, range(3))
                r.wr(cursor, r.rd(cursor) + 16)
                put(r, header + 24, "H", 1 << i)
                return int(i < 2)

            def mode():
                return struct.unpack(">H", memory(r, r.rr(3) + 24, 2))[0]

            r.at("SNDI_parsetimbre__FPPvP15SNDIPATCHHEADER", parse)
            r.at("SNDPLATFORM_asyncresolvetimbre__FP15SNDIPATCHHEADERPcPi",
                 lambda: r.tracecall("resolve", mode(), r.rr(4), r.rr(5)))
            r.at("SNDBANKI_userdatacallback__FP15SNDIPATCHHEADERi",
                 lambda: r.tracecall("user", mode(), r.rr(4)))
            result = r.call("SNDBANKI_asyncresolvepatch__FiP11TAGGEDPATCHPcPi",
                            5, BUF, BUF + 64, BUF + 128)
            self.assertEqual(result, 0)
            self.assertEqual(r.trace, [
                ("resolve", 1, BUF + 64, BUF + 128), ("user", 1, 0),
                ("resolve", 4, BUF + 64, BUF + 128), ("user", 4, 0),
            ])

    def test_lowpass_coefficients(self):
        for r in self.runs(EXACT / "sound_sflpf_modify"):
            for cutoff, scale in [(0, 256), (1000, 128), (2000, 0)]:
                r.wr(BUF + 64, cutoff, 8000, scale)
                r.wf(BUF + 28, 0.75, -1.0, -1.0)
                r.call("SFILTER_modifyLPFRC__FP10LPFRCSTATEPi", BUF, BUF + 64)
                gain = cutoff / 4000
                self.assertEqual(r.rf(BUF + 28), (0.75, (1 - gain) * scale / 256,
                                                 gain * scale / 256))
