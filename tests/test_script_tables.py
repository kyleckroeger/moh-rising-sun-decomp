"""Independent checks for the script dispatch and controller defaults."""

import json
from pathlib import Path
import re
import struct
import tempfile
import unittest
import zlib

from test_executable_boundaries import ROOT, auxiliary, unique_labels
from audit import load_target
from formats import Elf32
from tool_runner import run


BUILD = ROOT / "build/reconstruction/data/script"
SOURCE = ROOT / "src/data/script.s"


def registrations():
    stems = re.findall(r"^[ \t]+builtin[ \t]+(\w+)$", SOURCE.read_text(), re.MULTILINE)
    return [(zlib.crc32(stem.upper().encode("ascii")), f"BIFunc_{stem}__FPPiPv") for stem in stems]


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
        self.assertEqual(len({crc for crc, _ in rows}), 583)
        self.assertCountEqual([name for _, name in rows], callbacks)
        self.assertEqual(rows[409], (0xdb912483, "BIFunc_RegisterAlarm__FPPiPv"))
        self.assertEqual(rows[433], (0x10f65ab2, "BIFunc_GetFlexProperty__FPPiPv"))


class NativeScriptTables(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (BUILD / "compiled.elf").is_file():
            raise unittest.SkipTest("Run reconstruct.py first")
        cls.image = Elf32((BUILD / "compiled.elf").read_bytes())

    def test_generated_crc_tables(self):
        # With the initial CRC set to all ones, zlib XORs out its own
        # initial mask. Undo the final complement to get one raw table row.
        table = contents(self.image, ".rodata.crcTable")
        self.assertEqual(struct.unpack(">256I", table),
                         tuple(zlib.crc32(bytes([i]), 0xffffffff) ^ 0xffffffff for i in range(256)))
        pairs = list(struct.iter_unpack(">II", contents(self.image, ".data.g_BIFCRCArray")))
        symbols = unique_labels(load_target()[1])
        self.assertEqual(pairs, [(crc, symbols[name]["address"]) for crc, name in registrations()])

    def test_controller_defaults(self):
        events = list(struct.iter_unpack(">BBHII", contents(self.image, ".data.masterEventTable")))
        self.assertEqual(len(events), 181)
        self.assertTrue(all(row[2:] == (0, 0, 0) for row in events))
        self.assertEqual(sum(row[1] == 2 for row in events), 36)
        self.assertEqual(events[12][:2], (2, 0))

    def test_dispatch_relinks_at_companion_addresses(self):
        # Every BIF callback moves in this layout. Use the same object,
        # changing only the linker assignments and dispatch table address.
        image = auxiliary("MOH3RDC.ELF")
        symbols = unique_labels(image)
        dispatch = symbols["g_BIFCRCArray"]
        start = dispatch["address"]
        section = image.sections[dispatch["section"]]
        offset = start - section["address"]
        expected = image.contents(section)[offset:offset + dispatch["size"]]
        dvd = contents(self.image, ".data.g_BIFCRCArray")
        self.assertTrue(all(a != b for (a,), (b,) in zip(struct.iter_unpack(">4xI", dvd),
                                                          struct.iter_unpack(">4xI", expected))))
        script = [f"{name} = {symbols[name]['address']:#x};" for _, name in registrations()]
        script.append(f"SECTIONS {{ .dispatch {start:#x} : {{ *(.data.g_BIFCRCArray) }} }}")
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            (work / "dispatch.ld").write_text("\n".join(script) + "\n")
            run([ROOT / "build/tools/powerpc-eabi-ld", "-T", "dispatch.ld", "-o", "dispatch.elf",
                 BUILD / "compiled.o"], work, work / "link.log")
            linked = Elf32((work / "dispatch.elf").read_bytes())
            self.assertEqual(contents(linked, ".dispatch"), expected)
