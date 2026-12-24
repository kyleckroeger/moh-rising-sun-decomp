"""GR8E69 VM and SN DVD exception paths on isolated PowerPC fixtures.

Use synthetic machine registers and context buffers. The tests trace cache
operations and virtual/physical handoffs, without paging or device I/O.
"""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

BUILD = Path(__file__).resolve().parents[1] / "build"
UNITS = BUILD / "reconstruction/units"
CONTEXT = 0x10040000
VECTORS = {"DSI": 0x80000300, "ISI": 0x80000400}
DSISR, DAR, SDR1, SRR0, SRR1, DABR = 18, 19, 25, 26, 27, 1013


def address(name):
    return ppc.symbols[name]["address"]


class Machine(Run):
    def __init__(self, sources):
        super().__init__()
        self.u.mem_map(0, 0x1000)
        self.wr(0xc0, CONTEXT)
        self.wr(0xd4, CONTEXT)
        self.rw(13, address("_SDA_BASE_"))
        self.msr = 0x8030
        self.spr = {i: 0x10000 + i for i in range(913, 920)}
        self.segment = 0x1234
        for directory in sources:
            image = ppc.Elf32((directory / "compiled.elf").read_bytes())
            for sec in image.sections:
                if sec["flags"] & 2 and sec["size"]:
                    assert sec["name"] == ".text"
                    self.u.mem_write(sec["address"], image.contents(sec))
            for sym in image.symbols():
                if sym["type"] == 2:
                    assert sym["address"] == address(sym["name"])
                    self.entries[sym["name"]] = sym
        self.at("DCFlushRangeNoSync",
                lambda: self.tracecall("flush", self.rr(3), self.rr(4), self.rd(self.rr(3))))

    def hook(self, u, pc, size, data):
        if pc in self.hooks:
            return super().hook(u, pc, size, data)
        w = self.rd(pc)
        op = w & 0xfc0007ff
        reg = (w >> 21) & 31
        a, b = (w >> 16) & 31, (w >> 11) & 31
        spr = a + 32 * b
        following = pc + 4
        if w == 0x7c00046c:
            self.tracecall("tlbsync")
        elif op == 0x7c000264:
            self.tracecall("tlbie", self.rr(b))
        elif w in (0x7c0004ac, 0x4c00012c):
            self.tracecall("sync" if w == 0x7c0004ac else "isync")
        elif op == 0x7c0007ac:
            self.tracecall("icbi", (self.rr(a) if a else 0) + self.rr(b))
        elif op == 0x7c0000a6:
            self.rw(reg, self.msr)
        elif op == 0x7c0004a6 and a == 7:
            self.rw(reg, self.segment)
        elif op == 0x7c0001a4 and a == 7:
            self.segment = self.rr(reg)
        elif op == 0x7c0002a6 and spr not in (1, 8, 9):
            self.rw(reg, self.spr[spr])
        elif op == 0x7c0003a6 and spr not in (1, 8, 9):
            self.spr[spr] = self.rr(reg)
            if spr in (SDR1, DABR):
                self.tracecall("spr", spr, self.spr[spr])
        elif w == 0x4c000064:
            self.msr = self.spr[SRR1]
            following = self.spr[SRR0]
            self.tracecall("rfi", following, self.msr)
            # The untranslated entry aliases the cached copy in our fixture.
            if not self.msr & 0x20:
                following |= 0x80000000
        else:
            return super().hook(u, pc, size, data)
        u.reg_write(ppc.R.UC_PPC_REG_PC, following)

    def execute_to(self, start, end):
        self.u.emu_start(start, end, count=500)
        assert self.u.reg_read(ppc.R.UC_PPC_REG_PC) == end

    def install(self):
        for vector in VECTORS.values():
            self.wr(vector, 0x38e70001)  # addi r7,r7,1 as a visible displaced instruction
        self.call("__VMBASESetupExceptionHandlers")


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class VMHardware(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, *units):
        paths = [UNITS / unit for unit in units]
        if not all((path / "compiled.elf").is_file() for path in paths):
            self.skipTest("Build the VM and DVD fragments first")
        for sources in ([], paths):
            with self.subTest(native=bool(sources)):
                yield Machine(sources)

    def test_interior_labels_preserve_original_offsets_and_binding(self):
        labels = {"VMSetSDR1": ["__VMBASESetupVMRegisters_SetSDR1",
                                "__VMBASESetupVMRegisters_End"],
                  "sndvd_exception": ["NotDvdDsi"]}
        for fault in VECTORS:
            labels["VM" + fault + "Vector"] = [
                "__VMBASE" + fault + "ExceptionHandler_" + suffix
                for suffix in ("SetOriginalInstruction", "SetBranchBack")
            ]
        for unit, names in labels.items():
            path = UNITS / unit / "compiled.elf"
            if not path.is_file():
                self.skipTest("Build the exception units first")
            image = ppc.Elf32(path.read_bytes())
            for name in names:
                sym, = [s for s in image.symbols() if s["name"] == name]
                self.assertEqual(image.sections[sym["section"]]["name"], ".text")
                for field in ("address", "type", "size", "binding"):
                    self.assertEqual(sym[field], ppc.symbols[name][field], (unit, name, field))

    def test_tlb_indices_and_walk(self):
        for r in self.runs("VMInvalidateTLB", "VMClearTLB"):
            for page in (0, 0x7e003def, 0x7fffffff, 0xffffffff):
                r.trace.clear()
                r.call("__VMBASEClearPageFromTLB", page)
                self.assertEqual(r.trace, [("tlbsync",), ("tlbie", page & 0x3f000)])
            r.trace.clear()
            r.call("__VMBASEInvalidateEntireTLB")
            self.assertEqual(r.trace, [("tlbsync",)] + [("tlbie", n << 12) for n in range(64)])

    def test_page_table_switch_and_conditional_restore(self):
        start = address("__VMBASESetupVMRegisters_SetSDR1")
        end = address("__VMBASESetupVMRegisters_End")
        for r in self.runs("VMSetupRegisters", "VMRestoreRegisters", "VMSetSDR1"):
            original = 0x00341234
            r.spr[SDR1] = original
            r.wr(address("g_vmBasePageTable"), 0x81120000)
            r.call("__VMBASESetupVMRegisters")
            self.assertEqual((r.segment, r.spr[SDR1]), (0, 0x1121234))
            self.assertEqual(r.rd(address("g_originalSR7")), 0x1234)
            self.assertEqual(r.rd(address("g_originalSDR1")), original)
            for enabled in (0, 2, 1):
                r.trace.clear()
                r.wr(address("g_baseInitialized"), enabled)
                r.call("__VMBASERestoreVMRegisters")
                if enabled == 1:
                    self.assertEqual((r.segment, r.spr[SDR1]), (0x1234, original))
                    self.assertEqual(r.trace, [("rfi", start & 0x7fffffff, 0x8000),
                                               ("sync",), ("spr", SDR1, original),
                                               ("sync",), ("rfi", end, 0x8030)])
                else:
                    self.assertEqual((r.segment, r.spr[SDR1], r.trace), (0, 0x1121234, []))

    def test_vector_replacement_and_restoration(self):
        for r in self.runs("VMSetupVectors", "VMRestoreVectors", "VMDSIVector", "VMISIVector"):
            r.install()
            install, restore = [], []
            # Distinct saved instructions catch swapping the two slots.
            displaced = {"DSI": 0x38e70001, "ISI": 0x38e70002}

            def store(trace, dest, value):
                trace.extend([("flush", dest, 4, value), ("sync",), ("isync",), ("icbi", dest)])

            for fault, vector in VECTORS.items():
                handler = "__VMBASE" + fault + "ExceptionHandler"
                saved = address(handler + "_SetOriginalInstruction")
                back = address(handler + "_SetBranchBack")
                store(install, vector, 0x48000000 | (address(handler) - vector))
                store(install, saved, 0x38e70001)
                store(install, back, 0x48000000 | ((vector + 4 - back) & 0x3ffffff))
                r.wr(saved, displaced[fault])
                store(restore, vector, displaced[fault])
            self.assertEqual(r.trace, install)
            for flag in (0, 2, 1):
                r.trace.clear()
                r.wr(address("g_baseInitialized"), flag)
                r.call("__VMBASERestoreExceptionHandlers")
                self.assertEqual(r.trace, restore if flag == 1 else [])
            for fault, vector in VECTORS.items():
                self.assertEqual(r.rd(vector), displaced[fault])

    def test_fault_filter_and_context_save(self):
        for fault, vector in VECTORS.items():
            address_reg, status_reg = (DAR, DSISR) if fault == "DSI" else (SRR0, SRR1)
            dest = address("__VMBASE" + fault + "ServiceException")
            for r in self.runs("VMSetupVectors", "VM" + fault + "Vector", "VM" + fault + "Prep"):
                r.install()
                for page, missing in ((0x7dffffff, True), (0x7e000000, False),
                                      (0x7e000000, True), (0x7fffffff, True), (0x80000000, True)):
                    service = missing and 0x7e000000 <= page < 0x80000000
                    r.trace.clear()
                    r.msr = 0x8000
                    r.spr.update({SRR0: 0x80012340, SRR1: 0x8030})
                    r.spr[address_reg] = page
                    r.spr[status_reg] = 0x04000000 | (int(missing) << 30)
                    saved = (r.spr[SRR0], r.spr[SRR1])
                    gpr = [0xa0000000 + i for i in range(32)]
                    for i, value in enumerate(gpr):
                        r.rw(i, value)
                    r.u.reg_write(ppc.R.UC_PPC_REG_CR, 0xabcd1234)
                    r.u.reg_write(ppc.R.UC_PPC_REG_LR, 0x80012300)
                    r.u.reg_write(ppc.R.UC_PPC_REG_CTR, 0x6a52)
                    r.u.mem_write(CONTEXT, bytes(460))
                    r.wr(CONTEXT + 416, 0x00010001)
                    r.execute_to(vector, dest if service else vector + 4)
                    if service:
                        self.assertEqual(r.rr(3), CONTEXT)
                        if fault == "DSI":
                            self.assertEqual(r.rr(4), page)
                        self.assertEqual([r.rd(CONTEXT + 4 * i) for i in range(32)], gpr)
                        self.assertEqual(r.rd(CONTEXT + 128), 0xabcd1234)
                        self.assertEqual(r.rd(CONTEXT + 132), 0x80012300)
                        self.assertEqual(r.rd(CONTEXT + 136), 0x6a52)
                        self.assertEqual((r.rd(CONTEXT + 408), r.rd(CONTEXT + 412)), saved)
                        self.assertEqual(r.rd(CONTEXT + 416), 0x00010003)
                        for i in range(1, 8):
                            self.assertEqual(r.rd(CONTEXT + 420 + i * 4), r.spr[912 + i])
                        prep = address("__VMBASE" + fault + "ServiceExceptionPrep")
                        self.assertEqual(r.trace, [("rfi", prep, 0x8030)])
                    else:
                        gpr[7] += 1  # The displaced word ran exactly once.
                        self.assertEqual([r.rr(i) for i in range(32)], gpr)
                        self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_CR), 0xabcd1234)
                        self.assertEqual(r.rd(CONTEXT + 416), 0x00010001)
                        self.assertEqual(r.trace, [])

    def test_dvd_write_breakpoint(self):
        for r in self.runs("sndvd_breakpoint"):
            r.call("EnaDvdBP")
            self.assertEqual(r.spr[DABR], 0xcc00601e)
            r.call("DisDvdBP")
            self.assertEqual(r.spr[DABR], 0)
            self.assertEqual(r.trace, [("spr", DABR, 0xcc00601e), ("isync",),
                                       ("spr", DABR, 0), ("isync",)])

    def test_dvd_exception_dispatch_and_debugger_fallback(self):
        for r in self.runs("sndvd_exception"):
            for watchpoint in (True, False):
                status = 0x40000000 | (int(watchpoint) << 22)
                r.spr[DSISR], r.spr[DAR] = status, 0xcc00601c
                gpr = [0x4000 + i for i in range(32)]
                for i, value in enumerate(gpr):
                    r.rw(i, value)
                r.rw(3, 2)
                r.rw(4, CONTEXT)
                r.wr(CONTEXT + 12, *gpr[3:6])
                r.wr(CONTEXT + 128, 0x11111234, 0x80023400, 13, 0)
                r.wr(CONTEXT + 408, 0x80100000, 0x8030)
                dest = "DSIHandler" if watchpoint else "DSIentry"
                r.execute_to(address("DSIExcHandler"), address(dest))
                if watchpoint:
                    self.assertEqual([r.rr(i) for i in range(3, 7)],
                                     [2, CONTEXT, status, 0xcc00601c])
                    self.assertEqual([r.rd(CONTEXT + 4 * i) for i in range(32)], gpr)
                    for i in range(1, 8):
                        self.assertEqual(r.rd(CONTEXT + 420 + 4 * i), r.spr[912 + i])
                else:
                    self.assertEqual([r.rr(i) for i in range(32)], gpr)
                    self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_LR), 0x80023400)
                    self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_CTR), 13)
                    self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_CR), 0x11111234)
                    self.assertEqual((r.spr[SRR0], r.spr[SRR1]), (0x80100000, 0x8030))
