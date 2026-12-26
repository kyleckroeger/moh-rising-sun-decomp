"""Native comparison safeguards. Original-dependent cases skip on public CI."""
import copy
import json
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from comparisons import inspect_comparison, load_comparisons, objdiff_scores, validate_inventory
from formats import Elf32
from project_build import validate_units, verify_unit


class CodeWarriorComparisons(unittest.TestCase):
    def test_vector_restore_requires_sda_and_exact_bytes(self):
        work = ROOT / "build/reconstruction/units/VMBase"
        if not (work / "compiled.elf").is_file():
            self.skipTest("Run reconstruct.py first")
        from audit import load_target
        _, original = load_target()
        unit = json.loads((ROOT / "config/GR8E69/VMBase.json").read_text())
        # Exercise the comparison verifier with the accepted CodeWarrior
        # function, then corrupt one instruction in a private copy.
        self.assertEqual(unit["compiler_family"], "GC")
        obj = Elf32((work / "compiled.o").read_bytes())
        data = bytearray((work / "compiled.elf").read_bytes())
        linked = Elf32(bytes(data))
        verify_unit(original, linked, unit)
        name = "__VMBASERestoreExceptionHandlers"
        unit["comparison_functions"] = [name]

        def restore_row(image):
            row, = [r for r in inspect_comparison(original, obj, image, unit) if r["name"] == name]
            return row

        row = restore_row(linked)
        self.assertEqual(row["status"], "exact_unlinked")
        self.assertEqual(row["differing_bytes"], 0)
        text = next(s for s in linked.sections if s["name"] == ".text")
        data[text["offset"] + int(row["address"], 16) - text["address"]] ^= 1
        damaged = Elf32(bytes(data))
        row = restore_row(damaged)
        self.assertEqual(row["status"], "partial")
        self.assertEqual((row["compiled_address"], row["compiled_size"]),
                         (row["address"], row["size"]))
        self.assertEqual(row["differing_bytes"], 1)
        with self.assertRaisesRegex(ValueError, "Compiled source bytes differ"):
            verify_unit(original, damaged, unit)
        with self.assertRaisesRegex(ValueError, "Small-data external dependencies"):
            inspect_comparison(original, obj, linked, dict(unit, sda_externals=["g_baseInitialized"]))

    def test_small_data_externals_must_be_declared(self):
        work = ROOT / "build/reconstruction/units/GXLight"
        if not (work / "compiled.elf").is_file():
            self.skipTest("Run reconstruct.py first")
        from audit import load_target
        _, original = load_target()
        unit = json.loads((ROOT / "config/GR8E69/GXLight.json").read_text())
        self.assertEqual(unit["sda_externals"], ["__GXData"])
        obj, linked = (Elf32((work / name).read_bytes()) for name in ("compiled.o", "compiled.elf"))
        unit["comparison_functions"] = [unit["functions"][0]["name"]]
        inspect_comparison(original, obj, linked, unit)
        with self.assertRaisesRegex(ValueError, "Small-data external dependencies"):
            inspect_comparison(original, obj, linked, dict(unit, sda_externals=[]))


