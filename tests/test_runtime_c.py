"""Check the compiler output, original boundaries and PowerPC ABI of __va_arg."""
import json
from pathlib import Path
import struct
import unittest

from test_executable_boundaries import auxiliary, executable, unique_labels
import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from formats import Elf32
from native_assembly import assembly_ranges, source_ranges
from project_build import validate_object, validate_units, verify_unit
from runtime_c import check_runtime_original, runtime_section

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / "config/GR8E69"
BUILD = ROOT / "build/reconstruction/units/sn_va_arg"
UNIT = json.loads((CONFIG / "sn_va_arg.json").read_text())


class RuntimeCManifest(unittest.TestCase):
    def test_preserve_original_label_and_profile(self):
        profile = json.loads((CONFIG / "OSFont.json").read_text())
        for key in ("compiler_family", "compiler_version", "compiler_flags", "include_dirs"):
            self.assertEqual(UNIT[key], profile[key])
        self.assertEqual(UNIT["functions"], [])
        self.assertEqual(assembly_ranges([UNIT]), [])
        self.assertEqual(source_ranges(UNIT), [dict(name=".text", address="0x801afeb8", size=244)])
        for change in (dict(id="other"), dict(compiler_flags=[]), dict(source="other.c"),
                       dict(runtime_entry=dict(UNIT["runtime_entry"], type=2, size=244)),
                       dict(functions=[UNIT["runtime_entry"]]), dict(externals={"other": "0x80000000"}),
                       dict(sections=[dict(UNIT["sections"][0], size=248)])):
            with self.assertRaises(ValueError):
                runtime_section(dict(UNIT, **change))


class RuntimeCBuild(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (BUILD / "compiled.elf").is_file():
            raise unittest.SkipTest("Run reconstruct.py first")
        cls.original = auxiliary("MOH3RDVD.ELF")

    def test_boundaries_and_bytes_in_three_layouts(self):
        validate_units(self.original, [UNIT])
        symbols = list(self.original.symbols())
        for name in ("__mod2u", "__va_arg", "PCwriteAsyncInit"):
            with self.assertRaises(ValueError):
                check_runtime_original(UNIT, [s for s in symbols if s["name"] != name], self.original.sections)
        obj = Elf32((BUILD / "compiled.o").read_bytes())
        validate_object(obj, UNIT)
        [text] = [s for s in obj.sections if s["name"] == ".text"]
        linked = Elf32((BUILD / "compiled.elf").read_bytes())
        verify_unit(self.original, linked, UNIT)
        for name in ("MOH3RDVD.ELF", "MOH3RDC.ELF", "STUBRDVD.ELF"):
            image = auxiliary(name)
            labels = unique_labels(image)
            entry = labels["__va_arg"]
            self.assertEqual((entry["size"], entry["type"], entry["binding"]), (0, 0, 1))
            self.assertEqual(entry["address"], labels["__mod2u"]["address"] + 4)
            self.assertEqual(obj.contents(text), executable(image, entry["address"], 244))

    @unittest.skipIf(ppc.Uc is None, "Requires Unicorn")
    def test_argument_addresses_and_cursor_updates(self):
        ppc.original = self.original
        ppc.symbols = {s["name"]: s for s in self.original.symbols() if s["section"]}
        ap, save, stack = 0x10100000, 0x10100100, 0x10100204
        for candidate in (None, BUILD):
            run = Run(candidate)
            run.wr(save, 0x10100300)
            # Type, initial GPR and FPR indexes, return value, next indexes and stack pointer.
            for kind, gpr, fpr, result, next_gpr, next_fpr, next_stack in (
                (0, 0, 0, 0x10100300, 1, 0, stack),
                (1, 7, 0, save + 28, 8, 0, stack),
                (1, 8, 0, stack, 8, 0, stack + 4),
                (2, 1, 0, save + 8, 4, 0, stack),
                (2, 7, 0, stack + 4, 8, 0, stack + 12),
                (3, 2, 7, save + 88, 2, 8, stack),
                (3, 2, 8, stack + 4, 2, 8, stack + 12),
                (4, 3, 5, stack + 12, 3, 5, stack + 28),
            ):
                with self.subTest(candidate=candidate, kind=kind, gpr=gpr, fpr=fpr):
                    run.u.mem_write(ap, struct.pack(">BB2xII", gpr, fpr, stack, save))
                    self.assertEqual(run.call("__va_arg", ap, kind), result)
                    self.assertEqual(run.u.mem_read(ap, 12),
                                     struct.pack(">BB2xII", next_gpr, next_fpr, next_stack, save))
