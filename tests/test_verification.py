"""Mutation checks against the local target: damaged images must not pass."""
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from audit import load_target
from formats import Elf32, dol_sections, verify_load_image


class TargetVerification(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        original = ROOT / "orig/GR8E69/MOH3RDVD.ELF"
        reference = ROOT / "build/baseline/reference.dol"
        if not original.exists() or not reference.exists():
            raise unittest.SkipTest("Import the game and run baseline.py first")
        _, cls.elf = load_target()
        cls.reference = reference.read_bytes()

    def test_verified_load_image(self):
        verify_load_image(self.elf, self.reference)

    def test_symbols_are_never_stale(self):
        """The reader keeps the table it has read, but no caller and no changed file may see an old record."""
        table = next(s for s in self.elf.sections if s["type"] == 2)
        first = list(self.elf.symbols())
        self.assertEqual(first, list(self.elf.read_symbols()))
        first[1]["address"] += 4
        self.assertNotEqual(first[1], list(self.elf.symbols())[1])
        for data in (bytearray(self.elf.data), self.elf.data):
            elf = Elf32(data)
            before = list(elf.symbols())
            changed = bytearray(data)
            struct.pack_into(">I", changed, table["offset"] + 16 + 4, before[1]["address"] + 4)
            if type(data) is bytearray:
                data[:] = changed
            else:
                elf.data = bytes(changed)
            self.assertEqual(before[1]["address"] + 4, list(elf.symbols())[1]["address"])
            before = len(before)
            next(s for s in elf.sections if s["type"] == 2)["size"] -= 16
            self.assertEqual(before - 1, len(list(elf.symbols())))

    def test_changed_instruction_fails(self):
        damaged = bytearray(self.reference)
        text = next(s for s in self.elf.sections if s["name"] == ".text")
        start, offset, _ = next(s for s in dol_sections(damaged) if s[0] == text["address"])
        damaged[offset + text["size"] - 1] ^= 1
        with self.assertRaisesRegex(ValueError, "Loaded bytes changed"):
            verify_load_image(self.elf, damaged)

    def test_changed_entry_point_fails(self):
        damaged = bytearray(self.reference)
        struct.pack_into(">I", damaged, 0xE0, self.elf.entry + 4)
        with self.assertRaisesRegex(ValueError, "Entry point changed"):
            verify_load_image(self.elf, damaged)

    def test_lost_empty_bss_endpoint_fails(self):
        damaged = bytearray(self.reference)
        start = struct.unpack_from(">I", damaged, 0xD8)[0]
        struct.pack_into(">I", damaged, 0xDC, 0x8045279C - start)
        with self.assertRaisesRegex(ValueError, "BSS range lost"):
            verify_load_image(self.elf, damaged)

    def test_truncated_dol_fails(self):
        with self.assertRaises(ValueError):
            verify_load_image(self.elf, self.reference[:-32])

    def test_truncated_elf_fails(self):
        with self.assertRaises(ValueError):
            Elf32(self.elf.data[:-1])

    def test_wrong_architecture_fails(self):
        damaged = bytearray(self.elf.data)
        struct.pack_into(">H", damaged, 18, 8)
        with self.assertRaisesRegex(ValueError, "PowerPC"):
            Elf32(damaged)


if __name__ == "__main__":
    unittest.main()
