"""Ownership of static members without initializers, and of vtables of classes with several bases."""
import copy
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
EMPTY, EMPTY2 = "MathLLAngleInit__Fv", "NightRunnerInit__Fv"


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
        # A small file of our own, so that merging sources never moves it: one empty function of the game and the member.
        function = next(f for f in cls.original.symbols() if f["name"] == EMPTY and f["type"] == 2)
        cls.source = f"""
struct GeoPrim_Moh3_Cpt_Falloff_Texture2 {{ static unsigned int gIdentifier; }};
void MathLLAngleInit() {{}}
"""
        cls.unit = dict(
            id="common_storage_check", source="", category="reconstructed_game", compiler_version="3.9.3",
            compiler_flags=["-O2", "-G0", "-fno-exceptions", "-fno-static-dtors"], include_dirs=[], strip_unused=False,
            sections=[dict(name=".text", address=hex(function["address"]), size=4)],
            functions=[dict(name=EMPTY, address=hex(function["address"]), size=4, binding=1)],
            externals={}, commons={MEMBER: dict(address="0x8045263c", size=4)},
            discarded_functions=[], undefined_in_discarded_code=[])
        cls.tools = setup()
        cls.compilers = {"ProDG/" + v: setup_compiler(v, "ProDG") for v in ("3.8.1", "3.9.3")}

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
        function = next(f for f in self.original.symbols() if f["name"] == EMPTY2 and f["type"] == 2)
        address = hex(function["address"])
        other = dict(self.unit, id="other", sections=[dict(name=".text", address=address, size=4)],
                     functions=[dict(name=EMPTY2, address=address, size=4, binding=1)])
        with self.assertRaisesRegex(ValueError, "overlap"):
            validate_units(self.original, [self.unit, other])


if __name__ == "__main__":
    unittest.main()
