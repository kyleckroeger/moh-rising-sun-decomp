"""Isolated callbacks for the OS diagnostic string fragments."""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class OSRegistration(unittest.TestCase):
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
            self.skipTest("Build the SDK units first")
        for variant in (None, native):
            with self.subTest(unit=unit, native=variant is not None):
                r = Run(variant)
                r.rw(13, ppc.symbols["_SDA_BASE_"]["address"])
                yield r

    def test_version_string_and_identifier(self):
        for r in self.runs("OSRegisterVersion"):
            r.at("OSReport", lambda: r.tracecall("report", r.rr(3), r.text(r.rr(3)), r.rr(4)))
            r.cstring(0x10002340, "library identifier")
            r.call("OSRegisterVersion", 0x10002340)
            self.assertEqual(r.trace, [("report", 0x8045168C, "%s\n", 0x10002340)])

    def test_install_fpu_handler_before_clearing_context(self):
        for r in self.runs("OSContextInit"):
            r.wr(0x800000D8, 0x10001040)
            r.at("__OSSetExceptionHandler",
                 lambda: r.tracecall("install", r.rr(3), r.rr(4), r.rd(0x800000D8)))
            r.at("DBPrintf", lambda: r.tracecall("report", r.rr(3), r.text(r.rr(3)), r.rd(0x800000D8)))
            r.call("__OSContextInit")
            self.assertEqual(r.trace, [
                ("install", 7, ppc.symbols["OSSwitchFPUContext"]["address"], 0x10001040),
                ("report", 0x802DEAF4, "FPU-unavailable handler installed\n", 0),
            ])


class SDKStringPlacement(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import json
        try:
            _, cls.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        cls.config = ppc.ROOT / "config/GR8E69"
        cls.units = [json.loads((cls.config / f"{name}.json").read_text())
                     for name in ("OSRegisterVersion", "OSContextInit")]

    def test_literal_requires_owning_file_and_exact_extent(self):
        from copy import deepcopy
        from project_build import validate_units

        for unit, other in zip(self.units, reversed(self.units)):
            validate_units(self.original, [unit])
            with self.subTest(unit=unit["id"], change="wrong file"):
                bad = dict(unit, original_file=other["original_file"],
                           original_file_index=other["original_file_index"])
                with self.assertRaisesRegex(ValueError, "unique SDK literal"):
                    validate_units(self.original, [bad])
            with self.subTest(unit=unit["id"], change="short string"):
                bad = deepcopy(unit)
                bad["sections"][1]["size"] -= 1
                with self.assertRaisesRegex(ValueError, "string ownership"):
                    validate_units(self.original, [bad])

    def test_relocatable_link_preserves_native_input(self):
        from sdk_build import fragment_contents

        for unit in self.units:
            path = UNITS / unit["id"]
            if not (path / "fragment.o").is_file():
                self.skipTest("Build the SDK fragments first")
            with self.subTest(unit=unit["id"]):
                raw, placed = [ppc.Elf32((path / name).read_bytes())
                               for name in ("compiled.o", "fragment.o")]
                self.assertEqual(fragment_contents(raw), fragment_contents(placed))
                name = unit["sdk_string_fragment"]
                section = next(s for s in placed.sections if s["name"] == name)
                self.assertEqual(section["alignment"], 4)
                self.assertEqual(section["address"], int(unit["sections"][1]["address"], 16))
                for target in (".text", name, ".rela.text"):
                    with self.subTest(changed=target):
                        modified = bytearray(placed.data)
                        offset = next(s["offset"] for s in placed.sections if s["name"] == target)
                        modified[offset] ^= 1
                        self.assertNotEqual(fragment_contents(raw), fragment_contents(ppc.Elf32(modified)))
