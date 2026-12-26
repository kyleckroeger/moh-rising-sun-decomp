"""Isolated GR8E69 and native checks for co-op profile selection.

Requires Unicorn and the pinned target. External UI, localization and settings
services are stubbed. The tests exercise the screen callbacks and their state changes.
"""
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import BUTTON, CORE, EXTRA, OBJ, PKG, VT, addr, common, events, hash_name
from test_shortlist_partials import Run

EXACT = Path(__file__).resolve().parents[1] / "build/reconstruction/units"


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class CoopProfileTests(unittest.TestCase):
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

    def test_tick(self):
        for r in self.machines("frontend_handlerCoopProfile"):
            common(r)
            r.at("Update__Q211CMemoryCard6Deviceb", lambda: r.tracecall("update", r.rr(3)))
            r.at("ChangeOfState__Q211CMemoryCard6Device", lambda: changed)
            r.at("QueueMessage__14PackageHandlerUi", lambda: r.tracecall("event", r.rr(4)))
            for changed in (0, 1, 1):
                r.call("HandleTick__18HandlerCoopProfile", OBJ)
            change = ("event", hash_name("Device Changed"))
            self.assertEqual(r.trace, [
                ("update", 0), ("update", 0), ("hash", "Device Changed"), change,
                ("update", 0), change,
            ])

    def test_selection(self):
        for r in self.machines("frontend_handlerCoopProfile"):
            common(r)
            r.wr(addr("g_hMemoryCard"), CORE)
            r.wr(OBJ + 0x54, -1, 2)
            r.wr(addr("_18HandlerCoopProfile.m_numProfiles"), 2)
            profiles = addr("_18HandlerCoopProfile.m_profiles")
            r.cstring(profiles, "first")
            r.cstring(profiles + 16, "second")
            r.wr(profiles + 28, 37)
            r.cstring(EXTRA, "second")
            r.wr(BUTTON, VT)
            r.wr(VT + 24, 0, addr("IsAvailable__C9CMCDevice"))
            r.at("IsAvailable__C9CMCDevice", lambda: 1)
            r.at("Update__Q211CMemoryCard6Deviceb", lambda: r.tracecall("update", r.rr(3)))
            r.at("GetDeviceCount__C11CMemoryCard", lambda: 1)
            r.at("GetDevice__C11CMemoryCardUi", lambda: BUTTON)
            r.at("ScanVisibly__11CMemoryCardRQ211CMemoryCard8ScanTaski",
                 lambda: r.tracecall("scan", r.rr(4), r.rr(5)))
            r.at("GetProfile__13CGameSettingsUi", lambda: EXTRA)
            r.at("printf", lambda: 0)
            r.at("Load__11CMemoryCardPCcUiR14SPlayerProfile",
                 lambda: (r.tracecall("load", r.text(r.rr(4)), r.rr(5), r.rr(6)), 1)[1])
            events(r, "HandlerCoopProfile", "Setup Menu")
            self.assertIn(("update", 1), r.trace)
            self.assertIn(("scan", OBJ + 0x50, 0), r.trace)
            self.assertEqual(r.rd(OBJ + 0x54), 0)
            for event, index in [("Next Profile", 1), ("Next Profile", 0), ("Previous Profile", 1)]:
                events(r, "HandlerCoopProfile", event)
                self.assertEqual(r.rd(OBJ + 0x54), index)
            events(r, "HandlerCoopProfile", "Get Profile Name")
            self.assertIn(("text", PKG, "ProfileNameText", "second"), r.trace)
            events(r, "HandlerCoopProfile", "Game Load Selected Profile")
            self.assertIn(("load", "second", 37, EXTRA), r.trace)
            self.assertEqual(r.trace[-1][2], hash_name("Game Load Successful"))
            events(r, "HandlerCoopProfile", "Coop Profile Selected")
            self.assertEqual(r.rd(addr("_18HandlerCoopProfile.m_player2_profile_index")), 1)
            self.assertEqual(r.trace[-1][2], "CoopWaiting2.fng")
