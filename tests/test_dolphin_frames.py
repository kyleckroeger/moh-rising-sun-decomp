"""Isolated SDK checks with synthetic AX, GX and processor state."""

import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
BUFFER = 0x10040000


def addr(name):
    return ppc.symbols[name]["address"]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class DolphinFrames(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        native = UNITS / unit
        if not (native / "compiled.elf").is_file():
            self.skipTest("Build the SDK units first")
        for variant in (None, native):
            with self.subTest(unit=unit, native=variant is not None):
                r = Run(variant)
                r.rw(13, addr("_SDA_BASE_"))
                yield r

    def test_frame_profile_alias_and_buffer_modes(self):
        for r in self.runs("AXOut"):
            task = ppc.symbols["__AXDSPTask"]
            frame = task["address"] + task["size"]
            self.assertEqual((frame, addr("__AXStudio")), (0x80426C90, frame + 48))
            for mode, current, active in ((0, 1, True), (1, 2, False), (1, 0, True)):
                r.trace.clear()
                r.wr(addr("__AXOutputBufferMode"), mode)
                r.wr(addr("__AXOutFrame"), current)
                r.u.mem_write(frame - 4, b"\xA5" * 64)
                r.u.mem_write(BUFFER, b"\xCD" * 60)
                ticks = [0x100000002 + i * 0x100000001 for i in range(6)]
                times = iter(ticks)
                busy = iter((1, 0, 1, 1, 0))

                def clock():
                    t = next(times)
                    r.rw(4, t)
                    r.tracecall("time", t)
                    return t >> 32

                def studio():
                    r.tracecall("studio")
                    r.wr(addr("__AXStudio"), 0x11223344, 0x55667788)

                r.at("OSGetTime", clock)
                r.at("__AXSyncPBs", lambda: r.tracecall("sync", r.rr(3)))
                r.at("__AXPrintStudio", studio)
                r.at("__AXGetCommandListAddress", lambda: 0x10006000)
                r.at("DSPSendMailToDSP", lambda: r.tracecall("mail", r.rr(3)))
                r.at("DSPCheckMailToDSP", lambda: next(busy))
                r.at("__AXServiceCallbackStack", lambda: r.tracecall("service"))
                r.at("__AXProcessAux", lambda: r.tracecall("aux"))
                callback = r.callback(0x10003000, lambda: r.tracecall("user"))
                r.wr(addr("__AXUserFrameCallback"), callback if active else 0)
                r.at("__AXNextFrame", lambda: r.tracecall("next", r.rr(3), r.rr(4)))
                r.at("AIInitDMA", lambda: r.tracecall("dma", r.rr(3), r.rr(4)))
                r.at("__AXGetNumVoices", lambda: 13)
                r.at("__AXGetCurrentProfile", lambda: BUFFER if active else 0)
                r.call("__AXOutNewFrame", 17)

                output = addr("__AXOutBuffer")
                index = (current + 1) % (3 if mode else 2)
                self.assertEqual(r.rd(addr("__AXOutFrame")), index)
                expected = [
                    ("time", ticks[0]), ("sync", 17), ("studio",),
                    ("mail", 0xBABE0180), ("mail", 0x10006000),
                    ("service",), ("time", ticks[1]), ("aux",),
                    ("time", ticks[2]), ("time", ticks[3]),
                ]
                if active:
                    expected.append(("user",))
                expected.extend([("time", ticks[4]), ("next", addr("__AXOutSBuffer"), output + 640 * current)])
                if not mode:
                    expected.append(("dma", output + 640 * index, 640))
                expected.append(("time", ticks[5]))
                self.assertEqual(r.trace, expected)
                record = struct.pack(">6QII", *ticks, 13, 0x55667788)
                self.assertEqual(bytes(r.u.mem_read(frame, 56)), record)
                self.assertEqual(r.rd(frame - 4), 0xA5A5A5A5)
                self.assertEqual(r.rd(frame + 56), 0xA5A5A5A5)
                self.assertEqual(bytes(r.u.mem_read(BUFFER, 56)), record if active else b"\xCD" * 56)
                self.assertEqual(r.rd(BUFFER + 56), 0xCDCDCDCD)

    def test_viewport_fifo_order(self):
        from unicorn import UC_HOOK_MEM_WRITE

        for r in self.runs("GXViewport"):
            fifo = 0xCC008000
            r.u.mem_map(fifo, 0x1000)
            r.wr(addr("__GXData"), BUFFER)
            r.wf(BUFFER + 1268, 3.0, 5.0, 640.0, 480.0, 0.25, 0.75, 10.0, 128.0)
            writes = []

            def capture(uc, access, address, size, value, data):
                writes.append((size, value))

            r.u.hook_add(UC_HOOK_MEM_WRITE, capture, begin=fifo, end=fifo + 3)
            r.call("__GXSetViewport")
            self.assertEqual(writes[:2], [(1, 0x10), (4, 0x5101A)])
            expected = (320.0, -240.0, 64.0, 665.0, 587.0, 106.0)
            self.assertEqual(writes[2:], [(4, struct.unpack(">I", struct.pack(">f", v))[0]) for v in expected])

    def test_speculation_preserves_other_hid0_bits(self):
        for r in self.runs("PPCDisableSpeculation"):
            for original in (0, 0xABCD1234, 0xFFFFFFFF):
                r.at("PPCMfhid0", lambda: original)
                r.at("PPCMthid0", lambda: r.tracecall("write", r.rr(3)))
                r.call("PPCDisableSpeculation")
                self.assertEqual(r.trace.pop(), ("write", original | 0x200))
