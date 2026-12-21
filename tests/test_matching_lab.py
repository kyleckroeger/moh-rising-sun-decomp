"""Local suggestion and ranking tests without a compiler or original disc."""

import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import matching_lab as lab


def function(address, size, different):
    return dict(address=address, size=size, words=different, length_delta=0,
                differing_bytes=different, exact=different == 0)


class MatchingLabTests(unittest.TestCase):
    def test_word_diagnostics(self):
        self.assertEqual(lab.words(b"\x12\x34\x56\x78"), (0x12345678,))
        self.assertEqual(lab.distance((1, 2, 2), (1, 2, 2))["first"], None)
        self.assertEqual(lab.distance((1, 2, 2), (2, 1, 2))["kind"], "order")
        self.assertEqual(lab.distance((1, 2, 2), (1, 1, 2))["kind"], "operands")
        self.assertEqual(lab.distance((1, 2), (1, 1 << 26))["kind"], "instructions")
        self.assertEqual(lab.distance((1, 2), (1,)), {
            "kind": "length", "first": 4, "length_delta": -4, "words": 1
        })

    def test_reject_lost_neighbor_even_for_larger_gain(self):
        seed = dict(functions=[function(1, 4, 0), function(2, 120, 4)])
        self.assertFalse(lab.better({"error": "data differs"}, seed))
        self.assertFalse(lab.better(dict(functions=[function(1, 4, 0)]), seed))
        self.assertFalse(lab.better(dict(functions=[function(1, 4, 1), function(2, 120, 0)]), seed))
        self.assertTrue(lab.better(dict(functions=[function(1, 4, 0), function(2, 120, 1)]), seed))
        self.assertTrue(lab.better(dict(functions=[function(1, 4, 0), function(2, 120, 0)]), seed))

    def test_reviewable_candidates(self):
        text = "    Record entry;\n    Fill(entry);\n    value = entry.enabled;\n"
        [(label, candidate)] = lab.read_locals(text)
        self.assertIn("Record *entryView = &entry;", candidate)
        self.assertIn("Fill(entry);\n    value = entryView->enabled;", candidate)
        self.assertFalse(list(lab.read_locals(candidate)))
        expr = "    out->rate = (raw * scale - in->volume)\n        / time;"
        self.assertFalse(list(lab.float_operands(expr, [])))
        [(_, captured)] = lab.float_operands(expr, ["volume"])
        self.assertIn("float initialVolume = in->volume;", captured)
        self.assertIn("raw * scale - initialVolume", captured)

    def test_table_offset_and_paired_reads(self):
        code = ("    Cell *cell = ((Cell **)table)[1 + i];\n"
                "    Item *item = items.begin()[i];\n")
        edits = list(lab.pointer_entries(code))
        self.assertEqual(len(edits), 3)
        self.assertIn("Cell **cellEntry = (Cell **)table + i;", edits[-1][1])
        self.assertIn("Cell *cell = cellEntry[1];", edits[-1][1])
        self.assertIn("Item **itemEntry = &items.begin()[i];", edits[-1][1])
        self.assertIn("Item *item = *itemEntry;", edits[-1][1])

    def test_select_comparisons_excludes_linked_context(self):
        unit = dict(id="compare_demo", functions=[dict(name="one", address="0x10"),
                    dict(name="two", address="0x20")], comparison_functions=["one"])
        inventory = SimpleNamespace(units={"compare_demo": unit})
        with tempfile.TemporaryDirectory() as temp:
            addresses = Path(temp) / "set.json"
            lab.save(addresses, ["0x10"])
            self.assertEqual(lab.select(inventory, ["demo"], addresses), ["compare_demo"])
            lab.save(addresses, ["0x20"])
            with self.assertRaises(ValueError):
                lab.select(inventory, [], addresses)

    def test_same_opcode_is_only_a_search_hint(self):
        self.assertEqual(lab.grams([1] * 6), lab.grams([2] * 6))
        self.assertEqual(lab.distance([1] * 6, [2] * 6)["words"], 6)
        self.assertNotEqual(lab.grams([31 << 26] * 6), lab.grams([(31 << 26) + 2] * 6))

    def test_cached_result_bound_to_manifest_and_source(self):
        with tempfile.TemporaryDirectory() as temp:
            instance = lab.Lab.__new__(lab.Lab)
            instance.cache = Path(temp)
            instance.hits = 0
            unit = {"id": "mock", "compiler_flags": ["-O2"]}
            key = lab.digest([unit, "a"])
            self.assertNotEqual(key, lab.digest([unit, "b"]))
            self.assertNotEqual(key, lab.digest([dict(unit, compiler_flags=[]), "a"]))
            path = instance.cache / key[:2] / (key + ".json")
            lab.save(path, {"key": "different"})
            with self.assertRaises(ValueError):
                instance.evaluate(unit, "a")
            lab.save(path, {"key": key, "functions": []})
            self.assertEqual(instance.evaluate(unit, "a")["key"], key)
