"""Ownership of static members without initializers, and of vtables of classes with several bases."""
import copy
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from audit import load_target
from formats import Elf32
from project_build import compile_unit, target_section, validate_object, validate_units, verify_unit
from setup import setup
from setup_compiler import setup_compiler

MEMBER = "_33GeoPrim_Moh3_Cpt_Falloff_Texture2.gIdentifier"


class VtableNames(unittest.TestCase):
    def test_primary_and_secondary_tables(self):
        prefix = ".gnu.linkonce.d._vt."
        for name in ("9CAISplash", "Q34EALA9Character8Sentinel.8ISubject"):
            self.assertEqual(target_section(dict(name=prefix + name, target_name=".data")), ".data")
        for name in ("", "A.", ".B", "A.B.C", "A B"):
            with self.assertRaises(ValueError):
                target_section(dict(name=prefix + name, target_name=".data"))


class CommonStorage(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, cls.original = load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        unit = json.loads((ROOT / "config/GR8E69/eagl_cpt_falloff_texture2_render.json").read_text())
        cls.source = (ROOT / unit["source"]).read_text()
        address = unit["externals"].pop(MEMBER)
        unit["commons"] = {MEMBER: dict(address=address, size=4)}
        cls.unit = unit
        cls.tools = setup()
        cls.compilers = {"ProDG/" + v: setup_compiler(v, "ProDG") for v in {"3.8.1", unit["compiler_version"]}}

    def build(self, unit, extra, folder):
        source = folder / "candidate.cpp"
        source.write_text(self.source + extra)
        work = folder / "work"
        work.mkdir()
        compile_unit(dict(unit, source=str(source)), self.original, self.tools, self.compilers, work)
        return Elf32((work / "compiled.elf").read_bytes())

    def test_defined_member_links_at_its_original_address(self):
        validate_units(self.original, [self.unit])
        with tempfile.TemporaryDirectory() as folder:
            linked = self.build(self.unit, "\nunsigned int GeoPrim_Moh3_Cpt_Falloff_Texture2::gIdentifier;\n", Path(folder))
            verify_unit(self.original, linked, self.unit)
            obj = Elf32((Path(folder) / "work/compiled.o").read_bytes())
            for commons in (None, {MEMBER: dict(address=self.unit["commons"][MEMBER]["address"], size=8)}):
                bad = copy.deepcopy(self.unit)
                bad.pop("commons") if commons is None else bad.update(commons=commons)
                with self.assertRaisesRegex(ValueError, "common storage"):
                    validate_object(obj, bad)

    def test_declared_but_not_defined(self):
        with tempfile.TemporaryDirectory() as folder, self.assertRaisesRegex(ValueError, "common storage"):
            self.build(self.unit, "", Path(folder))

    def test_original_object_and_single_owner(self):
        good = self.unit["commons"][MEMBER]
        for change in (dict(good, size=8), dict(good, address=hex(int(good["address"], 16) + 4))):
            with self.assertRaisesRegex(ValueError, "Common storage differs"):
                validate_units(self.original, [dict(self.unit, commons={MEMBER: change})])
        other = json.loads((ROOT / "config/GR8E69/script_alarm.json").read_text())
        validate_units(self.original, [self.unit, other])
        with self.assertRaisesRegex(ValueError, "overlap"):
            validate_units(self.original, [self.unit, dict(other, commons={MEMBER: good})])


if __name__ == "__main__":
    unittest.main()
