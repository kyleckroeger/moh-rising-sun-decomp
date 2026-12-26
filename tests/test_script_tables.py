"""Independent checks for the script dispatch and controller defaults."""

import json
from pathlib import Path
import re
import struct
import unittest
import zlib

from test_executable_boundaries import ROOT, auxiliary, unique_labels
from audit import load_target
from formats import Elf32


BUILD = ROOT / "build/reconstruction/data/script"
DISPATCH = ROOT / "build/reconstruction/units/script_bsbifunc"
SOURCE = ROOT / "src/script/bsbifunc.cpp"


def registrations():
    """The source table's rows, with each identifier computed from the name instead of read."""
    return [(zlib.crc32(stem.upper().encode("ascii")), f"BIFunc_{stem}__FPPiPv") for _, stem in source_rows()]


def source_rows():
    table, = re.findall(r"^BuiltinDispatch g_BIFCRCArray\[\d+\] = \{\n(.*?)^\};$", SOURCE.read_text(),
                        re.MULTILINE | re.DOTALL)
    rows = re.findall(r"^    \{ (0x[0-9a-f]{8}), BIFunc_(\w+) \},$", table, re.MULTILINE)
    if len(rows) != table.count("\n"):
        raise ValueError("Unread line in the dispatch table")
    return rows


def dispatch_table(image, name, size):
    symbol, = [s for s in image.symbols() if s["name"] == "g_BIFCRCArray"]
    section = image.sections[symbol["section"]]
    offset = symbol["address"] - (section["address"] if image.kind == 2 else 0)
    if (section["name"], symbol["size"]) != (name, size):
        raise ValueError("Unexpected dispatch table storage")
    return image.contents(section)[offset:offset + size]


def contents(image, name):
    section, = [s for s in image.sections if s["name"] == name]
    return image.contents(section)


class ScriptRegistrations(unittest.TestCase):
    def test_all_builtins_have_unique_names_and_uppercase_ids(self):
        config = ROOT / "config/GR8E69"
        units = json.loads((config / "project.json").read_text())["units"]
        callbacks = [f["name"] for unit in units for f in json.loads((config / unit).read_text())["functions"]
                     if f["name"].startswith("BIFunc_")]
        rows = registrations()
        self.assertEqual(len(rows), 583)
        self.assertEqual([int(crc, 16) for crc, _ in source_rows()], [crc for crc, _ in rows])
        self.assertEqual(len({crc for crc, _ in rows}), 583)
        self.assertCountEqual([name for _, name in rows], callbacks)
        self.assertEqual(rows[409], (0xdb912483, "BIFunc_RegisterAlarm__FPPiPv"))
        self.assertEqual(rows[433], (0x10f65ab2, "BIFunc_GetFlexProperty__FPPiPv"))


class NativeScriptTables(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not all((path / "compiled.elf").is_file() for path in (BUILD, DISPATCH)):
            raise unittest.SkipTest("Run reconstruct.py first")
        cls.image = Elf32((BUILD / "compiled.elf").read_bytes())
        cls.dispatch = dispatch_table(Elf32((DISPATCH / "compiled.elf").read_bytes()), ".data", 583 * 8)

    def test_generated_crc_tables(self):
        # With the initial CRC set to all ones, zlib XORs out its own
        # initial mask. Undo the final complement to get one raw table row.
        table = contents(self.image, ".rodata.crcTable")
        self.assertEqual(struct.unpack(">256I", table),
                         tuple(zlib.crc32(bytes([i]), 0xffffffff) ^ 0xffffffff for i in range(256)))
        pairs = list(struct.iter_unpack(">II", self.dispatch))
        symbols = unique_labels(load_target()[1])
        self.assertEqual(pairs, [(crc, symbols[name]["address"]) for crc, name in registrations()])

    def test_controller_defaults(self):
        events = list(struct.iter_unpack(">BBHII", contents(self.image, ".data.masterEventTable")))
        self.assertEqual(len(events), 181)
        self.assertTrue(all(row[2:] == (0, 0, 0) for row in events))
        self.assertEqual(sum(row[1] == 2 for row in events), 36)
        self.assertEqual(events[12][:2], (2, 0))

    def test_dispatch_relinks_at_companion_addresses(self):
        # Every BIF callback moves in this layout. Resolve the same object's own relocations, changing only the
        # callback addresses. GNU ld cannot read the object: SN lists local symbols after global ones.
        image = auxiliary("MOH3RDC.ELF")
        symbols = unique_labels(image)
        dispatch = symbols["g_BIFCRCArray"]
        section = image.sections[dispatch["section"]]
        offset = dispatch["address"] - section["address"]
        expected = image.contents(section)[offset:offset + dispatch["size"]]
        dvd = self.dispatch
        self.assertTrue(all(a != b for (a,), (b,) in zip(struct.iter_unpack(">4xI", dvd),
                                                          struct.iter_unpack(">4xI", expected))))
        obj = Elf32((DISPATCH / "compiled.o").read_bytes())
        rows = bytearray(dispatch_table(obj, ".data", len(expected)))
        table, = [s for s in obj.symbols() if s["name"] == "g_BIFCRCArray"]
        relocations, = [s for s in obj.sections if s["type"] == 4 and s["info"] == table["section"]]
        names = [s["name"] for s in obj.symbols()]
        slots = []
        for location, info, addend in struct.iter_unpack(">IIi", obj.contents(relocations)):
            slot = location - table["address"]
            if 0 <= slot < len(rows):
                self.assertEqual((info & 255, addend), (1, 0))  # R_PPC_ADDR32
                struct.pack_into(">I", rows, slot, symbols[names[info >> 8]]["address"])
                slots.append(slot)
        self.assertEqual(sorted(slots), list(range(4, len(rows), 8)))
        self.assertEqual(bytes(rows), expected)
