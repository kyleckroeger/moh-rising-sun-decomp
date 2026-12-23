"""Boundary, native object, second-layout and mutation checks for the skin pair."""
import json
import os
from pathlib import Path
import shutil
import struct
import sys
import tempfile
import unittest

from test_executable_boundaries import auxiliary, executable, unique_labels

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from audit import load_target
from formats import Elf32
from project_build import validate_object, validate_units, verify_unit
from native_assembly import assembly_ranges, assembly_section, check_original
from tool_runner import run

BUILD = ROOT / "build/reconstruction/units"
CONFIG = ROOT / "config/GR8E69"
PAIR = [json.loads((CONFIG / f"eagl_skin_{part}.json").read_text()) for part in ("upload", "matrices")]


class SkinManifests(unittest.TestCase):
    def test_pair_is_complete_with_no_sized_function_claims(self):
        project = json.loads((CONFIG / "project.json").read_text())
        for unit in PAIR:
            self.assertEqual(project["units"].count(unit["id"] + ".json"), 1)
            self.assertEqual(unit["functions"], [])
            entry = unit["assembly_entry"]
            self.assertEqual((entry["type"], entry["binding"], entry["size"]), (0, 1, 0))
        self.assertEqual([s["size"] for s in assembly_ranges(PAIR)], [216, 684])
        for incomplete in (PAIR[:1], PAIR[1:], [PAIR[0], PAIR[0]]):
            with self.assertRaises(ValueError):
                assembly_ranges(incomplete)

    def test_no_partial_assembly_or_alternate_profiles(self):
        for unit in PAIR:
            entry = unit["assembly_entry"]
            text = unit["sections"][0]
            for change in (dict(functions=[dict(entry, size=text["size"])]),
                           dict(assembly_entry=dict(entry, type=2)),
                           dict(assembly_entry=dict(entry, binding=0)),
                           dict(sections=[dict(text, size=text["size"] - 4)]),
                           dict(sections=[dict(text, size=text["size"] + 4)]),
                           dict(sections=[dict(text, address="0x801ad06c")]),
                           dict(id="other"), dict(source="src/eagl/other.s"),
                           dict(strip_unused=True), dict(compiler_flags=["-O2"]),
                           dict(discarded_functions=["other"]), dict(category="restored_library")):
                with self.subTest(unit=unit["id"], change=change), self.assertRaises(ValueError):
                    assembly_section(dict(unit, **change))
        with self.assertRaises(ValueError):
            assembly_section(dict(PAIR[0], externals={}))


class NativeSkinAssembly(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not all((BUILD / u["id"] / "compiled.elf").is_file() for u in PAIR):
            raise unittest.SkipTest("Run reconstruct.py first")
        cls.original = load_target()[1]

    def test_original_entry_and_both_neighbors_are_required(self):
        validate_units(self.original, PAIR)
        symbols = list(self.original.symbols())
        for unit in PAIR:
            start = int(unit["assembly_entry"]["address"], 16)
            end = start + unit["sections"][0]["size"]
            for address in (start, end):
                with self.assertRaises(ValueError):
                    check_original(unit, [s for s in symbols if s["address"] != address], self.original.sections)
            with self.assertRaises(ValueError):
                check_original(unit, [s for s in symbols if s["address"] + s["size"] != start
                                      or not s["size"]], self.original.sections)
            label = next(s for s in symbols if s["name"] == unit["assembly_entry"]["name"])
            for change in (dict(address=start + 4), dict(size=4), dict(type=2), dict(binding=0)):
                with self.assertRaises(ValueError):
                    check_original(unit, [dict(s, **change) if s is label else s for s in symbols],
                                   self.original.sections)
            with self.assertRaises(ValueError):
                check_original(unit, symbols + [dict(label, name="extra", address=start + 4)],
                               self.original.sections)

    def test_native_labels_relocations_and_full_text_are_checked(self):
        for unit in PAIR:
            path = BUILD / unit["id"]
            obj = Elf32((path / "compiled.o").read_bytes())
            linked = Elf32((path / "compiled.elf").read_bytes())
            validate_object(obj, unit)
            verify_unit(self.original, linked, unit)
            for image in (obj, linked):
                [table] = [s for s in image.sections if s["type"] == 2]
                index = next(i for i, s in enumerate(image.symbols()) if s["name"] == unit["assembly_entry"]["name"])
                damaged = bytearray(image.data)
                struct.pack_into(">I", damaged, table["offset"] + 16 * index + 8, 4)
                with self.assertRaisesRegex(ValueError, "assembly entry"):
                    if image is obj:
                        validate_object(Elf32(damaged), unit)
                    else:
                        verify_unit(self.original, Elf32(damaged), unit)
            rel = next(s for s in obj.sections if s["type"] == 4)
            for offset in range(rel["offset"], rel["offset"] + rel["size"], 12):
                damaged = bytearray(obj.data)
                damaged[offset + 11] ^= 4  # Point to a different word.
                with self.assertRaisesRegex(ValueError, "relocations differ"):
                    validate_object(Elf32(damaged), unit)
            text = next(s for s in linked.sections if s["name"] == ".text")
            damaged = bytearray(linked.data)
            damaged[text["offset"] + text["size"] - 1] ^= 1
            with self.assertRaisesRegex(ValueError, "bytes differ"):
                verify_unit(self.original, Elf32(damaged), unit)

    def test_same_objects_relocate_to_companion_program(self):
        other = auxiliary("MOH3RDC.ELF")
        labels = unique_labels(other)
        compiler = ROOT / "build/compiler/ProDG/3.8.1"
        wrapper = ROOT / "build/compiler/wibo"
        env = dict(os.environ, SN_NGC_PATH="Z:" + str(compiler).replace("/", "\\"))
        for unit in PAIR:
            name = unit["assembly_entry"]["name"]
            address = labels[name]["address"]
            self.assertEqual(address + 0x5320, int(unit["assembly_entry"]["address"], 16))
            with tempfile.TemporaryDirectory(dir=ROOT / "build") as temp:
                work = Path(temp)
                shutil.copyfile(BUILD / unit["id"] / "compiled.o", work / "compiled.o")
                script = f"SECTIONS {{ .text {address:#x} : {{ *(.text) }}\n"
                for symbol in unit["externals"]:
                    script += f"{symbol} = {labels[symbol]['address']:#x};\n"
                (work / "other.ld").write_text(script + "}\n")
                run([wrapper, compiler / "ngcld.exe", "-T", "other.ld", "-o", "other.elf", "compiled.o"],
                    work, work / "link.log", env)
                linked = Elf32((work / "other.elf").read_bytes())
                [text] = [s for s in linked.sections if s["flags"] & 2 and s["size"]]
                self.assertEqual((text["name"], text["address"], text["flags"]), (".text", address, 6))
                self.assertFalse(any(s["type"] in (4, 9) and s["size"] for s in linked.sections))
                self.assertEqual(unique_labels(linked)[name], dict(labels[name], section=text["index"]))
                self.assertEqual(linked.contents(text), executable(other, address, unit["sections"][0]["size"]))
