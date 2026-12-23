"""Resolve exact context and partial tests without any game files or builds."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import test_explosion_grenade as ppc


class NativeSelection(unittest.TestCase):
    def test_comparison_can_share_its_name_with_linked_context(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            linked = root / "config/GR8E69/menu.json"
            partial = linked.parent / "comparisons/menu.json"
            partial.parent.mkdir(parents=True)
            comparisons = root / "build/comparisons"
            exact = root / "build/reconstruction/units/menu"
            with patch.object(ppc, "ROOT", root), patch.object(ppc, "BASE", comparisons):
                partial.touch()
                self.assertEqual(ppc.built_unit("menu"), comparisons / "compare_menu")
                linked.touch()
                self.assertEqual(ppc.unit_manifest("menu"), linked)
                self.assertEqual(ppc.built_unit("menu"), exact)
                self.assertEqual(ppc.unit_manifest("compare_menu"), partial)
                self.assertEqual(ppc.built_unit("compare_menu"), comparisons / "compare_menu")
                # Once the entire unit is promoted, old comparison callers follow it.
                partial.unlink()
                self.assertEqual(ppc.unit_manifest("compare_menu"), linked)
                self.assertEqual(ppc.built_unit("compare_menu"), exact)