class NativeComparisons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (ROOT / 'build/comparisons/report.json').exists():
            raise unittest.SkipTest('Run comparisons.py first')
        from audit import load_target
        _, cls.original = load_target()
        config = ROOT / 'config/GR8E69'
        cls.accepted = [json.loads((config/n).read_text())
                        for n in json.loads((config/'project.json').read_text())['units']]

        # Recreate the former dispatch comparison in memory, with only the
        # script wrapper measured and the rest of its file as context.
        dispatch = next(u for u in cls.accepted if u['id'] == 'script_bsbifunc')
        work = ROOT / 'build/reconstruction/units' / dispatch['id']
        cls.obj = Elf32((work / 'compiled.o').read_bytes())
        cls.linked_data = (work / 'compiled.elf').read_bytes()
        cls.unit = dict(dispatch, id='compare_script_sound_dispatch',
                        comparison_functions=['BIFunc_AEMSEvent__FPPiPv'],
                        context_units=['context_before', 'context_after'])
        # The wrapper is in the middle of the file, so the context is the code on each side of it.
        functions = dispatch['functions']
        cls.wrapper = next(i for i, f in enumerate(functions) if f['name'] == 'BIFunc_AEMSEvent__FPPiPv')
        text, *data = dispatch['sections']
        assert text['name'] == '.text'
        start = int(text['address'], 16)
        cls.wrapper_offset = int(functions[cls.wrapper]['address'], 16) - start
        after = cls.wrapper_offset + functions[cls.wrapper]['size']
        cls.context = [
            dict(dispatch, id='context_before', functions=functions[:cls.wrapper],
                 sections=[dict(text, size=cls.wrapper_offset), *data]),
            dict(dispatch, id='context_after', functions=functions[cls.wrapper + 1:],
                 sections=[dict(text, address=hex(start + after), size=text['size'] - after)])]

    def statuses(self, wrapper):
        expected = ['linked_context'] * len(self.unit['functions'])
        expected[self.wrapper] = wrapper
        return expected

    def test_registered_full_outputs_and_exact_context(self):
        units = load_comparisons(ROOT)
        validate_inventory(units, self.accepted)
        partials = {}
        for unit in units:
            validate_units(self.original, [unit])
            work = ROOT / 'build/comparisons' / unit['id']
            records = inspect_comparison(self.original, Elf32((work/'compiled.o').read_bytes()),
                                         Elf32((work/'compiled.elf').read_bytes()), unit)
            for row in records:
                if row['status'] == 'partial':
                    partials[row['name']] = (row['size'], row['differing_bytes'])
        self.assertEqual(partials, {})

        validate_inventory([self.unit], self.context)
        rows = inspect_comparison(self.original, self.obj, Elf32(self.linked_data), self.unit)
        self.assertEqual([r['status'] for r in rows], self.statuses('exact_unlinked'))
        self.assertEqual((rows[self.wrapper]['size'], rows[self.wrapper]['differing_bytes']), (540, 0))

    def test_hit_indicator_setup_order_is_part_of_the_match(self):
        unit = next(u for u in self.accepted if u['id'] == 'HeadsUpDisplay')
        work = ROOT / 'build/reconstruction/units' / unit['id']
        obj = Elf32((work / 'compiled.o').read_bytes())
        data = bytearray((work / 'compiled.elf').read_bytes())
        linked = Elf32(bytes(data))
        verify_unit(self.original, linked, unit)

        # Recreate the old three-word rotation in a private copy. Having
        # every instruction present once still fails the exact verifier.
        text = next(s for s in linked.sections if s['name'] == '.text')
        function = next(s for s in linked.symbols() if s['name'] == 'DrawHitStatus__15CHeadsUpDisplay')
        start = text['offset'] + function['address'] - text['address'] + 0x30
        data[start:start + 12] = data[start + 4:start + 12] + data[start:start + 4]
        rotated = Elf32(data)
        comparison = dict(unit, comparison_functions=['DrawHitStatus__15CHeadsUpDisplay'])
        rows = inspect_comparison(self.original, obj, rotated, comparison)
        row, = [r for r in rows if r['name'] == 'DrawHitStatus__15CHeadsUpDisplay']
        self.assertEqual((row['status'], row['differing_bytes']), ('partial', 10))
        self.assertEqual({r['status'] for r in rows if r is not row}, {'linked_context'})
        with self.assertRaisesRegex(ValueError, 'Compiled source bytes differ'):
            verify_unit(self.original, rotated, unit)

    def test_partial_unit_still_fails_exact_build_verification(self):
        data = bytearray(self.linked_data)
        text = next(s for s in Elf32(data).sections if s['name'] == '.text')
        data[text['offset'] + self.wrapper_offset] ^= 1
        damaged = Elf32(data)
        rows = inspect_comparison(self.original, self.obj, damaged, self.unit)
        self.assertEqual([r['status'] for r in rows], self.statuses('partial'))
        self.assertEqual(rows[self.wrapper]['differing_bytes'], 1)
        with self.assertRaisesRegex(ValueError, 'Compiled source bytes differ'):
            verify_unit(self.original, damaged, self.unit)

    def test_context_may_not_be_reclassified_as_new_source(self):
        unit = copy.deepcopy(self.unit)
        unit['comparison_functions'].append(unit['functions'][0]['name'])
        with self.assertRaisesRegex(ValueError, 'Overlapping'):
            validate_inventory([unit], self.context)

    def test_undeclared_shared_storage_is_rejected(self):
        unit = copy.deepcopy(self.unit)
        unit['context_units'] = []
        with self.assertRaisesRegex(ValueError, 'context'):
            validate_inventory([unit], self.context)

    def test_partial_does_not_allow_context_or_data_drift(self):
        for name, expected in (('.text', 'context differs'), ('.rodata', 'data must match')):
            with self.subTest(section=name):
                data = bytearray(self.linked_data)
                section = next(s for s in Elf32(data).sections if s['name'] == name)
                data[section['offset']] ^= 1
                with self.assertRaisesRegex(ValueError, expected):
                    inspect_comparison(self.original, self.obj, Elf32(data), self.unit)

    def test_unaccounted_linked_code_is_rejected(self):
        data = bytearray(self.linked_data)
        elf = Elf32(data)
        section = next(s for s in elf.sections if s['name'] == '.text')
        shoff = struct.unpack_from('>I', data, 32)[0]
        struct.pack_into('>I', data, shoff + section['index']*40 + 20, section['size']+4)
        with self.assertRaisesRegex(ValueError, 'Linked source sections differ'):
            verify_unit(self.original, Elf32(data), self.unit)
        with self.assertRaisesRegex(ValueError, 'Unaccounted linked'):
            inspect_comparison(self.original, self.obj, Elf32(data), self.unit)


