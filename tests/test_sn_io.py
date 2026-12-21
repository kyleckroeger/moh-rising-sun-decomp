"""Isolated SN library tests with synthetic transfer state and stubbed hardware."""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
BUFFER = 0x10020000


def addr(symbol):
    return ppc.symbols[symbol]["address"]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class SNTransfers(unittest.TestCase):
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
            self.skipTest("Build the SN transfer units first")
        for variant in (None, native):
            with self.subTest(unit=unit, native=variant is not None):
                yield Run(variant)

    def test_write_dispatch(self):
        for r in self.runs("sn_write"):
            r.at("PCwrite", lambda: r.tracecall("pc", r.rr(3), r.rr(4), r.rr(5)) or 23)
            r.at("__sn_serialp", lambda: r.tracecall("serial", r.rr(3), r.rr(4)) or 19)
            for fd in (0, 1, 2, 3, -1):
                r.trace.clear()
                result = r.call("_write", fd, BUFFER, 31)
                if fd == 0:
                    self.assertEqual((result, r.trace), (0xffffffff, []))
                elif fd in (1, 2):
                    self.assertEqual((result, r.trace), (19, [("serial", BUFFER, 31)]))
                else:
                    self.assertEqual((result, r.trace), (23, [("pc", fd & 0xffffffff, BUFFER, 31)]))

    def test_uart_only_initializes_once(self):
        for r in self.runs("sn_serial"):
            r.at("InitializeUART", lambda: r.tracecall("init", r.rr(3)) or -1)
            r.at("WriteUARTN", lambda: r.tracecall("send", r.rr(3), r.rr(4)) or -1)
            for size in (5, 13):
                self.assertEqual(r.call("__sn_serialp", BUFFER, size), size)
            self.assertEqual(r.trace, [("init", 0), ("send", BUFFER, 5), ("send", BUFFER, 13)])

    def test_descriptor_wrappers(self):
        for r in self.runs("sn_descriptors"):
            for name, target, args in [
                ("close", "PCclose", (4,)),
                ("lseek", "PClseek", (4, 12, 2)),
                ("read", "PCread", (4, BUFFER, 11)),
                ("write", "_write", (4, BUFFER, 12)),
            ]:
                r.trace.clear()
                r.at(target, lambda: r.tracecall(target, *(r.rr(3 + j) for j in range(len(args)))) or 17)
                self.assertEqual(r.call(name, *args), 17)
                self.assertEqual(r.trace, [(target, *args)])
            r.wr(BUFFER, 123, 456, 789)
            self.assertEqual(r.call("fstat", 1, BUFFER), 0)
            self.assertEqual([r.rd(BUFFER + i) for i in (0, 4, 8)], [123, 0x2000, 789])
        for r in self.runs("FSasync_init"):
            self.assertEqual(r.call("PCwriteAsyncInit"), 0xffffffff)

    def test_library_callbacks(self):
        for r in self.runs("newlib_cleanup_r"):
            r.at("_fwalk", lambda: r.tracecall("walk", r.rr(3), r.rr(4)))
            r.call("_cleanup_r", BUFFER)
            self.assertEqual(r.trace, [("walk", BUFFER, addr("fflush"))])
        for r in self.runs("libgcc_pure"):
            r.at("__terminate", lambda: r.tracecall("terminate"))
            r.call("__pure_virtual")
            self.assertEqual(r.trace, [("terminate",)])
        for r in self.runs("libgcc_eh"):
            self.assertEqual(r.rd(addr("__terminate_func")), addr("__default_terminate"))
            r.wr(addr("__terminate_func"), 0x80001800)
            r.hooks[0x80001800] = lambda: r.tracecall("handler")
            r.call("__terminate")
            self.assertEqual(r.trace, [("handler",)])

    def test_read_alignment_and_counts(self):
        for r in self.runs("FSasync"):
            headers = []
            r.at("DoFSReadHeader", lambda: headers.append(tuple(r.rr(i) for i in range(3, 7))))
            self.assertEqual(r.call("PCreadAsyncInit", 2, BUFFER + 1, 64, 0, 32, 1), 0xFFFFFFFF)
            self.assertEqual(r.call("PCreadAsyncInit", 2, BUFFER, 65, 0, 32, 1), 0xFFFFFFFF)
            self.assertEqual(headers, [])
            self.assertEqual(r.call("PCreadAsyncInit", 2, BUFFER, 131104, 0, 32, 1), 0)
            self.assertEqual(headers, [(2, BUFFER, 131104, 32)])
            self.assertEqual(r.rd(addr("g_nRWasyncPhase")), 1)
            for blocks, tail, remaining in ((127, 0, 1056), (1, 32, 0)):
                r.call("InitReadCounts")
                self.assertEqual(r.rd(addr("g_nBlockCnt")), blocks)
                self.assertEqual(r.rd(addr("g_nRemainderCnt")), tail)
                self.assertEqual(r.rd(addr("g_nTotalBytesRemaining")), remaining)
                self.assertEqual(r.rd(addr("g_nRWasyncPhase")), 2)

    def test_dvd_completion(self):
        for r in self.runs("sndvd_io"):
            calls = []
            r.at("ForceDvdTcIrq", lambda: calls.append("complete"))
            r.at("ForceDvdDeIrq", lambda: calls.append("error"))
            r.wr(addr("g_nDvdReadLength"), 64)
            r.wr(addr("g_nDvdCurrOffset"), 128)
            r.call("DvdCallback", 33)
            self.assertEqual(r.rd(addr("g_nDvdCurrOffset")), 192)
            self.assertEqual(r.rd(addr("g_nDvdError")), 0)
            r.call("DvdCallback", 32)
            self.assertEqual(r.rd(addr("g_nDvdCurrOffset")), 0xFFFFFFFF)
            self.assertEqual(r.rd(addr("g_nDvdError")), 0x31100)
            self.assertEqual(calls, ["complete", "error"])
            self.assertEqual(r.call("CheckSeekOffset", 0x5705FFFF), 0)
            self.assertEqual(r.call("CheckSeekOffset", 0x57060000), 0x52100)

    def test_status_flags(self):
        for r in self.runs("sndvd_control"):
            r.at("DisDvdBP", lambda: None)
            r.at("EnaDvdBP", lambda: None)
            r.wr(addr("g_hDVD"), 0)
            self.assertEqual(r.call("SNDVDEmuControl", 3), 0)
            r.call("SNDVDEmuInit", -32768)
            self.assertEqual(r.call("SNDVDEmuControl", 1), 1)
            self.assertEqual(r.call("SNDVDEmuControl", 3), 0x80000101)
            self.assertEqual(r.call("SNDVDEmuControl", 0), 0x100)
            self.assertEqual(r.call("SNDVDEmuControl", 2), 0x80000000)
