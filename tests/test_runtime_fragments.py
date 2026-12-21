"""Isolated original/native checks for the GR8E69 driver, loader and runtime fragments."""

import itertools
import struct
import unittest

import test_explosion_grenade as ppc
from test_ea_audio_runtime import EXACT, BUF, addr, memory
from test_shortlist_partials import Run


def parse(r, case):
    (text, consumed, error, expected), with_end = case
    end, reent = BUF + 128, BUF + 256
    r.rw(13, 0x80459220)
    r.wr(addr("_impure_ptr"), reent)
    r.wr(end, 0xdeadbeef)
    r.cstring(BUF, text)
    r.call("strtod", BUF, end if with_end else 0)
    assert r.rd(end) == (BUF + consumed if with_end else 0xdeadbeef)
    assert r.rd(reent) == error
    bits = struct.pack(">d", r.fr(1))
    if expected is not None:
        assert bits == struct.pack(">d", expected)
    return bits, r.rd(end), r.rd(reent)


def runtime_state(r, which):
    r.rw(13, 0x80459220)
    r.wr(addr("_impure_ptr"), BUF)
    if which == "errno":
        assert r.call("__errno") == BUF
        return r.rr(3)
    table = r.call("localeconv")
    assert r.call("_localeconv_r", BUF + 64) == table
    assert r.text(r.rd(table)) == "."
    assert all(r.text(r.rd(table + i * 4)) == "" for i in range(1, 10))
    assert memory(r, table + 40, 8) == b"\xff" * 8
    return table, memory(r, table, 48)


def grouping(r, case):
    text, expected, in_place = case
    start, size = BUF + 128, BUF + 256
    out = start if in_place else BUF
    r.cstring(start, text)
    r.wr(size, len(text))
    r.u.mem_write(out - 1, b"!")
    if not in_place:
        r.u.mem_write(out, b"?" * 40)
    result = r.call("add_separators", out, start, start + len(text), size)
    assert r.rd(size) == len(expected)
    assert memory(r, result, len(expected)) == expected.encode()
    assert memory(r, out - 1, 1) == b"!"
    assert result == (start if "e" in text.lower() else out)
    return result, memory(r, BUF, 260)


def dma(r, case):
    reuse, size = case
    driver = addr("snddrv")
    slots = driver + 0x9e30
    r.wr(addr("sndgs") + 384, 0x5002)
    r.wr(driver + 0x9dec, 71)
    for i in range(64):
        r.wr(slots + i * 64, -1 if i == 3 else i + 90)
    # Run the real slot allocator. Stop at the boundary with the ARAM queue.
    r.at("OSDisableInterrupts", lambda: r.tracecall("disable") or 1)
    r.at("OSRestoreInterrupts", lambda: r.tracecall("restore", r.rr(3)))
    r.at("ARQPostRequest", lambda: r.tracecall("post", *(r.rr(i) for i in range(3, 11))))
    assert r.call("SNDDRV_dmapost__FUlPvT1Uli", 1, BUF, BUF + 128, size, reuse) == 71
    assert r.rd(driver + 0x9dec) == 72
    slot = 3 if reuse < 0 else reuse
    request = slots + 64 * slot
    rounded = (size + 31) & ~31
    owner = 71 if reuse < 0 else slot + 90
    assert ("post", request + 4, owner, 0, 1, BUF, BUF + 128, rounded,
            addr("SNDDRV_dmcallback__FUl")) in r.trace
    assert r.rd(request) == owner
    assert r.rd(request + 48) == (rounded if reuse < 0 else 0)
    assert r.rd(request + 52) == (0x5002 if reuse < 0 else 0)
    return r.trace, memory(r, slots, 64 * 64)


def xa_loop(r, case):
    mode, first, requests = case
    decoder, data, out = BUF + 0x100, BUF + 0x200, BUF + 0x400
    # Drive the original decoder through the first feed and repeated loop points.
    encoded = b"\x21" + bytes(range(14))
    r.u.mem_write(data, encoded * 8)
    r.wr(BUF + 28, decoder, 0, first, 83, data + 15, mode, data, 112, 0, 0, first, 83)
    r.wf(decoder + 0x98, 2.0, -3.0)
    if mode > 2:
        r.call("Feed__Q23Snd12CEAXABLKDecfPvii", decoder, data, first * 4, first)
    results = []
    for count in requests:
        # decodexac writes two prediction samples before each full output block.
        r.wr(out - 12, 0x12345678, 0, 0)
        r.wr(out + count * 4, 0x87654321)
        result = r.call("SFILTER_unpackxalf__FPviT0T0i", BUF, count, 0, out, 0)
        assert result == count
        assert r.rd(out - 12) == 0x12345678 and r.rd(out + count * 4) == 0x87654321
        results.append((memory(r, BUF, 84), memory(r, decoder, 168), memory(r, out - 8, 8 + count * 4)))
    return results


