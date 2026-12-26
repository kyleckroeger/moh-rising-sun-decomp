"""Ownership of static members without initializers, and of vtables of classes with several bases."""
import copy
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from audit import load_target
from formats import Elf32
from project_build import check_dropped_destructor, check_only_dropped, compile_unit, record_process, stripped_weak_functions, target_section, validate_object, validate_units, verify_unit
from setup import setup
from setup_compiler import setup_compiler

MEMBER = "_33GeoPrim_Moh3_Cpt_Falloff_Texture2.gIdentifier"
WEAK = ".gnu.linkonce.t."
EMPTY, EMPTY2 = "MathLLAngleInit__Fv", "NightRunnerInit__Fv"

# What SN emits for an inline function that needs a body: a weak symbol in a section of its own.
INLINE = f"""
void NightRunnerInit() __attribute__((weak, section("{WEAK}{EMPTY2}")));
void NightRunnerInit() {{}}
"""

COPY = "GetRadius__C7IVolume"
RADIUS = f"""
struct IVolume {{ float GetRadius() const __attribute__((weak, section("{WEAK}{COPY}"))); }};
float IVolume::GetRadius() const {{ return %s; }}
"""


class VtableNames(unittest.TestCase):
    def test_primary_and_secondary_tables(self):
        prefix = ".gnu.linkonce.d._vt."
        for name in ("9CAISplash", "Q34EALA9Character8Sentinel.8ISubject"):
            self.assertEqual(target_section(dict(name=prefix + name, target_name=".data")), ".data")
        for name in ("", "A.", ".B", "A.B.C", "A B"):
            with self.assertRaises(ValueError):
                target_section(dict(name=prefix + name, target_name=".data"))


class Compiled(unittest.TestCase):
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


