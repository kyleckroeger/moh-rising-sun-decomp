"""Ownership, provenance and PowerPC probes for the GCC register helpers."""
import copy
import hashlib
import json
import os
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run
from formats import Elf32
from libgcc_gpr import shared_gpr_entries
from project_build import progress, validate_object, verify_unit


CONFIG = ROOT / "config/GR8E69"
UNIT = json.loads((CONFIG / "libgcc_gpr.json").read_text())
NATIVE = ROOT / "build/reconstruction/units/libgcc_gpr"


def normalize(source):
    return "\n".join(line.rstrip() for line in source.splitlines()).rstrip() + "\n"


class RegisterEntryRules(unittest.TestCase):
    def test_only_outer_entries_own_storage(self):
        entries = shared_gpr_entries(UNIT)
        self.assertEqual(len(entries), 34)
        self.assertEqual([f["size"] for f in UNIT["functions"]], [76, 76])
        for owner in UNIT["functions"]:
            start = int(owner["address"], 16)
            ends = [a + size for _, a, size, _ in entries if start < a < start + 76]
            self.assertEqual(ends, [start + 76] * 17)

    def test_missing_duplicate_and_moved_entries_fail(self):
        for mutation in ("missing", "duplicate", "moved", "wrong family", "owner", "extra credit"):
            with self.subTest(mutation=mutation):
                unit = copy.deepcopy(UNIT)
                entries = unit["gpr_entries"]
                if mutation == "missing":
                    entries.pop()
                elif mutation == "duplicate":
                    entries[1] = entries[0]
                elif mutation == "moved":
                    entries[0]["address"] = entries[1]["address"]
                elif mutation == "wrong family":
                    entries[0]["name"] = "_restgpr_15"
                elif mutation == "owner":
                    unit["functions"][1]["size"] -= 4
                else:
                    unit["functions"].append(entries[0])
                with self.assertRaises(ValueError):
                    shared_gpr_entries(unit)

    def test_complete_upstream_families(self):
        records = json.loads((CONFIG / "libgcc-source.json").read_text())
        digests = {"eabi-gpr.S": "2d4e54f1fc9268b156515cd09d16ff8b9518e338575936bf1ed1a6ddc9899f16",
                   "ppc-asm.h": "b8b296acbda115437fb3e1ac733c824f1a07aec9769c4dea16dd4e63b552f9f4"}
        for name, digest in digests.items():
            path = "src/libgcc/" + name
            item, = (f for f in records["files"] if f["path"] == path)
            local = (ROOT / path).read_bytes()
            self.assertEqual(hashlib.sha256(local).hexdigest(), digest)
            if not os.environ.get("GCC2952_ROOT"):
                continue
            relative = item["url"].split("/releases/gcc-2.95.2/")[1]
            data = (Path(os.environ["GCC2952_ROOT"]) / relative).read_bytes()
            self.assertEqual(hashlib.sha256(data).hexdigest(), item["sha256"])
            source = data.decode()
            if name == "eabi-gpr.S":
                result = source[:source.index("/* Do any initializations")]
                result += source[source.index("\t.file"):source.index('\n\t .section ".got2"')]
                for action in ("saving", "restoring"):
                    start = source.index(f"/* Routines for {action} integer registers")
                    end = source.index("/* Routines for restoring floating point registers", start)
                    result += source[start:end]
                source = result
                local = local.split(b"\n", 1)[1]  # Local selection notice.
            self.assertEqual(normalize(source).encode(), local)


@unittest.skipUnless((NATIVE / "compiled.elf").is_file(), "Build libgcc_gpr first")
class NativeRegisterEntries(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = ppc.load_target()

    def test_verified_union_and_symbol_coverage(self):
        project = json.loads((CONFIG / "project.json").read_text())
        result = progress(self.original, [UNIT], project)
        self.assertEqual((result["matching_code_bytes"], result["matching_functions"]), (152, 2))
        obj = Elf32((NATIVE / "compiled.o").read_bytes())
        linked = Elf32((NATIVE / "compiled.elf").read_bytes())
        validate_object(obj, UNIT)
        blob, = verify_unit(self.original, linked, UNIT)
        self.assertEqual((blob["address"], blob["size"]), (0x8026D1A8, 152))
        for image in (obj, linked):
            # Keep every instruction and outer symbol intact.
            symbols = list(image.symbols())
            inner, = (s for s in symbols if s["name"] == "_restgpr_23")
            inner["size"] -= 4
            image.symbols = lambda symbols=symbols: iter(symbols)
        with self.assertRaisesRegex(ValueError, "register entry symbols"):
            validate_object(obj, UNIT)
        with self.assertRaisesRegex(ValueError, "functions differ"):
            verify_unit(self.original, linked, UNIT)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class EABIGPRTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def test_all_register_entry_points_preserve_bounds(self):
        native = NATIVE
        if not (native / "compiled.elf").is_file():
            self.skipTest("Build libgcc_gpr first")
        base = 0x10020100
        for image in (None, native):
            r = Run(image)
            for action in ("save", "rest"):
                for first in range(14, 32):
                    name = f"_{action}gpr_{first}"
                    with self.subTest(name=name, native=image is not None):
                        r.rw(11, base)
                        for i in range(13, 33):
                            r.wr(base + (i - 32) * 4, 0xABA00000 + i)
                            if i < 32:
                                r.rw(i, 0xCD300000 + i)
                        r.call(name)
                        self.assertEqual(r.rr(11), base)
                        for i in range(13, 33):
                            active = first <= i < 32
                            stored = 0xCD300000 if active and action == "save" else 0xABA00000
                            self.assertEqual(r.rd(base + (i - 32) * 4), stored + i)
                            if i < 32:
                                loaded = 0xABA00000 if active and action == "rest" else 0xCD300000
                                self.assertEqual(r.rr(i), loaded + i)
