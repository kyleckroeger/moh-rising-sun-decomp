"""Isolated PowerPC checks of movie event dispatch and package queries.

The hash, playback, card scan and queue callbacks are stubbed. Tests require
the pinned original, native source units and optional Unicorn.
"""
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import BUTTON, CORE, ENG, OBJ, PKG, addr, common, hash_name
from test_shortlist_partials import Run

EXACT = Path(__file__).resolve().parents[1] / "build/reconstruction/units"


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class MovieAndQueryEvents(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def machines(self, unit):
        path = EXACT / unit
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        return Run(), Run(path)

    def play(self, r, event):
        common(r)
        r.hooks.pop(addr("HandleMovieEvent__14PackageHandlerUiP8FEObject"))
        r.trace.clear()
        r.at(
            "PlayMovie__12ShellManager10EMovieTypeib",
            lambda: r.tracecall("movie", r.rr(3), r.rr(4), r.rr(5), r.rr(6)),
        )
        r.at(
            "PlayMovie__12ShellManagerP16_ShellMoviePathsb",
            lambda: r.tracecall("credits", r.rr(3), r.rr(4), r.rr(5)),
        )
        self.assertEqual(
            r.call("HandleMovieEvent__14PackageHandlerUiP8FEObject", OBJ, hash_name(event), BUTTON),
            0,
        )
        return list(r.trace)

    def test_movies(self):
        shell = addr("g_Shell")
        original, native = self.machines("frontend_packageHandlerMovies")
        cases = {
            "Play Demo Movie": [],
            "Play Credits Movie": [("credits", shell, shell + 0x3B08, 1)],
            "Unknown event": [],
        }
        for level in range(1, 11):
            for kind, label in enumerate(["Historical", "Veteran", "Anim", "Letter"]):
                cases[f"Play L{level} {label}"] = [("movie", shell, kind, level, 1)]
        for event, expected in cases.items():
            with self.subTest(event=event):
                trace = self.play(original, event)
                self.assertEqual(trace, self.play(native, event))
                self.assertEqual([x for x in trace if x[0] != "hash"], expected)

    def query(self, r, event, found):
        common(r)
        r.hooks.pop(addr("HandleFEngQueries__14PackageHandlerUiP8FEObject"))
        r.trace.clear()
        flag = addr("g_Shell") + 0x20
        r.wr(flag, 7)
        r.wr(addr("g_hMemoryCard"), CORE)

        def scan():
            self.assertEqual(r.rr(3), CORE)
            self.assertEqual(r.rd(r.rr(4)), addr("_vt.16QuickMemcardScan"))
            self.assertEqual(r.rr(5), 0xFFFFFFFF)
            self.assertEqual(r.rd(flag), 0)
            r.wr(flag, found)

        r.at("ScanVisibly__11CMemoryCardRQ211CMemoryCard8ScanTaski", scan)
        self.assertEqual(
            r.call("HandleFEngQueries__14PackageHandlerUiP8FEObject", OBJ, hash_name(event), BUTTON),
            0,
        )
        return list(r.trace), r.rd(flag)

    def test_queries(self):
        original, native = self.machines("frontend_packageHandlerEvents")
        cases = [
            ("Query Game Profiles Exist", 0, "Game No Profiles"),
            ("Query Game Profiles Exist", 1, "Game Profiles Exist"),
            ("Query Game Online Capable", 7, "Game Not Online Capable"),
            ("Query Special Features Exist", 7, "Game No Special Features"),
            ("Game Query Console Type", 7, "Game GC"),
            ("Other", 7, None),
        ]
        for event, found, response in cases:
            with self.subTest(event=event, found=found):
                trace, state = self.query(original, event, found)
                self.assertEqual((trace, state), self.query(native, event, found))
                self.assertEqual(state, found)
                expected = [] if response is None else [
                    ("message", ENG, hash_name(response), 0, PKG, 0xFFFFFFFD, 0)
                ]
                self.assertEqual([x for x in trace if x[0] == "message"], expected)

    def test_scan_callback(self):
        for r in self.machines("frontend_packageHandlerEvents"):
            flag = addr("g_Shell") + 0x20
            r.wr(flag, 0)
            r.call("Execute__16QuickMemcardScanPCcUi", OBJ, 0, 2)
            self.assertEqual(r.rd(flag), 1)

    def test_scan_destructor(self):
        for r in self.machines("frontend_packageHandlerEvents"):
            r.at("__builtin_delete", lambda: r.tracecall("free", r.rr(3)))
            for flags in range(4):
                r.trace.clear()
                r.wr(OBJ, addr("_vt.16QuickMemcardScan"))
                r.call("_._16QuickMemcardScan", OBJ, flags)
                self.assertEqual(r.rd(OBJ), addr("_vt.Q211CMemoryCard8ScanTask"))
                self.assertEqual(r.trace, [("free", OBJ)] if flags & 1 else [])
