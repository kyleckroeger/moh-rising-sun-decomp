"""Isolated GR8E69 and native checks for statistics, outro and timestamp handlers.

Requires Unicorn and the pinned target. External UI, localization and settings
services are stubbed. The tests exercise the calls between the recovered methods.
"""
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import CORE, EXTRA, OBJ, PKG, addr, byte, common, events
from test_shortlist_partials import Run

EXACT = Path(__file__).resolve().parents[1] / "build/reconstruction/units"


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class SaveScreenTests(unittest.TestCase):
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

    def test_timestamp(self):
        for r in self.machines("frontend_handlerSaveSlotBase"):
            common(r)
            r.wr(addr("g_pPopUpMessageHandler"), CORE)
            r.cstring(EXTRA, "%M %0d %y %0H:%0m:%0s %h %k %K %a %% %x")

            def localized():
                index = r.rr(4)
                if index == 1118:
                    return EXTRA
                r.cstring(EXTRA + 0x200, str(index))
                return EXTRA + 0x200

            r.at("GetString__17CUserMessageTablei", localized)
            for month, hour, expected in [
                (1, 0, "1121 03 2003 00:04:05 1 1 12 1119 % x"),
                (12, 12, "1132 03 2003 12:04:05 1 13 12 1120 % x"),
                (0, 23, "1115 03 2003 23:04:05 12 24 11 1120 % x"),
            ]:
                r.wr(OBJ, (2003 << 16) | (month << 12) | (3 << 6) | (hour << 1), (4 << 26) | (5 << 20))
                self.assertEqual(r.text(r.call("ToString__FRC9Timestamp", OBJ)), expected)

    def test_outro(self):
        for r in self.machines("frontend_handlerPauseOutro"):
            common(r)
            r.at("GetString__C11FELocalizerPCcUl", lambda: (r.tracecall("key", r.text(r.rr(4))), EXTRA)[1])
            r.at("SetObjectString__14PackageHandlerP9FEPackagePCcP12FEWideString", lambda: 0)
            r.at("CalculateCumulativeStats__13CGameSettings", lambda: r.tracecall("cumulative"))
            r.at("BeginSaving__10CPauseMenu", lambda: r.tracecall("save"))
            r.at("PlayHistoricalMovie__10CPauseMenu", lambda: r.tracecall("history"))
            byte(r, CORE + 0x31664, 5)
            byte(r, CORE + 0x31665, 8)
            for a, b, label in [
                (0, 0, "CONTINUE_WITHOUT_SAVING"),
                (1, 0, "COOP_ENDOFLEVEL_CONTINUE_P2"),
                (0, 1, "COOP_ENDOFLEVEL_CONTINUE_P1"),
                (1, 1, "COOP_ENDOFLEVEL_CONTINUE"),
            ]:
                r.wr(addr("g_Shell") + 0x3BF8, a, b)
                r.trace.clear()
                self.assertEqual(events(r, "HandlerPauseOutroCoop", "Setup Coop Menu"), 0)
                self.assertIn(("key", label), r.trace)
                self.assertIn(("DisableButton", PKG, "Coop Continue Game"), r.trace)
                # Unhandled messages fall back to the single-player implementation.
                events(r, "HandlerPauseOutroCoop", "Game Play Historical Movie")
                self.assertEqual(("history",) in r.trace, not (a or b))
            for player in (1, 0):
                r.trace.clear()
                events(r, "HandlerPauseOutroCoop", f"Save Profile {player + 1}")
                self.assertEqual(r.rd(addr("g_Shell") + 0x18A8), player)
                self.assertEqual([call[0] for call in r.trace if call[0] != "hash"],
                                 ["cumulative", "save", "message", "switch"])
                self.assertEqual(r.trace[-1][2], "SaveProfile.fng")

    def test_stats(self):
        for r in self.machines("frontend_handlerStatsScreen"):
            common(r)
            r.wr(addr("g_GameSettings") + 0xB0, 0)
            r.wr(CORE + 0x32074, 0)
            r.at("CheckToSeeIfSpecialPearlStatsAreNeeded__18HandlerStatsScreenb", lambda: 0)
            r.at("GetString__C11FELocalizerPCcUl", lambda: EXTRA)
            r.at("SetObjectString__14PackageHandlerP9FEPackagePCcP12FEWideString", lambda: 0)
            r.at("printf", lambda: 0)

            def stats():
                r.wr(r.rr(3), 4, 11, shots, 7, 6, 9, *range(1, 8))

            def rate():
                for n in range(4, 7):
                    r.wr(r.rr(n), n - 3)
                return 1

            def format_int():
                r.cstring(r.rr(3), r.text(r.rr(4)) % r.rr(5))

            r.at("GetLevelStats__C13CGameSettings", stats)
            r.at("CalculatePerformanceRating__13CGameSettingsR16PerformanceStarsN21", rate)
            r.at("sprintf", format_int)
            for shots, pearl, accuracy in [(0, 0, "0%"), (10, 0, "70%"), (3, 0, "100%"), (4, 1, "")]:
                r.wr(OBJ + 0x50, pearl)
                r.trace.clear()
                events(r, "HandlerStatsScreen", "Update Player Stats Level Complete")
                self.assertIn(("text", PKG, "Accuracy value", accuracy), r.trace)
                self.assertIn(("script", PKG, "Bonus Objectives Completed", "Invalid"), r.trace)
                self.assertIn(("text", PKG, "Head value", "" if pearl else "1"), r.trace)
                self.assertIn(("script", PKG, "Accuracy star", "No Star" if pearl else "Bronze Star"), r.trace)
                self.assertIn(("script", PKG, "Bonus star", "Gold Star"), r.trace)
                self.assertIn(("script", PKG, "Medal Awarded text", "Show"), r.trace)