class SharedComparisonPools(unittest.TestCase):
    def setUp(self):
        self.owner, self.user = [
            dict(id=name, category="reconstructed_game", original_file="player.cpp",
                 original_file_index=835, compiler_version="3.8.1", compiler_flags=["-O2"],
                 include_dirs=["include/game"], functions=[dict(name=name, address=address, size=4)],
                 sections=[dict(name=".text", address=address, size=4),
                           dict(name=".rodata.hand", address="0x2000", size=8, target_name=".rodata")],
                 comparison_functions=[name], context_units=[])
            for name, address in (("first", "0x1000"), ("second", "0x1004"))
        ]
        self.user["shared_rodata"] = {".rodata.hand": "first"}

    def test_only_function_bytes_are_counted_in_either_order(self):
        for pair in ([self.owner, self.user], [self.user, self.owner]):
            self.assertEqual(validate_inventory(pair, []), [(4096, 4100), (4100, 4104)])

    def test_declaration_scope_and_complete_owner_are_required(self):
        for change in (dict(shared_rodata={}), dict(shared_rodata={".rodata.hand": "missing"}),
                       dict(shared_rodata={".text": "first"}), dict(original_file_index=99),
                       dict(compiler_flags=["-O1"]), dict(include_dirs=[])):
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_inventory([self.owner, dict(self.user, **change)], [])
        for change in (dict(size=4), dict(address="0x2004"), dict(target_name=".data")):
            user = copy.deepcopy(self.user)
            user["sections"][1].update(change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_inventory([self.owner, user], [])

    def test_circular_sharing_and_code_overlap_are_rejected(self):
        self.owner["shared_rodata"] = {".rodata.hand": "second"}
        with self.assertRaises(ValueError):
            validate_inventory([self.owner, self.user], [])
        self.owner.pop("shared_rodata")
        self.user["sections"][0]["address"] = "0x1000"
        with self.assertRaisesRegex(ValueError, "overlap"):
            validate_inventory([self.owner, self.user], [])


class ScoreValidation(unittest.TestCase):
    def test_valid_target_weighted_measurement(self):
        data = {'left': {'symbols': [{'name': 'f', 'size': '4', 'match_percent': 75}]}}
        self.assertEqual(objdiff_scores(data, [{'name': 'f', 'size': 4}]), {'f': 75})
        with self.assertRaisesRegex(ValueError, 'size differs'):
            objdiff_scores(data, [{'name': 'f', 'size': 8}])

    def test_missing_duplicate_or_invalid_measurement_is_rejected(self):
        function = {'name': 'f', 'size': 4}
        for symbols in ([], [{'name':'f','size':'4','match_percent':101}],
                        [{'name':'f','size':'4','match_percent':float('nan')}],
                        [{'name':'f','size':'4','match_percent':90}]*2):
            with self.subTest(symbols=symbols), self.assertRaises(ValueError):
                objdiff_scores({'left': {'symbols': symbols}}, [function])


if __name__ == '__main__':
    unittest.main()
