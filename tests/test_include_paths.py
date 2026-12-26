"""Compiler commands must not depend on where the project lies."""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import project_build
from project_build import compile_unit, include_flags, section_file


class IncludePaths(unittest.TestCase):
    unit = dict(id="empty_output", source="", compiler_version="3.9.3", compiler_flags=["-O2"],
                include_dirs=["include/game", "include/newlib"])

    def test_flags_are_the_same_in_any_folder(self):
        flags = set()
        for root in ("/a", "/home/someone/a much longer folder/project"):
            with mock.patch.object(project_build, "ROOT", Path(root)):
                flags.add(tuple(include_flags(self.unit, Path(root) / "build/reconstruction/units/name")))
        self.assertEqual(flags, {("-I../../../../include/game", "-I../../../../include/newlib")})

    def test_sections_with_long_names_get_distinct_short_files(self):
        self.assertEqual(section_file(".rodata"), "rodata.bin")
        names = [f".gnu.linkonce.t.{'x' * 400}{end}" for end in "ab"]
        self.assertEqual(len({section_file(name) for name in names}), 2)
        self.assertTrue(all(len(section_file(name)) <= 200 for name in names))

    def test_success_without_code_is_an_error(self):
        """SN's tools can report success after writing only a file header."""
        def run(args, work, log, env):
            (work / "compiled.s").write_text('\t.file\t"x.TMP"\ngcc2_compiled.:\n\t.ident\t"GCC: (GNU) 2.95.3"\n')
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "source.cpp"
            source.write_text("int one() { return 1; }\n")
            work = Path(folder) / "work"
            work.mkdir()
            tool = Path(folder) / "tools"
            tool.mkdir()
            (tool / "ngcas.exe").touch()
            compilers = {name: (tool, tool / "wrapper") for name in ("ProDG/3.8.1", "ProDG/3.9.3")}
            with mock.patch.object(project_build, "run", run), self.assertRaisesRegex(RuntimeError, "wrote no code"):
                compile_unit(dict(self.unit, source=str(source)), None, tool, compilers, work)


if __name__ == "__main__":
    unittest.main()
