"""Optional PowerPC checks for restored SDK fragments and SN diagnostics.

Call boundaries are stubbed. Hardware registers and disc reads use synthetic
data. These tests do not boot a game or access physical devices.
"""

import math
import unittest

import test_explosion_grenade as ppc
from test_ea_audio_runtime import EXACT, BUF, addr, memory, put
from test_shortlist_partials import Run


def stub(r, name, nargs=0, result=0):
    def callback():
        r.tracecall(name, *(r.rr(i + 3) for i in range(nargs)))
        return result
    r.at(name, callback)


def font(r, fmt):
    image = BUF + 128
    r.wr(addr("FontData"), BUF)
    put(r, BUF + 24, "H", fmt)
    r.wr(BUF + 40, 32, 0x11335577)
    # The aligned destination starts one byte after the packed source.
    r.u.mem_write(image - 1, b"\x1b" * 16)
    stub(r, "DCStoreRange", 2)
    r.call("ExpandFontSheet", image - 1, image)
    assert r.trace == [("DCStoreRange", image, 32)]
    expected = b"\x13\x57" * 16 if fmt == 0 else b"\x11\x33\x55\x77" * 8
    assert memory(r, image, 32) == expected
    return r.trace, memory(r, image, 32)


def light(r, kind):
    def cosine():
        r.tracecall("cosf", r.fr(1))
        r.fw(1, 0.5)
    r.at("cosf", cosine)
    r.fw(1, 60.0)
    r.call("GXInitLightSpot", BUF, kind)
    assert len(r.trace) == 1 and abs(r.trace[0][1] - math.pi / 3) < 1e-6
    if kind == 0:
        assert r.rf(BUF + 16) == (1.0, 0.0, 0.0)
    if kind == 2:
        assert r.rf(BUF + 16) == (-1.0, 2.0, 0.0)
    return r.trace, memory(r, BUF, 64)


def protect(r, case):
    logical, physical = case
    r.wr(0x800000f0, logical)
    r.wr(0x80000028, physical)
    stub(r, "OSDisableInterrupts", 0, 1)
    for name, argc in [("__OSMaskInterrupts", 1), ("__OSSetInterruptHandler", 2),
                       ("OSRegisterResetFunction", 1), ("DCInvalidateRange", 2),
                       ("RealMode", 1), ("__OSUnmaskInterrupts", 1), ("OSRestoreInterrupts", 1)]:
        stub(r, name, argc)
    r.call("__OSInitMemoryProtection")
    assert r.trace[-1] == ("OSRestoreInterrupts", 1)
    if logical == 0x1800000 and physical > logical:
        assert ("DCInvalidateRange", 0x81800000, 0x1800000) in r.trace
    assert [t[1] for t in r.trace if t[0] == "__OSSetInterruptHandler"] == list(range(5))
    return r.trace, memory(r, 0xcc004000, 64)


def reboot(r, case):
    streaming, gcam, wait = case
    r.wr(addr("__OSIsGcam"), gcam)
    r.wr(addr("SaveStart"), BUF)
    r.wr(addr("SaveEnd"), BUF + 32)
    put(r, BUF + 8, "B", streaming)
    r.wr(0x800000f8, 162000000)
    count = 0

    def read():
        _, dst, length, offset = (r.rr(i) for i in range(3, 7))
        r.tracecall("read", dst, length, offset, r.rr(7), r.rr(8))
        if offset == 0x2440:
            r.wr(dst + 20, 0x120, 33)
        return 1

    def prepare():
        r.tracecall("prepare", r.rr(3))
        if not wait:
            r.wr(addr("Prepared"), 1)

    def check():
        nonlocal count
        count += 1
        r.tracecall("check", count)
        r.wr(addr("Prepared"), 1)
        return 1

    def timer():
        r.rw(4, 100)
        return 0

    def status():
        r.tracecall("status", r.rr(3))
        return int(wait and sum(t[0] == "status" for t in r.trace) == 1)

    r.at("DVDReadAbsAsyncPrio", read)
    r.at("__DVDPrepareResetAsync", prepare)
    r.at("DVDCheckDisk", check)
    r.at("OSGetTime", timer)
    r.at("DVDGetCommandBlockStatus", status)
    stub(r, "DVDGetCurrentDiskID", 0, BUF)
    for name, argc in [
        ("OSDisableInterrupts", 0), ("OSClearContext", 1), ("OSSetCurrentContext", 1),
        ("DVDInit", 0), ("DVDSetAutoInvalidation", 1), ("DVDResume", 0),
        ("__OSMaskInterrupts", 1), ("__OSUnmaskInterrupts", 1), ("OSEnableInterrupts", 0),
        ("__OSDoHotReset", 1), ("AISetStreamVolLeft", 1), ("AISetStreamVolRight", 1),
        ("DVDCancelStreamAsync", 2), ("AISetStreamPlayState", 1),
        ("ICInvalidateRange", 2), ("ICFlashInvalidate", 0), ("Run", 1),
    ]:
        stub(r, name, argc)
    r.call("__OSReboot", 0x11223344, 2)
    assert r.trace[-1] == ("Run", 0x81300000)
    assert ("read", 0x81300000, 64, 0x2580, 0, 0) in r.trace
    assert ("ICInvalidateRange", 0x81300000, 64) in r.trace
    assert (("AISetStreamPlayState", 0) in r.trace) == bool(streaming and not gcam)
    assert r.rd(0x812fdff0) == BUF and r.rd(0x812fdfec) == BUF + 32
    assert r.rd(0x817ffffc) == 0 and r.rd(0x817ffff8) == 0
    return r.trace, memory(r, 0x800030e0, 16)


