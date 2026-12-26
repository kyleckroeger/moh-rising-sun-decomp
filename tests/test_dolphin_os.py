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
        for r in self.runs("OS"):
            r.at("OSReport", lambda: r.tracecall("report", r.rr(3), r.text(r.rr(3)), r.rr(4)))
            r.cstring(0x10002340, "library identifier")
            r.call("OSRegisterVersion", 0x10002340)
            self.assertEqual(r.trace, [("report", 0x8045168C, "%s\n", 0x10002340)])

    def test_install_fpu_handler_before_clearing_context(self):
        for r in self.runs("OSContext"):
            r.wr(0x800000D8, 0x10001040)
            r.at("__OSSetExceptionHandler",
                 lambda: r.tracecall("install", r.rr(3), r.rr(4), r.rd(0x800000D8)))
            r.at("DBPrintf", lambda: r.tracecall("report", r.rr(3), r.text(r.rr(3)), r.rd(0x800000D8)))
            r.call("__OSContextInit")
            self.assertEqual(r.trace, [
                ("install", 7, ppc.symbols["OSSwitchFPUContext"]["address"], 0x10001040),
                ("report", 0x802DEAF4, "FPU-unavailable handler installed\n", 0),
            ])


FRAGMENT = """#include <dolphin/os.h>
%s
"""


def fragment(config, whole, name, section, size, source, externals, private=()):
    """One function of a whole SDK file and its only string, as a separately built fragment."""
    import json

    unit = json.loads((config / f"{whole}.json").read_text())
    function, = [f for f in unit["functions"] if f["name"] == name]
    text, data = [next(s for s in unit["sections"] if s["name"] == n) for n in (".text", section)]
    literal = int(data["address"], 16) + data["size"] - size
    # In the whole file, the assembly functions above stop the compiler's peephole pass.
    unit.update(id=name, compiler_flags=unit["compiler_flags"] + ["-opt", "nopeep"],
                functions=[function], sda_externals=[], discarded_functions=[],
                discarded_local_functions=[], undefined_in_discarded_code=[],
                externals=dict(externals), local_externals=list(private), sdk_string_fragment=section,
                sections=[dict(text, address=function["address"], size=function["size"]),
                          dict(data, address=f"0x{literal:08x}", size=size)])
    return unit, FRAGMENT % source


class SDKStringPlacement(unittest.TestCase):
    """The build can place a lone literal of a split SDK file. No accepted unit needs it now that
    OS.c and OSContext.c are whole, so these fragments are cut from the two files here."""

    @classmethod
    def setUpClass(cls):
        import json
        try:
            _, cls.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        cls.config = ppc.ROOT / "config/GR8E69"
        address = {s["name"]: f'0x{s["address"]:08x}' for s in cls.original.symbols() if s["section"]}

        def externals(*names):
            return {name: address[name] for name in names}

        cls.sources = {}
        cls.units = []
        for args in (
            ("OS", "OSRegisterVersion", ".sdata", 4,
             'void OSRegisterVersion(const char* id) { OSReport("%s\\n", id); }', externals("OSReport")),
            ("OSContext", "__OSContextInit", ".data", 35,
             """__OSExceptionHandler __OSSetExceptionHandler(__OSException, __OSExceptionHandler);
extern void OSSwitchFPUContext(__OSException, OSContext*);
extern void DBPrintf(char*, ...);
volatile OSContext* __OSFPUContext AT_ADDRESS(OS_BASE_CACHED | 0x00D8);
void __OSContextInit(void) {
    __OSSetExceptionHandler(__OS_EXCEPTION_FLOATING_POINT, OSSwitchFPUContext);
    __OSFPUContext = NULL;
    DBPrintf("FPU-unavailable handler installed\\n");
}""", externals("OSSwitchFPUContext", "__OSSetExceptionHandler", "DBPrintf"), ("OSSwitchFPUContext",)),
        ):
            unit, source = fragment(cls.config, *args)
            cls.sources[unit["id"]] = source
            cls.units.append(unit)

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
        import tempfile
        from project_build import compile_unit, verify_unit
        from sdk_build import fragment_contents
        from setup import ROOT, setup
        from setup_compiler import setup_compiler

        if not (ROOT / "build/compiler/GC").is_dir():
            self.skipTest("Run setup_compiler.py first")
        compilers = {f"{family}/{version}": setup_compiler(version, family)
                     for family, version in (("ProDG", "3.8.1"), ("GC", "1.2.5n"))}
        scratch = tempfile.TemporaryDirectory(dir=ROOT / "build")
        self.addCleanup(scratch.cleanup)
        for unit in self.units:
            path = Path(scratch.name) / unit["id"]
            path.mkdir()
            source = Path(scratch.name) / (unit["id"] + ".c")
            source.write_text(self.sources[unit["id"]])
            with self.subTest(unit=unit["id"]):
                built = dict(unit, source=str(source))
                compile_unit(built, self.original, setup(), compilers, path)
                verify_unit(self.original, ppc.Elf32((path / "compiled.elf").read_bytes()), built)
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