class CommonStorage(Compiled):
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

    def weak_unit(self):
        function = next(f for f in self.original.symbols() if f["name"] == EMPTY2 and f["type"] == 2)
        address = hex(function["address"])
        unit = copy.deepcopy(self.unit)
        del unit["commons"]
        unit["sections"].append(dict(name=WEAK + EMPTY2, target_name=".text", address=address, size=4))
        unit["functions"].append(dict(name=EMPTY2, address=address, size=4, binding=1))
        return unit

    def test_weak_function_away_from_the_file(self):
        unit = self.weak_unit()
        validate_units(self.original, [unit])
        with tempfile.TemporaryDirectory() as folder:
            linked = self.build(unit, INLINE, Path(folder))
            blobs = verify_unit(self.original, linked, unit)
            self.assertEqual(sorted(b["address"] for b in blobs), sorted(int(s["address"], 16) for s in unit["sections"]))
            obj = Elf32((Path(folder) / "work/compiled.o").read_bytes())
            # Without the section entry, the function would hide inside the unit's code.
            hidden = copy.deepcopy(unit)
            hidden["sections"].pop()
            with self.assertRaises(ValueError):
                validate_object(obj, hidden)

    def test_data_behind_a_gap(self):
        """A file may own data on both sides of bytes that its source does not define."""
        name = ".data.behind_gap"
        period = next(s for s in self.original.symbols() if s["name"] == "PERIOD.3039")  # 1/30, in Jump.cpp
        unit = copy.deepcopy(self.unit)
        del unit["commons"]
        unit["sections"].append(dict(name=name, target_name=".data", address=hex(period["address"]), size=4))
        validate_units(self.original, [unit])
        source = 'extern %s kPeriod __attribute__((section("%s"))); %s kPeriod = %s;\n'
        with tempfile.TemporaryDirectory() as folder:
            linked = self.build(unit, source % ("float", name, "float", "1.0f / 30"), Path(folder))
            self.assertIn(period["address"], [b["address"] for b in verify_unit(self.original, linked, unit)])
        for kind, value in (("float", "1.0f / 31"), ("const float", "1.0f / 30")):
            with self.subTest(kind=kind, value=value), tempfile.TemporaryDirectory() as folder:
                with self.assertRaises(ValueError):
                    verify_unit(self.original, self.build(unit, source % (kind, name, kind, value), Path(folder)), unit)
        for change in (dict(target_name=".rodata"), dict(target_name=".bss"), dict(name=".data2.x"), dict(type=8)):
            with self.subTest(change=change), self.assertRaises(ValueError):
                target_section(dict(unit["sections"][-1], **change))

    def test_an_ordinary_function_is_not_weak(self):
        with tempfile.TemporaryDirectory() as folder, self.assertRaises(ValueError):
            self.build(self.weak_unit(), "\nvoid NightRunnerInit() {}\n", Path(folder))

    def test_unused_weak_function_is_dropped(self):
        """The original linker removed a weak function that nothing refers to."""
        name = "Unused__Fi"
        unit = dict(self.unit, strip_unused=True, discarded_functions=[name], undefined_in_discarded_code=["Other__Fv"])
        del unit["commons"]
        source = f"""
void Other();
int Unused(int) __attribute__((weak, section("{WEAK}{name}")));
int Unused(int n) {{ Other(); return n ? Unused(n - 1) : 0; }}
"""
        validate_units(self.original, [unit])
        with tempfile.TemporaryDirectory() as folder:
            verify_unit(self.original, self.build(unit, source, Path(folder)), unit)
        for change, extra, message in ((dict(discarded_functions=[]), "", "function set"),
                                       (dict(strip_unused=False), "", "complete stripped"),
                                       ({}, "int (*keep)(int) = Unused;", "")):
            with (self.subTest(change=change, extra=extra), tempfile.TemporaryDirectory() as folder,
                  self.assertRaisesRegex(ValueError, message)):
                self.build(dict(unit, **change), source + extra, Path(folder))
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "work/compiled.o"
            with self.assertRaises(ValueError):
                self.build(unit, source + "int (*keep)(int) = Unused;", Path(folder))
            with self.assertRaisesRegex(ValueError, "refers to a stripped weak function"):
                stripped_weak_functions(unit, Elf32(path.read_bytes()))

    def test_weak_function_must_be_one_original_function(self):
        for section, function in ((dict(size=8), {}), (dict(size=8), dict(size=8)), (dict(name=WEAK + "Other__Fv"), {}),
                                  ({}, dict(binding=0)), (dict(target_name=".rodata"), {}),
                                  (dict(address=self.unit["sections"][0]["address"]), dict(address=self.unit["sections"][0]["address"]))):
            unit = self.weak_unit()
            unit["sections"][-1].update(section)
            unit["functions"][-1].update(function)
            with self.subTest(section=section, function=function), self.assertRaises(ValueError):
                validate_units(self.original, [unit])
        other = dict(self.unit, id="other", sections=[dict(name=".text", address=self.weak_unit()["sections"][-1]["address"], size=4)],
                     functions=[self.weak_unit()["functions"][-1]])
        with self.assertRaisesRegex(ValueError, "overlap"):
            validate_units(self.original, [self.weak_unit(), other])

    def copy_unit(self):
        """A unit that also emits IVolume::GetRadius, an inline virtual whose one kept copy lies in another file."""
        unit = copy.deepcopy(self.unit)
        del unit["commons"]
        kept = next(f["address"] for f in self.original.symbols() if f["name"] == COPY)
        rodata = next(s for s in self.original.sections if s["name"] == ".rodata")
        data = self.original.contents(rodata)
        pool = next(rodata["address"] + i for i in range(0, len(data), 4) if data[i:i + 4] == b"\xbf\x80\0\0")
        unit["sections"].append(dict(name=".rodata", address=hex(pool), size=4))
        unit["weak_copies"] = [COPY]
        return unit, kept

    def test_weak_copy_keeps_its_literal_and_owns_no_code(self):
        unit, kept = self.copy_unit()
        validate_units(self.original, [unit])
        with tempfile.TemporaryDirectory() as folder:
            blobs = verify_unit(self.original, self.build(unit, RADIUS % "-1.0f", Path(folder)), unit)
            self.assertEqual({b["section"] for b in blobs}, {".text", ".rodata"})
            self.assertFalse(any(b["address"] <= kept < b["address"] + b["size"] for b in blobs))
            obj = Elf32((Path(folder) / "work/compiled.o").read_bytes())
            undeclared = {k: v for k, v in unit.items() if k != "weak_copies"}
            with self.assertRaises(ValueError):
                validate_object(obj, undeclared)

    def test_small_data_unit_may_have_commons_and_weak_copies(self):
        name = "SetRadius__7IVolumef"
        unit = dict(self.unit, compiler_version="3.8.1", compiler_flags=["-O2", "-G8", "-fno-exceptions"],
                    sda_externals=[], weak_copies=[name])
        source = f"""
unsigned int GeoPrim_Moh3_Cpt_Falloff_Texture2::gIdentifier;
struct IVolume {{ void SetRadius(float) __attribute__((weak, section("{WEAK}{name}"))); }};
void IVolume::SetRadius(float) {{ %s }}
"""
        validate_units(self.original, [unit])
        with tempfile.TemporaryDirectory() as folder:
            linked = self.build(unit, source % "", Path(folder))
            verify_unit(self.original, linked, unit)
            member = next(s for s in linked.symbols() if s["name"] == MEMBER)
            self.assertEqual(member["address"], 0x8045263c)
        with tempfile.TemporaryDirectory() as folder, self.assertRaises((ValueError, RuntimeError)):
            self.build(unit, source % "extern int other; other = 1;", Path(folder))

    def test_weak_copy_must_equal_the_kept_one(self):
        unit, _ = self.copy_unit()
        for value, message in (("1.0f", "literal differs"), ("-1.0f + unknown", ""), ("0.0f * unknown", "")):
            with (self.subTest(value=value), tempfile.TemporaryDirectory() as folder,
                  self.assertRaisesRegex((ValueError, RuntimeError), message)):
                self.build(unit, "\nstatic float unknown = 2.0f;" + RADIUS % value if message == "" else RADIUS % value, Path(folder))

    def test_weak_copy_may_return_an_equal_string(self):
        unit, _ = self.copy_unit()
        name = "ClassName__C8LeafNode"
        rodata = next(s for s in self.original.sections if s["name"] == ".rodata")
        pool = rodata["address"] + self.original.contents(rodata).index(b"\0LeafNode\0\0\0\0") + 1
        unit["sections"][-1] = dict(name=".rodata", address=hex(pool), size=12)
        unit["weak_copies"] = [name]
        source = f"""
struct LeafNode {{ const char *ClassName() const __attribute__((weak, section("{WEAK}{name}"))); }};
const char *LeafNode::ClassName() const {{ return %s; }}
"""
        with tempfile.TemporaryDirectory() as folder:
            verify_unit(self.original, self.build(unit, source % '"LeafNode"', Path(folder)), unit)
        for value, message in (('"LeafNodf"', "literal differs"), ('"LeafNod\\1"', "other than a string"),
                               ("text", "other than a string")):
            before = 'extern const char text[]; const char text[] = "LeafNode";' if value == "text" else ""
            with (self.subTest(value=value), tempfile.TemporaryDirectory() as folder,
                  self.assertRaisesRegex(ValueError, message)):
                self.build(unit, before + source % value, Path(folder))

    def test_weak_copy_needs_one_original_and_no_double_role(self):
        unit, _ = self.copy_unit()
        for names in ([], ["Absent__C7IVolume"], [COPY, COPY], [EMPTY]):
            with self.subTest(names=names), self.assertRaises(ValueError):
                validate_units(self.original, [dict(unit, weak_copies=names)])


