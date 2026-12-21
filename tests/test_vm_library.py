"""Isolated PowerPC tests for GR8E69 VM source, using synthetic page tables."""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
TABLE = 0x10020000
REVERSE = 0x10030000
LOCKS = 0x10040000
PAGE = 0x1000


def addr(name):
    return ppc.symbols[name]["address"]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class VirtualMemory(unittest.TestCase):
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
            self.skipTest("Build the VM units first")
        for variant in (None, native):
            with self.subTest(unit=unit, native=variant is not None):
                r = Run(variant)
                r.rw(13, addr("_SDA_BASE_"))
                yield r

    def test_mapping_tables_take_distinct_arena_ranges(self):
        for r in self.runs("VMReverseLUT"):
            low = [TABLE]
            r.at("OSGetArenaLo", lambda: low[-1])
            r.at("OSSetArenaLo", lambda: low.append(r.rr(3)))
            r.u.mem_write(TABLE - 4, b"\xA5" * (0xC000 + 8))
            r.call("__VMAllocVirtualToARAMLUT")
            self.assertEqual(r.rd(addr("g_baseVMtoARAM")), TABLE)
            self.assertEqual(low[-1], TABLE + 0x8000)
            self.assertEqual(bytes(r.u.mem_read(TABLE, 0x8000)), bytes(0x8000))
            self.assertEqual(r.rd(TABLE + 0x8000), 0xA5A5A5A5)
            r.call("__VMAllocARAMToVirtualLUT")
            self.assertEqual(r.rd(addr("g_baseARAMtoVM")), TABLE + 0x8000)
            self.assertEqual(low, [TABLE, TABLE + 0x8000, TABLE + 0xC000])
            self.assertEqual(bytes(r.u.mem_read(TABLE + 0x8000, 0x4000)), bytes(0x4000))
            self.assertEqual(r.rd(TABLE - 4), 0xA5A5A5A5)
            self.assertEqual(r.rd(TABLE + 0xC000), 0xA5A5A5A5)

    def test_mapping_wrap_dirty_and_capacity(self):
        for r in self.runs("VMMapping"):
            r.wr(addr("g_baseARAMtoVM"), REVERSE)
            r.wr(addr("g_baseVMtoARAM"), TABLE)
            r.at("VMGetARAMBase", lambda: 4 * PAGE)
            r.at("VMGetARAMSize", lambda: 3 * PAGE)
            base = 0x7E000000
            self.assertEqual(r.call("VMAlloc", base, 3 * PAGE), 1)
            for index, slot in enumerate((5, 6, 4)):
                page = base + index * PAGE
                self.assertEqual(r.rd(REVERSE + slot * 4), page)
                self.assertEqual(r.call("__VMTranslateVMPageToARAMPage", page), slot * PAGE)
                self.assertEqual(r.call("__VMIsARAMPageDirty", page), 0)
                r.call("__VMSetARAMPageAsDirty", page)
                self.assertEqual(r.call("__VMIsARAMPageDirty", page), 1)
                self.assertEqual(r.call("__VMTranslateVMPageToARAMPage", page), slot * PAGE)
            self.assertEqual(r.call("VMAlloc", base + 3 * PAGE, PAGE), 0)
            self.assertEqual(r.call("__VMDoesMappingExist", base + 3 * PAGE), 0)
            self.assertEqual(r.rd(addr("g_totalAllocatedVM")), 3 * PAGE)

    def test_group_and_slot_round_trip(self):
        for r in self.runs("VMTables"):
            r.wr(addr("g_vmBasePageTable"), TABLE)
            r.wr(addr("g_vmBaseLockedPageTable"), LOCKS)
            for group in (0, 1, 511, 1023):
                for slot in range(8):
                    page = 0x7E000000 + (slot * 1024 + group) * PAGE
                    entry = TABLE + 64 * group + 8 * slot
                    self.assertEqual(r.call("__VMBASEVirtualAddrToPageTableAddr", page + 71), entry)
                    self.assertEqual(r.call("__VMBASEPageTableAddrToVirtualAddr", entry), page)
            for locked in (1, 0):
                r.call("VMBASESetPageLocked", 4, locked)
                self.assertEqual(r.call("VMBASEIsPageLocked", 4), locked)
                self.assertEqual(r.call("VMBASEIsPageLocked", 3), 0)

    def test_replacement_skips_locks_and_wraps(self):
        for r in self.runs("VMPageReplacement"):
            r.at("__VMGetNumPagesInMRAM", lambda: 4)
            r.at("VMBASEIsPageLocked", lambda: int(r.rr(3) in (0, 2)))
            r.at("OSGetTick", lambda: 11)
            r.call("VMSetPageReplacementPolicy", 2)
            r.call("__VMSetNextPageToSwap", 0)
            r.call("__VMSetFreePagesExist", 1)
            self.assertEqual(r.call("__VMGetPageToReplace"), 1)
            self.assertEqual(r.rd(addr("g_vmFreePagesExist")), 1)
            self.assertEqual(r.call("__VMGetPageToReplace"), 3)
            self.assertEqual(r.rd(addr("g_vmFreePagesExist")), 0)
            self.assertEqual(r.rd(addr("g_vmNextPageToSwap")), 0)
            r.call("VMSetPageReplacementPolicy", 1)
            self.assertEqual(r.call("__VMGetPageToReplace"), 3)
