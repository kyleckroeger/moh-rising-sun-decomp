"""Pin SN native windows, their symbolic references and the two companion links."""
import copy
import json
import os
from pathlib import Path
import shutil
import struct
import tempfile
import unittest

from test_executable_boundaries import auxiliary, executable, unique_labels
from audit import load_target
from formats import Elf32
from native_assembly import assembly_ranges, assembly_section, check_original, source_ranges
from project_build import validate_object, validate_units, verify_unit
from sn_assembly import SN_UNITS
from tool_runner import run

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build/reconstruction/units"
CONFIG = ROOT / "config/GR8E69"
UNITS = [json.loads((CONFIG / (name + ".json")).read_text()) for name in SN_UNITS]


class SNManifests(unittest.TestCase):
    def test_sections_preserve_unsized_labels_and_exclude_embedded_data(self):
        project = json.loads((CONFIG / "project.json").read_text())
        for unit in UNITS:
            self.assertEqual(project["units"].count(unit["id"] + ".json"), 1)
            self.assertEqual(unit["functions"], [])
            for label in [unit["assembly_entry"], *unit.get("assembly_labels", [])]:
                self.assertEqual((label["type"], label["size"]), (0, 0))
            if unit["id"] == "sn_startup":
                self.assertEqual([(s["address"], s["size"]) for s in source_ranges(unit)],
                                 [("0x80035300", 552), ("0x80035534", 308)])
            elif unit["id"] == "sn_vectors":
                self.assertEqual([(s["address"], s["size"]) for s in source_ranges(unit)],
                                 [("0x801ae3f4", 68), ("0x801ae448", 160), ("0x801ae4f8", 1452)])
            elif unit["id"] == "sn_eabi":
                self.assertEqual(source_ranges(unit), [dict(name=".text", address="0x801afe54", size=100)])
                self.assertEqual(unit["sections"][1], dict(name=".rodata", address="0x802b8410", size=8))
                with self.assertRaises(ValueError):
                    assembly_section(dict(unit, sections=unit["sections"][:1]))
            else:
                self.assertEqual(source_ranges(unit), unit["sections"])
        self.assertEqual(sum(s["size"] for s in assembly_ranges(UNITS)),
                         sum(u["sections"][0]["size"] for u in UNITS) - 44)
        with self.assertRaises(ValueError):
            assembly_ranges(UNITS + UNITS)

    def test_reject_changes_to_extent_profile_binding_and_scope(self):
        for unit in UNITS:
            section = unit["sections"][0]
            for change in (dict(sections=[dict(section, size=section["size"] - 4)]),
                           dict(category="reconstructed_game"), dict(compiler_flags=["-O2"]),
                           dict(functions=[unit["assembly_entry"]]),
                           dict(assembly_entry=dict(unit["assembly_entry"], type=2)),
                           dict(externals={}), dict(id="other")):
                with self.subTest(unit=unit["id"], change=change), self.assertRaises(ValueError):
                    assembly_section(dict(unit, **change))
            if "assembly_labels" in unit:
                damaged = copy.deepcopy(unit)
                damaged["assembly_labels"][-1]["binding"] ^= 1
                with self.assertRaises(ValueError):
                    assembly_section(damaged)
            if "local_external_files" in unit:
                with self.assertRaises(ValueError):
                    assembly_section(dict(unit, local_external_files={}))