class UnnamedNamespace(Compiled):
    """SN names a file's unnamed namespace after its path and the compiler's process number."""

    SOURCE = """
namespace {
struct Pool { int unknown[2]; char *base; unsigned int size; bool Contains(void *) const; };
bool Pool::Contains(void *p) const {
    if (p < base || p > base + size)
        return false;
    return true;
}
}
"""
    NAME = "Contains__CQ256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4PoolPv"

    def pool_unit(self, folder):
        source = folder / "AnimationAllocator.cpp"
        source.write_text(self.SOURCE)
        file = next(i for i, s in enumerate(self.original.symbols()) if s["name"] == source.name and s["type"] == 4)
        unit = dict(self.unit, source=str(source), original_file=source.name, original_file_index=file,
                    source_path="source/Character/AnimationAllocator.cpp", compiler_process=1964,
                    sections=[dict(name=".text", address="0x8007f504", size=44)],
                    functions=[dict(name=self.NAME, address="0x8007f504", size=44, binding=1)])
        del unit["commons"]
        return unit

    def compile(self, unit, folder):
        work = folder / "work"
        work.mkdir()
        compile_unit(unit, self.original, self.tools, self.compilers, work)
        return Elf32((work / "compiled.elf").read_bytes())

    def test_function_links_under_its_original_name(self):
        with tempfile.TemporaryDirectory() as folder:
            unit = self.pool_unit(Path(folder))
            validate_units(self.original, [unit])
            verify_unit(self.original, self.compile(unit, Path(folder)), unit)

    def test_wrong_records_are_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            unit = self.pool_unit(Path(folder))
            for change in (dict(compiler_process=1968), dict(compiler_process=0), dict(compiler_process="1964"),
                           dict(compiler_process=None), dict(source_path=None), dict(source_path="../AnimationAllocator.cpp"),
                           dict(source_path="source/Other/AnimationAllocator.cpp"), dict(source_path="source/Character/Jump.cpp")):
                with self.subTest(change=change), self.assertRaises(ValueError):
                    validate_units(self.original, [dict(unit, **change)])
            # Without the record the names hold this run's process number.
            with self.assertRaises(ValueError):
                self.compile({k: v for k, v in unit.items() if k not in ("source_path", "compiler_process")}, Path(folder))

    def test_table_of_a_class_in_the_unnamed_namespace(self):
        unit = dict(self.unit, source="AnimationAllocator.cpp", original_file="AnimationAllocator.cpp",
                    source_path="source/Character/AnimationAllocator.cpp", compiler_process=1964)
        table = ".gnu.linkonce.d._vt.Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool"
        section = dict(name=table, target_name=".data")
        self.assertEqual(target_section(section, unit), ".data")
        for name, owner in ((table, None), (table, self.unit), (table, dict(unit, compiler_process=1968)),
                            (table.replace("Allocator", "Loader"), unit),
                            (table + "_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa", unit)):
            with self.subTest(name=name), self.assertRaises(ValueError):
                target_section(dict(section, name=name), owner)

    def test_only_one_namespace_and_never_data(self):
        unit = dict(self.unit, source="AnimationAllocator.cpp", original_file="AnimationAllocator.cpp",
                    source_path="source/Character/AnimationAllocator.cpp", compiler_process=1964)
        name = "_GLOBAL_.N.source_Character_AnimationAllocator.cpp"
        self.assertEqual(record_process(unit, f"\tbl X{name}abcdaa4Pool\n"), f"\tbl X{name}QFaaaa4Pool\n")
        for text in ("\tblr\n", f"{name}abcdaa {name}bbcdaa\n", f'\t.ascii "{name}abcdaa"\n'):
            with self.subTest(text=text), self.assertRaises(ValueError):
                record_process(unit, text)