def shutdown(r, fail_once):
    queue = addr("ResetFunctionQueue")
    info = BUF
    failed = False

    def reset_first():
        nonlocal failed
        r.tracecall("first", r.rr(3))
        if fail_once and not failed:
            failed = True
            return 0
        return 1

    def reset_second():
        r.tracecall("second", r.rr(3))
        return 1

    r.wr(queue, info, info + 16)
    r.wr(info, r.callback(0x1000b000, reset_first), 1, info + 16, 0)
    r.wr(info + 16, r.callback(0x1000b004, reset_second), 2, 0, info)
    r.wr(0x800000dc, 0)
    for name in ("OSDisableScheduler", "__OSStopAudioSystem", "OSDisableInterrupts", "LCDisable"):
        stub(r, name)
    stub(r, "__PADDisableRecalibration", 1)
    stub(r, "__OSSyncSram", 0, 1)
    stub(r, "memset", 3)
    r.call("OSResetSystem", 2, 0, 0)
    calls = [t for t in r.trace if t[0] in ("first", "second")]
    assert calls == ([("first", 0)] if fail_once else []) + [
        ("first", 0), ("second", 0), ("first", 1), ("second", 1),
    ]
    assert ("memset", 0x800030e2, 0, 1) in r.trace
    assert r.trace[-1] == ("__PADDisableRecalibration", 0)
    return r.trace


def trig_dispatch(r, case):
    name, quadrant = case

    def reduce_angle():
        r.tracecall("reduce", r.fr(1))
        r.wf(r.rr(3), 0.125, -0.0001)
        return quadrant

    def kernel(kind):
        args = () if kind == "cos" else (r.rr(3),)
        r.tracecall(kind, r.fr(1), r.fr(2), *args)
        r.fw(1, {"sin": 0.25, "cos": 0.75, "tan": 0.5}[kind])

    r.at("__ieee754_rem_pio2f", reduce_angle)
    for kind in ("sin", "cos", "tan"):
        r.at("__kernel_" + kind + "f", lambda kind=kind: kernel(kind))
    r.fw(1, 0.25 if quadrant is None else 3.0)
    r.call(name + "f")
    if quadrant is None:
        flag = {"sin": (0,), "cos": (), "tan": (1,)}[name]
        assert r.trace == [(name, 0.25, 0.0, *flag)]
    else:
        assert r.trace[0] == ("reduce", 3.0)
        if name == "tan":
            assert r.trace[1][0] == "tan"
            assert r.trace[1][-1] == (0xffffffff if quadrant & 1 else 1)
        else:
            values = {"cos": [0.75, -0.25, -0.75, 0.25], "sin": [0.25, 0.75, -0.25, -0.75]}
            assert r.fr(1) == values[name][quadrant & 3]
            if r.trace[1][0] == "sin":
                assert r.trace[1][-1] == 1
    return r.trace, r.fr(1)


def allocation(r, name):
    def panic():
        r.tracecall("panic", r.rr(3), r.rr(4), r.text(r.rr(5)), r.rr(6))
    r.at("OSPanic", panic)
    r.call(name, BUF)
    assert len(r.trace) == 1 and r.trace[0][:3] == ("panic", 0, 0)
    assert "'" + name + "'" in r.trace[0][3]
    assert r.trace[0][4] == 0x10001000 - 4
    return r.trace


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class FrontlineLibrary(unittest.TestCase):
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
                runs = [Run(), Run(unit)]
                for r in runs:
                    r.rw(13, 0x80459220)
                    r.rw(2, 0x80469220)
                    r.u.mem_map(0x81000000, 0x800000)
                    r.u.mem_map(0xcc000000, 0x10000)
                self.assertEqual(fn(runs[0], case), fn(runs[1], case))

    def test_font_sheet(self):
        self.paired(EXACT / "OSFont", font, [0, 2])

    def test_light_falloff(self):
        self.paired(EXACT / "GXLightSetup", light, range(7))

    def test_memory_protection(self):
        self.paired(EXACT / "OSMemoryProtection", protect, [
            (0x1800000, 0x1800000), (0x1800000, 0x3000000),
            (0x3000000, 0x3000000), (0x4000000, 0x4000000),
        ])

    def test_reboot(self):
        self.paired(EXACT / "OSReboot", reboot, [
            (0, 0, False), (1, 0, False), (1, 1, False), (1, 0, True),
        ])

    def test_shutdown(self):
        self.paired(EXACT / "OSResetSystem", shutdown, [False, True])

    def test_trigonometric_dispatch(self):
        for name in ("sin", "cos", "tan"):
            cases = [(name, q) for q in (None, -2, -1, 0, 1, 2, 3)]
            self.paired(ppc.BASE / ("compare_newlib_sf_" + name), trig_dispatch, cases)

    def test_allocation_diagnostics(self):
        self.paired(ppc.BASE / "compare_sn_malloc", allocation, ["malloc", "free"])
