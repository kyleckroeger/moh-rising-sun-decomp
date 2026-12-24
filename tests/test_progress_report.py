"""Public reporting safeguards run without the original game or compilers."""
import copy
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from code_map import sn_layout_groups
from comparisons import comparison_compilers, load_comparisons
from progress_report import export, fingerprints
from sdk_build import compile_sdk


class PublicProgress(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.config = self.root / "config/GR8E69"
        self.config.mkdir(parents=True)
        (self.root / "src").mkdir()
        (self.root / "src/example.c").write_text("int example(void) { return 1; }\n")
        self.manifest = {"id": "example", "source": "src/example.c",
                         "category": "reconstructed_game",
                         "functions": [{"name": "example", "address": "0x80001000", "size": 8}]}
        self.write("example.json", self.manifest)
        self.write("project.json", {"units": ["example.json"],
                                   "progress": {"executable_section_bytes": 100, "executable_sections": {".text": 100}}})
        self.write("baseline.json", {"sections": {".text": "0x80001000"}})
        self.write("comparisons.json", {"schema_version": 1, "units": []})
        (self.root / "tools").mkdir()
        self.tool_hash = "a" * 64
        (self.root / "tools/toolchain.json").write_text(json.dumps({"objdiff": {
            "version": "test", "platforms": {"test": {"sha256": self.tool_hash}}}}))
        self.snapshot = {"schema_version": 4, "verification": "local-complete-image-match",
                         "input_sha256": fingerprints(self.root),
                         "units": [{"id": "example", "category": "reconstructed_game",
                                    "functions": 1, "code_bytes": 8}],
                         "progress": {"matching_code_bytes": 8, "total_executable_code_bytes": 100,
                                      "executable_section_bytes": 100, "noncode_bytes": 0,
                                      "matching_functions": 1, "percent": 8,
                                      "categories": {"reconstructed_game": 8, "restored_library": 0}},
                         "code_map": {"schema_version": 1,
                                      "sections": [{"name": ".text", "address": "0x80001000", "size": 100}],
                                      "units": [{"name": "Unknown file/example", "ranges": [
                                          {"kind": "function", "name": "unfinished", "address": "0x80001008", "size": 92}]}]}}

        self.snapshot["original_elf_sha256"] = "b" * 64
        self.snapshot["comparisons"] = {"schema_version": 1,
            "original_elf_sha256": self.snapshot["original_elf_sha256"],
            "input_sha256": fingerprints(self.root), "objdiff_version": "test",
            "objdiff_sha256": self.tool_hash, "compiler_executables": {}, "units": []}

    def refresh(self):
        self.snapshot["input_sha256"] = fingerprints(self.root)
        self.snapshot["comparisons"]["input_sha256"] = fingerprints(self.root)

    def add_comparison(self, exact=False):
        f = {"name": "unfinished", "address": "0x80001008", "size": 92, "binding": 1}
        self.write("comparisons.json", {"schema_version": 1, "units": ["partial.json"]})
        self.partial = {"id": "partial", "source": "src/example.c", "category": "reconstructed_game",
                        "profile_from": "example.json", "evidence": "test", "context_units": [],
                        "sections": [{"name": ".text", "address": f["address"], "size": 92}],
                        "functions": [f], "comparison_functions": ["unfinished"]}
        self.write("partial.json", self.partial)
        self.result = dict(f, compiled_address=f["address"], compiled_size=92,
                           target_sha256="a"*64, compiled_sha256=("a" if exact else "c")*64,
                           differing_bytes=0 if exact else 8,
                           status="exact_unlinked" if exact else "partial",
                           objdiff_percent=100 if exact else 90, fuzzy_match_percent=100 if exact else 90)
        self.snapshot["comparisons"]["units"] = [{"id": "partial", "functions": [self.result],
            **{k: "d"*64 for k in ("object_sha256", "linked_sha256", "target_object_sha256", "diff_object_sha256", "diff_sha256")}}]
        self.refresh()

    def write(self, name, value):
        (self.config / name).write_text(json.dumps(value))

    def test_verified_assembly_is_section_coverage_only(self):
        config = Path(__file__).resolve().parents[1] / "config/GR8E69"
        files = ["eagl_skin_upload.json", "eagl_skin_matrices.json"]
        total = 0x801ebc98 - 0x801eb800
        self.write("project.json", {"units": files, "progress": {
            "executable_section_bytes": total, "executable_sections": {".text": total}}})
        self.write("baseline.json", {"sections": {".text": "0x801eb800"}})
        snapshot = self.snapshot
        snapshot["units"] = []
        for filename in files:
            unit = json.loads((config / filename).read_text())
            self.write(filename, unit)
            snapshot["units"].append(dict(id=unit["id"], functions=0,
                                          category="reconstructed_game", code_bytes=unit["sections"][0]["size"]))
        snapshot["progress"] = dict(matching_code_bytes=900, total_executable_code_bytes=total,
                                    executable_section_bytes=total, noncode_bytes=0, percent=100 * 900 / total,
                                    matching_functions=0, unsized_assembly_bytes=900,
                                    categories={"reconstructed_game": 900, "restored_library": 0})
        snapshot["code_map"] = {"schema_version": 1,
            "sections": [{"name": ".text", "address": "0x801eb800", "size": total}],
            "units": [{"name": "other", "ranges": [
                {"name": "other", "kind": "unidentified", "address": "0x801eb8d8", "size": total - 900}]}]}
        self.refresh()
        report = export(snapshot, self.root)
        self.assertEqual(report["measures"]["complete_code"], "900")
        self.assertEqual(report["measures"]["matched_code"], "900")
        self.assertEqual(report["measures"]["total_code"], str(total))
        for item, length in zip(report["units"], (216, 684)):
            self.assertFalse(item["functions"])
            self.assertTrue(item["metadata"]["complete"])
            self.assertEqual(item["sections"][0]["size"], str(length))
        for key, value in (("matching_functions", 2), ("unsized_assembly_bytes", 899), ("unsized_c_bytes", 244)):
            changed = copy.deepcopy(snapshot)
            changed["progress"][key] = value
            with self.assertRaises(ValueError):
                export(changed, self.root)
        unit["assembly_entry"]["size"] = 684
        self.write(files[-1], unit)
        self.refresh()
        with self.assertRaisesRegex(ValueError, "assembly manifest"):
            export(snapshot, self.root)

    def test_unknown_context_stays_in_the_code_denominator(self):
        report = export(self.snapshot, self.root)
        self.assertEqual(report["version"], 2)
        self.assertEqual(report["measures"]["matched_code_percent"], 8)
        self.assertEqual(sum(int(u["measures"]["total_code"]) for u in report["units"]), 100)
        self.assertEqual(report["units"][-1]["measures"]["matched_code"], "0")
        self.assertNotIn("total_functions", report["measures"])
        self.assertNotIn(str(self.root), json.dumps(report))

    def test_partial_score_does_not_earn_exact_or_linked_credit(self):
        self.add_comparison()
        report = export(self.snapshot, self.root)
        self.assertEqual(report["measures"]["matched_code"], "8")
        self.assertEqual(report["measures"]["complete_code"], "8")
        self.assertAlmostEqual(report["measures"]["fuzzy_match_percent"], 90.8)
        self.assertEqual(sum(int(u["measures"]["total_code"]) for u in report["units"]), 100)
        self.assertFalse(report["units"][-1]["metadata"]["complete"])

    def test_exact_unlinked_credit_is_separate(self):
        self.add_comparison(exact=True)
        report = export(self.snapshot, self.root)
        self.assertEqual(report["measures"]["matched_code"], "100")
        self.assertEqual(report["measures"]["complete_code"], "8")
        self.assertEqual(report["measures"]["fuzzy_match_percent"], 100)

    def test_promotion_moves_credit_to_linked_without_double_counting(self):
        self.add_comparison(exact=True)
        self.write("promoted.json", {"id": "promoted", "source": "src/example.c",
                                   "category": "reconstructed_game", "functions": self.partial["functions"]})
        self.write("project.json", {"units": ["example.json", "promoted.json"],
                                   "progress": {"executable_section_bytes": 100, "executable_sections": {".text": 100}}})
        self.write("comparisons.json", {"schema_version": 1, "units": []})
        self.snapshot["comparisons"]["units"] = []
        self.snapshot["units"].append({"id": "promoted", "category": "reconstructed_game",
                                       "functions": 1, "code_bytes": 92})
        self.snapshot["progress"].update(matching_code_bytes=100, matching_functions=2, percent=100,
                                         categories={"reconstructed_game": 100, "restored_library": 0})
        self.snapshot["code_map"]["units"] = []
        self.refresh()
        report = export(self.snapshot, self.root)
        self.assertEqual(report["measures"]["matched_code"], "100")
        self.assertEqual(report["measures"]["complete_code"], "100")
        self.assertEqual(sum(int(u["measures"]["total_code"]) for u in report["units"]), 100)

    def test_false_exact_and_nonfinite_scores_are_rejected(self):
        for change in ({"status": "exact_unlinked"}, {"objdiff_percent": float("nan")},
                       {"fuzzy_match_percent": 100}, {"differing_bytes": -1}, {"differing_bytes": 0}):
            with self.subTest(change=change):
                self.add_comparison()
                self.result.update(change)
                with self.assertRaisesRegex(ValueError, "measurement"):
                    export(self.snapshot, self.root)

    def test_objdiff_100_is_capped_when_bytes_differ(self):
        self.add_comparison()
        self.result.update(objdiff_percent=100, fuzzy_match_percent=99.99)
        self.assertLess(export(self.snapshot, self.root)["measures"]["fuzzy_match_percent"], 100)

    def test_comparison_must_cover_the_complete_mapped_function(self):
        self.add_comparison()
        self.partial["functions"][0]["size"] = 88
        self.result["size"] = 88
        self.write("partial.json", self.partial)
        self.refresh()
        with self.assertRaisesRegex(ValueError, "complete mapped"):
            export(self.snapshot, self.root)

    def test_comparisons_cannot_double_count_linked_code(self):
        self.add_comparison()
        self.partial["functions"][0]["address"] = "0x80001000"
        self.write("partial.json", self.partial)
        self.refresh()
        with self.assertRaisesRegex(ValueError, "Overlapping"):
            export(self.snapshot, self.root)

    def test_codewarrior_comparison_reuses_profile_and_linker(self):
        self.add_comparison()
        self.manifest.update(compiler_family="GC", compiler_version="2.6",
                             compiler_flags=["-O4,p"], include_dirs=[])
        self.write("example.json", self.manifest)
        units = load_comparisons(self.root)
        self.assertEqual(comparison_compilers(units), {("GC", "2.6"), ("ProDG", "3.8.1")})
        calls = []
        for compare in (False, True):
            compile_sdk(units[0], Path("compiler"), "runner", self.root,
                        lambda *args: calls.append(list(args)), comparison=compare)
        self.assertIn("-O4,p", calls[0])
        self.assertNotIn("-DDECOMP_COMPARE", calls[0])
        calls[1].remove("-DDECOMP_COMPARE")
        self.assertEqual(*calls)
        self.partial["compiler_family"] = "GC"
        self.write("partial.json", self.partial)
        with self.assertRaisesRegex(ValueError, "reuse"):
            load_comparisons(self.root)

    def test_unknown_comparison_compiler_is_rejected(self):
        self.add_comparison()
        self.manifest["compiler_family"] = "unknown"
        self.write("example.json", self.manifest)
        with self.assertRaisesRegex(ValueError, "compiler family"):
            load_comparisons(self.root)

    def test_comparison_cannot_select_private_compiler_flags(self):
        self.add_comparison()
        self.partial["compiler_flags"] = ["-O3"]
        self.write("partial.json", self.partial)
        self.refresh()
        with self.assertRaisesRegex(ValueError, "reuse"):
            export(self.snapshot, self.root)

    def test_stale_comparison_receipt_is_rejected(self):
        self.add_comparison()
        self.snapshot["comparisons"]["input_sha256"] = {}
        with self.assertRaisesRegex(ValueError, "Stale"):
            export(self.snapshot, self.root)

    def test_missing_or_duplicate_comparison_receipt_is_rejected(self):
        self.add_comparison()
        for records in ([], self.snapshot["comparisons"]["units"] * 2):
            self.snapshot["comparisons"]["units"] = records
            with self.assertRaisesRegex(ValueError, "inventory"):
                export(self.snapshot, self.root)

    def test_changed_source_is_stale(self):
        (self.root / "src/example.c").write_text("changed\n")
        with self.assertRaisesRegex(ValueError, "Stale"):
            export(self.snapshot, self.root)

    def test_added_source_is_stale(self):
        (self.root / "src/extra.c").write_text("new\n")
        with self.assertRaisesRegex(ValueError, "Stale"):
            export(self.snapshot, self.root)

    def test_removed_source_is_stale(self):
        (self.root / "src/example.c").unlink()
        with self.assertRaisesRegex(ValueError, "Stale"):
            export(self.snapshot, self.root)

    def test_inflated_snapshot_total_is_rejected(self):
        self.snapshot["progress"]["matching_code_bytes"] += 1
        with self.assertRaisesRegex(ValueError, "totals"):
            export(self.snapshot, self.root)

    def test_overlapping_functions_are_rejected(self):
        self.manifest["functions"].append(copy.deepcopy(self.manifest["functions"][0]))
        self.write("example.json", self.manifest)
        self.snapshot["input_sha256"] = fingerprints(self.root)
        self.snapshot["units"][0].update(functions=2, code_bytes=16)
        with self.assertRaisesRegex(ValueError, "Overlapping"):
            export(self.snapshot, self.root)

    def test_duplicate_units_are_rejected(self):
        self.snapshot["units"].append(copy.deepcopy(self.snapshot["units"][0]))
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            export(self.snapshot, self.root)

    def test_map_cannot_double_count_matched_source(self):
        item = self.snapshot["code_map"]["units"][0]["ranges"][0]
        item.update(address="0x80001000", size=100)
        with self.assertRaisesRegex(ValueError, "coverage"):
            export(self.snapshot, self.root)

    def test_missing_map_bytes_are_rejected(self):
        self.snapshot["code_map"]["units"][0]["ranges"][0]["size"] -= 4
        with self.assertRaisesRegex(ValueError, "coverage"):
            export(self.snapshot, self.root)

    def test_map_cannot_move_the_original_section(self):
        self.snapshot["code_map"]["sections"][0]["address"] = "0x80002000"
        with self.assertRaisesRegex(ValueError, "pinned"):
            export(self.snapshot, self.root)

    def test_one_unknown_instruction_prevents_full_credit(self):
        self.manifest["functions"][0]["size"] = 96
        self.write("example.json", self.manifest)
        self.snapshot["units"][0]["code_bytes"] = 96
        self.snapshot["progress"].update(matching_code_bytes=96, percent=96,
                                         categories={"reconstructed_game": 96, "restored_library": 0})
        gap = self.snapshot["code_map"]["units"][0]["ranges"][0]
        gap.update(kind="unidentified", name="padding", address="0x80001060", size=4)
        self.refresh()
        measures = export(self.snapshot, self.root)["measures"]
        for metric in ("matched_code_percent", "complete_code_percent", "fuzzy_match_percent"):
            self.assertEqual(measures[metric], 96)
        self.snapshot["progress"].update(noncode_bytes=4, total_executable_code_bytes=96, percent=100)
        with self.assertRaisesRegex(ValueError, "totals"):
            export(self.snapshot, self.root)

    def startup_snapshot(self):
        config = Path(__file__).resolve().parents[1] / "config/GR8E69"
        self.write("sn_startup.json", json.loads((config / "sn_startup.json").read_text()))
        self.write("project.json", {"units": ["sn_startup.json"], "progress": {
            "executable_section_bytes": 908, "executable_sections": {".init": 908}}})
        self.write("baseline.json", {"sections": {".init": "0x80035300"}})
        snapshot = self.snapshot
        snapshot["units"] = [dict(id="sn_startup", functions=0, category="restored_library", code_bytes=860)]
        snapshot["progress"] = dict(matching_code_bytes=860, total_executable_code_bytes=896,
                                    executable_section_bytes=908, noncode_bytes=12, percent=100 * 860 / 896,
                                    matching_functions=0, unsized_assembly_bytes=860,
                                    categories={"reconstructed_game": 0, "restored_library": 860})
        name = "Embedded constants/.init"
        constants = sn_layout_groups({"sn_startup"})[name]
        snapshot["code_map"] = {"schema_version": 1,
            "sections": [{"name": ".init", "address": "0x80035300", "size": 908}],
            "units": [{"name": name, "ranges": constants}, {"name": "other", "ranges": [
                {"name": "__init_hardware", "kind": "function", "address": "0x80035668", "size": 36}]}]}
        self.refresh()
        return snapshot

    def test_sn_layout_bytes_are_separate_from_original_context_and_code(self):
        snapshot = self.startup_snapshot()
        report = export(snapshot, self.root)
        categories = {c["id"]: c["measures"] for c in report["categories"]}
        self.assertNotIn("noncode", categories)
        self.assertEqual(report["measures"]["total_code"], "896")
        self.assertEqual(sum(int(c["total_code"]) for c in categories.values()), 896)
        self.assertEqual(sum(int(u["measures"]["total_code"]) for u in report["units"]), 896)
        self.assertEqual(categories["unreconstructed"]["total_code"], "36")
        self.assertEqual(report["measures"]["matched_code"], "860")
        self.assertEqual(report["measures"]["complete_code"], "860")
        for metric in ("matched_code_percent", "complete_code_percent", "fuzzy_match_percent"):
            self.assertAlmostEqual(report["measures"][metric], 100 * 860 / 896)
        snapshot["code_map"]["units"][0]["ranges"][0]["kind"] = "function"
        with self.assertRaisesRegex(ValueError, "reviewed layout"):
            export(snapshot, self.root)

    def test_fully_linked_startup_keeps_constants_in_inventory_only(self):
        snapshot = self.startup_snapshot()
        hardware = snapshot["code_map"]["units"].pop()["ranges"][0]
        self.write("example.json", dict(self.manifest, functions=[hardware], category="restored_library"))
        project = json.loads((self.config / "project.json").read_text())
        project["units"].append("example.json")
        self.write("project.json", project)
        snapshot["units"].append(dict(id="example", functions=1, category="restored_library", code_bytes=36))
        snapshot["progress"].update(matching_code_bytes=896, matching_functions=1, percent=100,
                                    categories={"reconstructed_game": 0, "restored_library": 896})
        self.refresh()
        report = export(snapshot, self.root)
        self.assertEqual(len(report["units"]), 2)
        self.assertEqual(snapshot["code_map"]["units"][0]["ranges"][0]["size"], 12)
        for metric in ("total_code", "matched_code", "complete_code"):
            self.assertEqual(report["measures"][metric], "896")
        for metric in ("matched_code_percent", "complete_code_percent", "fuzzy_match_percent"):
            self.assertEqual(report["measures"][metric], 100)

    def test_layout_group_requires_its_reviewed_owners(self):
        self.snapshot["code_map"]["units"][0]["name"] = "Linker alignment/.text"
        with self.assertRaisesRegex(ValueError, "reviewed layout"):
            export(self.snapshot, self.root)

    def test_unidentified_bytes_are_not_reported_as_functions(self):
        self.snapshot["code_map"]["units"][0]["ranges"][0]["kind"] = "unidentified"
        unit = export(self.snapshot, self.root)["units"][-1]
        self.assertFalse(unit["functions"])
        self.assertEqual(unit["sections"][0]["size"], "92")
        self.assertEqual(unit["measures"]["matched_code"], "0")


if __name__ == "__main__":
    unittest.main()