class DroppedDestructor(Compiled):
    """3.8.1 always writes an exit function for global objects. The original linker removed it and its list entry."""

    SOURCE = """
struct S { static S one; ~S(); };
S S::one;
void MathLLAngleInit() {}
"""
    EXIT = "_GLOBAL_.D." + EMPTY

    def exit_unit(self, **changes):
        unit = dict(self.unit, compiler_version="3.8.1", strip_unused=True, discarded_functions=[self.EXIT],
                    dropped_destructor=self.EXIT, **changes)
        del unit["commons"]
        return unit

    def compile(self, source, folder):
        """The compiler's real object. Its startup function has no owner here, so only the object is checked."""
        (folder / "exit.cpp").write_text(source)
        work = folder / "work"
        work.mkdir()
        flags = ["-O2", "-G0", "-fno-exceptions"]
        with self.assertRaises(ValueError):
            compile_unit(dict(self.exit_unit(), compiler_flags=flags, source=str(folder / "exit.cpp")),
                         self.original, self.tools, self.compilers, work)
        return work / "compiled.o"

    def without(self, path, *sections):
        copy_path = path.with_name("copy.o")
        subprocess.run([self.tools / "powerpc-eabi-objcopy", *(f"--remove-section={s}" for s in sections), path, copy_path],
                       check=True)
        return Elf32(copy_path.read_bytes())

    def test_entry_is_the_only_thing_dropped(self):
        with tempfile.TemporaryDirectory() as folder:
            path = self.compile(self.SOURCE, Path(folder))
            obj = Elf32(path.read_bytes())
            check_dropped_destructor(self.exit_unit(), obj)
            check_only_dropped(obj, self.without(path, ".dtors", ".rela.dtors"), [".dtors"])
            for sections in ((".ctors", ".rela.ctors", ".dtors", ".rela.dtors"), (".rela.text", ".dtors", ".rela.dtors"),
                             (".comment",)):
                with self.subTest(sections=sections), self.assertRaisesRegex(ValueError, "changed the object"):
                    check_only_dropped(obj, self.without(path, *sections), [".dtors"])
            other = dict(self.exit_unit(), dropped_destructor="_GLOBAL_.D.Other", discarded_functions=["_GLOBAL_.D.Other"])
            with self.assertRaisesRegex(ValueError, "differs from its declaration"):
                check_dropped_destructor(other, obj)

    def test_a_file_without_an_exit_function_or_with_another_user_is_rejected(self):
        user = f"""
void Exit() __asm__("{self.EXIT}");
void (*pointer)() = Exit;
"""
        for source, message in (("void MathLLAngleInit() {}\n", "Expected one destructor list entry"),
                                (self.SOURCE + user, "differs from its declaration")):
            with (self.subTest(message=message), tempfile.TemporaryDirectory() as folder,
                  self.assertRaisesRegex(ValueError, message)):
                check_dropped_destructor(self.exit_unit(), Elf32(self.compile(source, Path(folder)).read_bytes()))

    def test_declaration_must_name_a_discarded_exit_function(self):
        validate_units(self.original, [self.exit_unit()])
        for change in (dict(strip_unused=False), dict(discarded_functions=[]), dict(dropped_destructor=None),
                       dict(dropped_destructor=EMPTY2, discarded_functions=[EMPTY2])):
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_units(self.original, [dict(self.exit_unit(), **change)])


if __name__ == "__main__":
    unittest.main()
