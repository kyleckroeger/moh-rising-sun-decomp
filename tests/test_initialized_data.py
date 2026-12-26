"""Checks for standalone initializers, independent of executable code credit."""
import json
import math
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from audit import load_target
from formats import Elf32
from initialized_data import PRIVATE_PAYLOADS, check_receipts, data_counts, dependencies, inventory, verify
from project_build import write_context
from tool_runner import run

CONFIG = ROOT / "config/GR8E69"
BUILD = ROOT / "build/reconstruction"


def manifests():
    project = json.loads((CONFIG / "project.json").read_text())
    return [json.loads((CONFIG / name).read_text()) for name in project["units"]]


class DataInventory(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        (self.root / "src/data").mkdir(parents=True)
        self.source = self.root / "src/data/example.s"
        self.source.write_text(".long 0\n")
        self.config = self.root / "config/GR8E69/initialized_data.json"
        self.config.parent.mkdir(parents=True)
        self.row = [".data.example", ["0x802c1680", 4]]
        self.write(self.row)

    def write(self, *rows):
        self.config.write_text(json.dumps({"example": dict(rows)}))

    def test_inventory_rejects_code_bss_and_overlaps(self):
        for name, address in ((".text", "0x800356a0"), (".bss", "0x802edd00"), (".data", "0x800356a0")):
            self.write((name + ".example", [address, 4]))
            with self.assertRaises(ValueError):
                inventory(self.root, [])
        self.write(self.row, (".data.other", ["0x802c1682", 4]))
        with self.assertRaisesRegex(ValueError, "Overlapping"):
            inventory(self.root, [])
        self.write(self.row)
        owner = dict(name=".data", address="0x802c1680", size=4)
        with self.assertRaisesRegex(ValueError, "Overlapping"):
            inventory(self.root, [dict(sections=[owner])])

    def test_data_sources_are_self_contained(self):
        for directive in (".include", ".incbin"):
            self.source.write_text(directive + ' "other"\n')
            with self.assertRaisesRegex(ValueError, "self-contained"):
                inventory(self.root, [])

    def test_embedded_payloads_stay_out_of_both_source_inventories(self):
        self.assertEqual(sum(size for _, size in PRIVATE_PAYLOADS), 56400)
        for start, size in PRIVATE_PAYLOADS:
            with self.subTest(address=hex(start)):
                self.write((".data.test", [hex(start - 1), 2]))
                with self.assertRaisesRegex(ValueError, "private disc payload"):
                    inventory(self.root, [])
                self.write(self.row)
                owner = dict(name=".data", address=hex(start + size - 1), size=2)
                with self.assertRaisesRegex(ValueError, "private disc payload"):
                    inventory(self.root, [dict(sections=[owner])])

    def test_receipts_count_unique_initialized_bytes_only(self):
        sections = [dict(name=".data", size=8, address="0x802c16a0"),
                    dict(name=".bss", size=64, address="0x802edd00"),
                    dict(name=".rodata", size=12, address="0x80295be0"),
                    dict(name=".rodata", size=12, address="0x80295be0", shared_from="owner")]
        units = [dict(sections=sections)]
        entry = dict(objects=1, size=4, object_sha256="a"*64, linked_sha256="b"*64)
        receipts = {"example": entry}
        check_receipts(self.root, units, receipts)
        self.assertEqual(data_counts(units, receipts), dict(source=24, total=368188))
        for invalid in ({}, {"example": dict(entry, size=5)}, {"example": dict(entry, linked_sha256="")}):
            with self.assertRaises(ValueError):
                check_receipts(self.root, units, invalid)


class NativeInitializers(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (BUILD / "data/vtables/compiled.elf").is_file():
            raise unittest.SkipTest("Run reconstruct.py first")
        cls.path, cls.original = load_target()
        cls.units = manifests()
        cls.rows = inventory(ROOT, cls.units)
        cls.functions = {f["name"]: int(f["address"], 16) for u in cls.units
                         for f in u["functions"] if f["binding"] == 1}

    def test_all_virtual_tables_have_verified_owners_and_native_pointers(self):
        obj = Elf32((BUILD / "data/vtables/compiled.o").read_bytes())
        targets = dependencies(obj, self.rows["vtables"], self.functions)
        # Merged files take their tables with them, so the counts follow the declared rows: every slot has one pointer.
        slots = sum(len(range(12, row["size"] - 8, 8)) for row in self.rows["vtables"].values())
        self.assertEqual(sum(s["size"]//12 for s in obj.sections if s["type"] == 4), slots)
        self.assertLessEqual(len(targets), slots)
        report = json.loads((BUILD / "report.json").read_text())
        blobs = [b for b in report["source_blobs"] if b["section"] == ".data"]
        tables = [s for s in self.original.symbols() if s["name"].startswith("_vt.") and s["size"]]
        self.assertEqual(len(tables), 407)
        for table in tables:
            start, size = table["address"], table["size"]
            self.assertEqual(sum(b["address"] <= start and start + size <= b["address"] + b["size"]
                                 for b in blobs), 1, table["name"])
        rel = next(s for s in obj.sections if s["type"] == 4)
        bad = bytearray(obj.data)
        struct.pack_into(">i", bad, rel["offset"] + 8, 4)
        with self.assertRaisesRegex(ValueError, "pointer relocation"):
            dependencies(Elf32(bad), self.rows["vtables"], self.functions)

    def test_mad_coefficient_tables(self):
        directory = BUILD / "data/mad"

        def words(name):
            return struct.unpack(">64I", (directory / (name + ".bin")).read_bytes())

        # Check the real-valued inverse-cosine product independently of
        # the assembler's integer approximation.
        scale = [1] + [1 / (math.sqrt(2) * math.cos(k * math.pi / 16)) for k in range(1, 8)]
        self.assertEqual(words("idctprescale"), tuple(round(8192 * x * y) for x in scale for y in scale))
        scan = words("zigzag")
        self.assertEqual(sorted(scan), list(range(64)))
        self.assertEqual(scan[:6], (0, 8, 1, 2, 9, 16))
        diagonals = [sum(divmod(x, 8)) for x in scan]
        self.assertEqual(diagonals, sorted(diagonals))

        codes = []
        for table, leading in (("encodetbl1", ""), ("encodetbl2", "00000000")):
            entries = list(struct.iter_unpack(">4I", (directory / (table + ".bin")).read_bytes()))
            for width, value, unused, code in entries:
                self.assertEqual(unused, 0)
                self.assertEqual(code & ((1 << (16 - width)) - 1), 0)
                codes.append(leading + f"{code:016b}"[:width])
            if not leading:
                self.assertEqual(codes[0], "10")
                entries = entries[1:]
            for positive, negative in zip(entries[::2], entries[1::2]):
                self.assertEqual(positive[0], negative[0])
                self.assertEqual(positive[1] >> 10, negative[1] >> 10)
                self.assertEqual((positive[1] & 1023) + (negative[1] & 1023), 1024)
                self.assertEqual(negative[3] - positive[3], 1 << (16 - positive[0]))
        self.assertEqual(len(codes), 223)
        codes.sort()
        for a, b in zip(codes, codes[1:]):
            self.assertFalse(b.startswith(a))

    def test_reject_changed_initializer(self):
        image = Elf32((BUILD / "data/lists/compiled.elf").read_bytes())
        section = next(s for s in image.sections if s["name"] == ".ctors.ctor_count")
        bad = bytearray(image.data)
        bad[section["offset"]] ^= 1
        with self.assertRaisesRegex(ValueError, "Linked initialized data differs"):
            verify(self.original, Elf32(bad), self.rows["lists"], {3: [], 4: []})

    def test_relink_with_standalone_data_erased_from_original_input(self):
        report = json.loads((BUILD / "report.json").read_text())
        blobs = report["source_blobs"]
        sections = {s["name"]: s for s in self.original.sections}
        damaged = bytearray(self.path.read_bytes())
        erased = 0
        standalone = {"data_" + name for name in self.rows}
        for blob in blobs:
            if blob["unit"] not in standalone:
                continue
            s = sections[blob["section"]]
            offset = s["offset"] + blob["address"] - s["address"]
            size = blob["size"]
            damaged[offset:offset + size] = bytes([0xa5]) * size
            erased += size
        self.assertEqual(len(damaged), self.path.stat().st_size)
        # Merging fragments moves data from the standalone sources to code units, so only the total below is fixed.
        self.assertEqual(erased, sum(row["size"] for rows in self.rows.values() for row in rows.values()))
        self.assertEqual(report["source_data_bytes"], 275786)
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary)
            path = work / "damaged.elf"
            path.write_bytes(damaged)
            # The temporary input supplies only original fragments. The
            # verified ELF remains the reference for the layout and bytes.
            write_context(path, self.original, blobs, work)
            tools = ROOT / "build/tools"
            run([tools / "powerpc-eabi-as", "context.s", "-o", "context.o"], work, work / "as.log")
            run([tools / "powerpc-eabi-ld", "-T", "context.ld", "context.o", "-o", "test.elf"],
                work, work / "ld.log")
            run([tools / "dtk", "elf2dol", "test.elf", "test.dol"], work, work / "dol.log")
            self.assertEqual((work / "test.dol").read_bytes(), (BUILD / "reference.dol").read_bytes())
