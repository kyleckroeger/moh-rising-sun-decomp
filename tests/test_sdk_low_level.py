"""Focused GR8E69 SDK and SN library tests with synthetic hardware state."""

import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run
from test_dolphin_frames import addr, UNITS

BUFFER = 0x10080000
CONTEXT = 0x10090000
DI = 0xCC006000


class HardwareRun(Run):
    def hook(self, u, pc, size, data):
        word = self.rd(pc)
        # Model a debugger resuming the unknown-command path. The comparison
        # can place the breakpoint at a different offset within DSIHandler.
        if 0x801B0A48 <= pc < 0x801B0CBC and word == 1:
            self.tracecall("breakpoint", word)
            u.reg_write(ppc.R.UC_PPC_REG_PC, pc + 4)
            return
        # GQR0 pair stores in PSMTXTrans and PSMTXScale only use the
        # replicated +0.0 constant. Verify that operand before modeling it.
        if word & 0xFC00F000 == 0xF0000000:
            assert self.fr((word >> 21) & 31) == 0.0
            base = self.rr((word >> 16) & 31)
            u.mem_write(base + (word & 0xFFF), bytes(8))
            u.reg_write(ppc.R.UC_PPC_REG_PC, pc + 4)
            return
        # The reset routine writes eight Gekko quantization registers.
        if word & 0xFC0007FF == 0x7C0003A6:
            spr = ((word >> 16) & 31) | ((word >> 6) & 0x3E0)
            if not 912 <= spr <= 919:
                return super().hook(u, pc, size, data)
            self.tracecall("gqr", spr - 912, self.rr((word >> 21) & 31))
            u.reg_write(ppc.R.UC_PPC_REG_PC, pc + 4)
            return
        super().hook(u, pc, size, data)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class SDKLowLevel(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        folder = ROOT / "build/comparisons" if unit.startswith("compare_") else UNITS
        if not (folder / unit / "compiled.elf").is_file():
            self.skipTest(f"Build {unit} first")
        for image in (None, folder / unit):
            with self.subTest(unit=unit, native=image is not None):
                r = HardwareRun(image)
                r.rw(13, addr("_SDA_BASE_"))
                yield r

    def test_paired_matrices(self):
        for r in self.runs("PSMtx"):
            for x, y, z in ((1.25, -2.5, 4.0), (0.0, 1.0, -8.0)):
                cases = (("PSMTXTrans", (1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, z)),
                         ("PSMTXScale", (x, 0, 0, 0, 0, y, 0, 0, 0, 0, z, 0)))
                for name, values in cases:
                    r.u.mem_write(BUFFER - 4, b"\xa5" * 56)
                    for i, value in enumerate((x, y, z), 1):
                        r.fw(i, value)
                    r.call(name, BUFFER)
                    self.assertEqual(r.u.mem_read(BUFFER - 4, 56),
                                     b"\xa5" * 4 + struct.pack(">12f", *values) + b"\xa5" * 4)

    def test_quantization_reset_order(self):
        for r in self.runs("OSPSInit"):
            r.at("PPCMfhid2", lambda: 0x04561234)
            r.at("PPCMthid2", lambda: r.tracecall("hid2", r.rr(3)))
            r.at("ICFlashInvalidate", lambda: r.tracecall("icache"))
            r.call("__OSPSInit")
            self.assertEqual(r.trace, [("hid2", 0xA4561234), ("icache",)] +
                             [("gqr", i, 0) for i in range(8)])

    def test_fp_control_round_trip(self):
        for r in self.runs("PPCFpscr"):
            r.fw(31, -3.125)
            for mode in (0, 1, 2, 3, 0):
                r.call("PPCMtfpscr", mode)
                self.assertEqual(r.call("PPCMffpscr") & 3, mode)
                self.assertEqual(r.fr(31), -3.125)

    def test_dvd_register_dispatch(self):
        for r in self.runs("compare_sndvd_dispatch"):
            r.u.mem_map(DI, 0x1000)
            r.at("ForceDvdTcIrq", lambda: r.tracecall("complete", r.rr(3)))
            r.at("ForceDvdDeIrq", lambda: r.tracecall("error"))
            r.at("DisDvdBP", lambda: r.tracecall("disable"))
            r.at("EnaDvdBP", lambda: r.tracecall("enable"))
            r.at("OSReport", lambda: r.tracecall("report", r.text(r.rr(3)), r.rr(4)))
            r.at("OSLoadContext", lambda: r.tracecall("resume", r.rr(3)))
            r.at("PCreadAsyncInit", lambda: r.tracecall("read", *(r.rr(i) for i in range(3, 9))) or result)
            scratch = addr("g_aBuffer")
            r.wr(addr("g_hDVD"), 9)
            r.wr(addr("g_nBaseOffset"), 128)
            code = BUFFER + 0x100
            r.wr(CONTEXT + 4 * 8, BUFFER + 4)
            r.wr(CONTEXT + 4 * 9, 0x12345678)
            r.wr(code, 0x90000000 | (9 << 21) | (8 << 16) | 0xFFFC)

            def dispatch(command, length=32, offset=4, audio=0, error=0, address=DI + 28):
                r.wr(CONTEXT + 408, code)
                r.wr(BUFFER, 0)
                r.wr(addr("g_nDvdAudioCfg"), audio)
                r.wr(addr("g_nDvdError"), error)
                r.wr(DI, 0, 0, command << 16, offset, 0, BUFFER, length, 0, 0, 0)
                r.trace.clear()
                r.call("DSIHandler", 2, CONTEXT, 0, address)
                self.assertEqual(r.trace.pop(), ("resume", CONTEXT))
                self.assertEqual(r.rd(CONTEXT + 408), code + 4)
                return r.trace

            result = 0
            self.assertEqual(dispatch(0x1200), [("complete", BUFFER)])
            self.assertEqual(dispatch(0xA800, length=0), [("complete", scratch)])
            read = ("read", 9, BUFFER, 32, addr("DvdCallback"), 144, 1)
            self.assertEqual(dispatch(0xA800), [read])
            self.assertEqual(r.rd(addr("g_nDvdReadLength")), 32)
            result = -1
            self.assertEqual(dispatch(0xA800), [read, ("error",)])
            self.assertEqual(r.rd(addr("g_nDvdError")), 0x31100)
            self.assertEqual(dispatch(0xA800, offset=0x16000000), [("error",)])
            self.assertEqual(r.rd(addr("g_nDvdError")), 0x52100)
            self.assertEqual(dispatch(0xE000, error=0x22112233), [("complete", scratch)])
            self.assertEqual((r.rd(DI + 32), r.rd(addr("g_nDvdError"))), (0x22112233, 0x22000000))
            self.assertEqual(dispatch(0xDEAD, error=0x1234), [
                ("report", "Unknown DVD cmd (%08X)\n", 0xDEAD0000),
                ("breakpoint", 1), ("error",),
            ])
            self.assertEqual(r.rd(addr("g_nDvdError")), 0x52000)
            for command in (0xAB00, 0xE100, 0xE200, 0xE300, 0xE401):
                self.assertEqual(dispatch(command), [("complete", scratch)])
            for command in (0xE100, 0xE200, 0xE401):
                self.assertEqual(dispatch(command, audio=1), [("disable",), ("enable",)])
                self.assertEqual(r.rd(BUFFER), 0x12345678)
            self.assertEqual(dispatch(0x1200, address=DI + 12), [("disable",), ("enable",)])
            self.assertEqual(r.rd(BUFFER), 0x12345678)