class NativeSNAssembly(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not all((BUILD / u["id"] / "compiled.elf").is_file() for u in UNITS):
            raise unittest.SkipTest("Run reconstruct.py first")
        cls.original = load_target()[1]

    def test_original_labels_and_neighbors(self):
        validate_units(self.original, UNITS)
        symbols = list(self.original.symbols())
        for unit in UNITS:
            entry = unit["assembly_entry"]["name"]
            with self.assertRaises(ValueError):
                check_original(unit, [s for s in symbols if s["name"] != entry], self.original.sections)
            for name, _ in SN_UNITS[unit["id"]][2]:
                with self.assertRaises(ValueError):
                    check_original(unit, [s for s in symbols if s["name"] != name], self.original.sections)

    def test_relocations_and_linked_bytes_including_constants(self):
        for unit in UNITS:
            path = BUILD / unit["id"]
            obj = Elf32((path / "compiled.o").read_bytes())
            validate_object(obj, unit)
            rel = next(s for s in obj.sections if s["type"] == 4)
            for offset in range(rel["offset"], rel["offset"] + rel["size"], 12):
                damaged = bytearray(obj.data)
                damaged[offset + 11] ^= 4
                with self.assertRaisesRegex(ValueError, "relocations differ"):
                    validate_object(Elf32(damaged), unit)
            linked = Elf32((path / "compiled.elf").read_bytes())
            verify_unit(self.original, linked, unit)
            section = next(s for s in linked.sections if s["name"] == unit["sections"][0]["name"])
            offsets = [0, section["size"] - 1]
            if unit["id"] == "sn_startup":
                offsets.extend((0x228, 0x22c, 0x230))
            elif unit["id"] == "sn_vectors":
                offsets.extend((0x44, 0x53, 0xf4, 0x103))
            for offset in offsets:
                damaged = bytearray(linked.data)
                damaged[section["offset"] + offset] ^= 1
                with self.assertRaisesRegex(ValueError, "bytes differ"):
                    verify_unit(self.original, Elf32(damaged), unit)

    def test_conversion_constant_and_library_markers(self):
        unit = next(u for u in UNITS if u["id"] == "sn_eabi")
        for filename in ("compiled.o", "compiled.elf"):
            raw = (BUILD / unit["id"] / filename).read_bytes()
            [pool] = [s for s in Elf32(raw).sections if s["name"] == ".rodata"]
            altered = bytearray(raw)
            altered[pool["offset"] + 7] ^= 1
            with self.assertRaisesRegex(ValueError, "conversion constant"):
                if filename.endswith(".o"):
                    validate_object(Elf32(altered), unit)
                else:
                    verify_unit(self.original, Elf32(altered), unit)
        for image in (self.original, auxiliary("MOH3RDC.ELF"), auxiliary("STUBRDVD.ELF")):
            labels = unique_labels(image)
            start = labels["__cvt_fp2unsigned"]["address"]
            self.assertEqual(labels["__shr2u"]["address"] - start, 72)
            self.assertEqual(labels["__va_arg"]["address"] - start, 100)
            self.assertEqual(labels["PCwriteAsyncInit"]["address"] - start, 344)
            files = [s["name"].replace("\\", "/").rsplit("/", 1)[-1]
                     for s in image.symbols() if s["type"] == 4]
            self.assertEqual(files.count("tea151.tmp"), 1)
            self.assertEqual(files[files.index("tea151.tmp") + 1], "FSasync.c")

    def test_same_objects_relocate_to_both_companions(self):
        compiler = ROOT / "build/compiler/ProDG/3.8.1"
        wrapper = ROOT / "build/compiler/wibo"
        env = dict(os.environ, SN_NGC_PATH="Z:" + str(compiler).replace("/", "\\"))
        for filename in ("MOH3RDC.ELF", "STUBRDVD.ELF"):
            image = auxiliary(filename)
            labels = unique_labels(image)
            for unit in UNITS:
                with self.subTest(image=filename, unit=unit["id"]), tempfile.TemporaryDirectory(dir=ROOT / "build") as tmp:
                    work = Path(tmp)
                    shutil.copyfile(BUILD / unit["id"] / "compiled.o", work / "compiled.o")
                    section = unit["sections"][0]
                    name = section["name"]
                    entry = unit["assembly_entry"]
                    # The monitor and vectors have instructions before the first named label.
                    prefix = int(entry["address"], 16) - int(section["address"], 16)
                    address = labels[entry["name"]]["address"] - prefix
                    if unit["id"] == "sn_startup":
                        self.assertEqual(image.entry, address)
                    script = f"SECTIONS {{ {name} {address:#x} : {{ *({name}) }}\n"
                    if unit["id"] == "sn_eabi":
                        # Recover the address from this image's lis/addi pair, including
                        # the sign of the low half. Keep the pool out of code coverage.
                        high, low = struct.unpack(">xxHxxh", executable(image, address + 4, 8))
                        split = (high << 16) + low
                        [pool] = [s for s in image.sections if s["name"] == ".rodata"]
                        offset = split - pool["address"]
                        self.assertGreaterEqual(offset, 0)
                        expected = image.contents(pool)[offset:offset + 8]
                        self.assertEqual(expected, struct.pack(">d", 2**31))
                        script += f".rodata {split:#x} : {{ *(.rodata) }}\n"
                    for external in unit["externals"]:
                        script += f"{external} = {labels[external]['address']:#x};\n"
                    (work / "other.ld").write_text(script + "}\n")
                    run([wrapper, compiler / "ngcld.exe", "-T", "other.ld", "-o", "other.elf", "compiled.o"],
                        work, work / "link.log", env)
                    linked = Elf32((work / "other.elf").read_bytes())
                    [output] = [s for s in linked.sections if s["name"] == name]
                    self.assertEqual(output["address"], address)
                    self.assertEqual(linked.contents(output), executable(image, address, section["size"]))
                    if unit["id"] == "sn_eabi":
                        [data] = [s for s in linked.sections if s["name"] == ".rodata"]
                        self.assertEqual((data["address"], linked.contents(data)), (split, expected))
                    generated = unique_labels(linked)
                    for label in [unit["assembly_entry"], *unit.get("assembly_labels", [])]:
                        key = label["name"]
                        self.assertEqual(dict(generated[key], section=None), dict(labels[key], section=None))
