"""Exercise the verified menu handler destructors and their native table entries."""
import json
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / "config/GR8E69"
UNITS = ROOT / "build/reconstruction/units"


class MenuDestructors(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires original GR8E69 and optional Unicorn")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def test_destructor_dispatch(self):
        # Exercise the actual linkonce output with a stub at the base destructor.
        entries = json.loads((CONFIG / "project.json").read_text())["units"]
        tested = set()
        prefix = ".gnu.linkonce.t._._"
        for filename in entries:
            unit = json.loads((CONFIG / filename).read_text())
            if not unit["source"].startswith("src/frontend/handler"):
                continue
            tables = {s["name"][len(".gnu.linkonce.d._vt."):]: s for s in unit["sections"]
                      if s["name"].startswith(".gnu.linkonce.d._vt.")}
            for section in unit["sections"]:
                # A handler file emits each of its classes' destructors as a weak function beside the class's table.
                if not section["name"].startswith(prefix) or section["name"][len(prefix):] not in tables:
                    continue
                with self.subTest(unit=unit["id"], function=section["name"]):
                    candidate = UNITS / unit["id"]
                    if not (candidate / "compiled.elf").exists():
                        self.skipTest("Run reconstruct.py first")
                    name = "_._" + section["name"][len(prefix):]
                    function = next(f for f in unit["functions"] if f["name"] == name)
                    start = int(tables[section["name"][len(prefix):]]["address"], 16)
                    r = Run(candidate)
                    self.assertEqual(r.rd(start + 12), int(function["address"], 16))
                    self.assertEqual(r.rd(start + 8), 0)
                    base = ("_._18HandlerSplitScreen" if name == "_._20HandlerCoop4WaySplit"
                            else "_._14PackageHandler")
                    r.at(base, lambda: r.tracecall("base", r.rr(3), r.rr(4)))
                    for mode in (0, 2, 3):
                        r.trace.clear()
                        r.wr(0x10010000, start)
                        r.call(name, 0x10010000, mode)
                        self.assertEqual(r.trace, [("base", 0x10010000, mode)])
                    tested.add(name)
        self.assertGreaterEqual(len(tested), 38)