def pause(r, case):
    shell, multiplayer = case
    r.wr(addr("g_GameFlow") + 4, shell)
    r.wr(addr("g_bInMultiplayerMode"), multiplayer)
    paths = ("szTLT_PauseFileName", "szTLT_MPPauseFileName", "szTLT_ShellFileName")
    for i, name in enumerate(paths):
        r.wr(addr(name), BUF + 64 * i)
        r.cstring(BUF + 64 * i, name)

    def format_name():
        assert r.text(r.rr(4)) == "%s"
        path = r.text(r.rr(5))
        r.cstring(r.rr(3), path)
        return len(path)

    r.at("sprintf", format_name)
    r.at("TLT_LoadFile_Async_Start__FPCci", lambda: r.tracecall(r.text(r.rr(3)), r.rr(4)))
    assert r.call("TLT_Load_StartPause__Fv") == 1
    assert r.trace == [(paths[2 if shell else multiplayer], 0)]
    return r.trace


def pool(r, count):
    nodes = BUF + 64
    r.wr(BUF, nodes, count)
    r.u.mem_write(nodes, b"\xaa" * (64 * (count + 1)))
    r.call("Init__23CAreaSearchNodePoolInit", BUF)
    head = r.rd(addr("s_rsnAreaAStarSearchNodeFreeList"))
    assert head == (nodes + 64 * (count - 1) if count else 0)
    link = head
    for i in reversed(range(count)):
        assert link == nodes + 64 * i
        assert r.rd(link + 8) == r.rd(link + 44) == 0
        link = r.rd(link + 4)
    assert link == 0
    return memory(r, nodes, 64 * (count + 1))


def render(r, count):
    table, entries = BUF + 32, BUF + 256
    r.wr(BUF, table)
    r.slot(table, 120, lambda: r.tracecall(r.rr(3), r.rr(4)), 8)
    for i in range(count):
        r.wr(entries + i * 8, i + 17, 0x12345678)
    r.call("RenderObjectList__15FEGameInterfaceP17FEObjectListEntryUl", BUF, entries, count)
    assert r.trace == [(BUF + 8, i + 17) for i in reversed(range(count))]
    return r.trace


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class RuntimeFragments(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def paired(self, unit, fn, cases):
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_storage_owners(self):
        for unit, name, size, binding in (
            ("ea_filedev_read_start", "gCurRead", 96 + 32768, 1),
            ("script_message_queue", "g_MessageQueue", 1024 * 36, 0),
            ("startup_SearchNode", "s_rsnAreaAStarSearchNodePool", 1228 * 64, 0),
        ):
            with self.subTest(name=name):
                path = EXACT / unit / "compiled.elf"
                if not path.exists():
                    self.skipTest("Build " + unit + " first")
                native = ppc.Elf32(path.read_bytes())
                for image in (ppc.original, native):
                    item, = [s for s in image.symbols() if s["name"] == name and s["size"]]
                    self.assertEqual((item["address"], item["size"], item["binding"]),
                                     (addr(name), size, binding))
                    self.assertEqual(image.sections[item["section"]]["type"], 8)

    def test_number_parser(self):
        # A malformed exponent skips scaling, including the fractional adjustment.
        values = [("", 0, 0, 0.0), ("   ", 0, 0, 0.0), ("  -3.5abc", 6, 0, -3.5),
                  ("+.5", 3, 0, 0.5), ("1.25e+", 4, 0, 125.0), ("-.e11", 0, 0, -0.0),
                  ("1234567890123456789012.34e-15", 29, 0, 1234567.875),
                  ("-1.25e-3X", 8, 0, None), ("-0.00", 5, 0, -0.0),
                  ("1e512", 5, 34, float("inf")), ("1e-600", 6, 34, 0.0),
                  ("1e63", 4, 0, float("inf")), ("2.2.1", 3, 0, None),
                  ("5E+3?", 4, 0, 5000.0), ("0e600", 5, 34, None)]
        self.paired(EXACT / "sn_strtod", parse, itertools.product(values, (False, True)))

    def test_library_state(self):
        for name in ("errno", "locale"):
            self.paired(EXACT / ("newlib_" + name), runtime_state, [name])

    def test_digit_grouping(self):
        values = [("", ""), ("1", "1"), ("123", "123"), ("1234", "1,234"),
                  ("1234567", "1,234,567"), ("123456.78901", "123,456.78901"),
                  ("12345.6e+12", "12345.6e+12"), ("1234E8", "1234E8")]
        self.paired(ppc.BASE / "compare_sn_add_separators", grouping,
                    [(value, expected, same) for value, expected in values for same in (False, True)])

    def test_dma(self):
        self.paired(ppc.BASE / "compare_sound_dma_post", dma, itertools.product((-1, 0, 63), (0, 31, 32, 33)))

    def test_xa_loop(self):
        self.paired(EXACT / "sound_supxalf", xa_loop, itertools.product(
            (0, 2, 3), (28, 33), [(0, 5, 27, 61, 94), (28, 56, 91)]))

    def test_pause(self):
        self.paired(EXACT / "toilet_load_pause", pause, itertools.product((0, 1), repeat=2))

    def test_search_pool(self):
        self.paired(EXACT / "SearchNodePoolInit", pool, [0, 1, 7, 1228])

    def test_reverse_render(self):
        self.paired(EXACT / "fe_game_interface", render, [0, 1, 5])
