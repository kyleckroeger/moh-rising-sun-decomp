"""Isolated GR8E69 and native checks for the map, HUD and controller screens.

Requires Unicorn and the pinned target. External UI, localization and settings
services are stubbed. The tests exercise the calls between the recovered methods.
"""
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import BUTTON, CORE, EXTRA, OBJ, PKG, addr, byte, common, events, hash_name, memory
from test_shortlist_partials import Run

EXACT = Path(__file__).resolve().parents[1] / "build/reconstruction/units"


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class OptionScreenTests(unittest.TestCase):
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

    def test_map(self):
        for r in self.machines("handler_map_overlay"):
            common(r)
            shell = addr("g_Shell")
            r.at("UnlockLevel__13CGameSettingsib", lambda: r.tracecall("unlock", r.rr(4), r.rr(5)))
            r.at("HasBeenUnlocked__C13CGameSettingsi", lambda: 1)
            r.at("GetNameFromSettings__13CGameSettingsi", lambda: EXTRA)
            r.at("FindObjectByName__9FEPackagePCc", lambda: BUTTON)
            r.at("GetPlayersFinishedLevelSuccessfully__13CGameSettingsii",
                 lambda: (r.tracecall("finished", r.rr(4), r.rr(5)), 1)[1])
            for coop in (0, 1, 0):
                r.wr(shell + 0x18B8, coop)
                r.trace.clear()
                events(r, "HandlerMapOverlay", "Query For Unlocked Levels")
                levels = [1, 11, 2, 3, 4, 5, 7, 8] + ([] if coop else [9])
                self.assertEqual([x[2] for x in r.trace if x[0] == "EnableButton"],
                                 [f"Proxy Button {level:02d}" for level in levels])
                self.assertIn(("finished", 5 if coop else 1, levels[-1]), r.trace)
                events(r, "HandlerMapOverlay", "Highlighted Level is 8")
                self.assertEqual(r.rd(shell + 0x24), 8)
                self.assertIn(("script", PKG, "arrow_right", "Hide" if coop else "Show"), r.trace)

    def test_hud(self):
        for r in self.machines("handler_hud_preferences"):
            common(r)
            r.wr(addr("g_GameFlow") + 4, 0)
            r.wr(addr("g_PauseScreen") + 16, 0)
            r.at("GetProfileIndexFromPlayerID__13CGameSettingsi", lambda: 1)
            r.at("GetPlayer__C6CScenei", lambda: EXTRA)
            # Controller preferences go through the profile mapping, HUD mode uses the player.
            crosshairs = CORE + 0xC598 + 0x2D
            byte(r, crosshairs, 1)
            r.wr(CORE + 0x30, 0x20000000)
            events(r, "HandlerHUDPreferences", "HUD Setup")
            self.assertEqual((r.rd(OBJ + 0x50), r.rd(OBJ + 0x54)), (0, 1))
            r.wr(BUTTON + 0x10, hash_name("Crosshairs button"))
            events(r, "HandlerHUDPreferences", "Pad_Left")
            r.wr(BUTTON + 0x10, hash_name("HUD button"))
            events(r, "HandlerHUDPreferences", "Pad_Right")
            events(r, "HandlerHUDPreferences", "HUD Config Confirm")
            self.assertEqual(memory(r, crosshairs, 1), b"\0")
            self.assertEqual(r.rd(CORE + 0x30), 0x28000000)
            self.assertEqual(r.rd(EXTRA + 0x1C18), 1)
            events(r, "HandlerHUDPreferences", "Pad_Left")
            events(r, "HandlerHUDPreferences", "HUD Config Revert")
            self.assertEqual((r.rd(OBJ + 0x50), r.rd(OBJ + 0x54)), (1, 0))

    def test_layout(self):
        for r in self.machines("handler_controller_layout"):
            common(r)
            r.wr(addr("g_GameFlow") + 4, 0)
            r.wr(addr("g_Shell") + 0x18B8, 0, 0)
            r.wr(addr("g_PauseScreen") + 16, 0)
            r.at("FindObjectByHash__9FEPackageUl", lambda: (r.tracecall("find", r.rr(4)), BUTTON)[1])
            r.at("SetCurrentButton__9FEPackageP7FEngineP8FEObjectb", lambda: 0)
            r.at("GetPlayerIDFromProfileIndex__13CGameSettingsi", lambda: 0)
            r.at("InitControllerFromOptions__13CGameSettingsi", lambda: r.tracecall("apply", r.rr(4)))
            r.call("__23HandlerControllerLayout", OBJ)
            labels = ["Preset 1", "Preset 2", "Preset 3", "Custom 1", "Custom 2"]
            self.assertEqual([r.rd(OBJ + 0x50 + 4 * j) for j in range(5)], list(map(hash_name, labels)))
            byte(r, CORE + 0x14, 1)
            events(r, "HandlerControllerLayout", "Controller Setup")
            r.wr(BUTTON + 16, hash_name("Custom 2"))
            events(r, "HandlerControllerLayout", "Temp Confirm Preset")
            self.assertEqual(memory(r, CORE + 0x14, 1), b"\x04")
            events(r, "HandlerControllerLayout", "Revert Config")
            self.assertEqual(memory(r, CORE + 0x14, 1), b"\x01")
            events(r, "HandlerControllerLayout", "Confirm Preset")
            self.assertEqual((r.rd(OBJ + 0x64), r.rd(OBJ + 0x68)), (4, 4))
            self.assertEqual(r.trace.count(("apply", 0)), 4)

    def test_custom(self):
        for r in self.machines("frontend_handlerCustomController"):
            common(r)
            r.wr(addr("g_GameFlow") + 4, 0)
            r.wr(addr("g_Shell") + 0x18B8, 0, 0)
            r.wr(addr("g_PauseScreen") + 16, 0)
            r.at("GetPlayerIDFromProfileIndex__13CGameSettingsi", lambda: 0)
            r.at("InitControllerFromOptions__13CGameSettingsi", lambda: 0)
            r.at("GetControllerButtons__13CGameSettingsiiPsi", lambda: r.tracecall("load", r.rr(5), r.rr(7)))
            r.at("SetControllerButtons__13CGameSettingsiiPsi", lambda: r.tracecall("save", r.rr(5), r.rr(7)))
            r.at("FindObjectByName__9FEPackagePCc", lambda: BUTTON)
            r.at("AreButtonsEqual__23HandlerCustomControllerP14SFunctionNamesT1", lambda: conflict)
            r.at("GetString__C11FELocalizerPCcUl", lambda: 0)
            r.at("SetGroupShowOnly__14PackageHandlerP7FEGroupPCc", lambda: 0)
            r.at("SetGroupShowOnly__14PackageHandlerUlUl", lambda: r.tracecall("axis", r.rr(4), r.rr(5)))
            r.at("printf", lambda: 0)
            byte(r, CORE + 0x14, 3)
            conflict = 0
            events(r, "HandlerCustomController", "Setup Custom")
            self.assertIn(("load", 0, 14), r.trace)
            for j, values in enumerate([(18, 16, 15, 17), (16, 18, 17, 15), (18, 16, 17, 15), (16, 18, 15, 17)]):
                r.trace.clear()
                r.wr(addr("controllerFunctionNames") + 24 * 9 + 4, j)
                r.call("UpdateOneButtonUI__23HandlerCustomControllerP9FEPackageiPsb", OBJ, PKG, 9, OBJ + 0x50, 0)
                self.assertEqual(memory(r, OBJ + 0x50, 8), b"".join(x.to_bytes(2, "big") for x in values))
                self.assertEqual(sum(x[0] == "axis" for x in r.trace), 4)
                conflict = j % 2
                self.assertEqual(r.call("UpdateAllUIButtons__23HandlerCustomController", OBJ), conflict)
                self.assertEqual(r.rd(addr("controllerFunctionNames") + 24 * 9 + 4), j)
            events(r, "HandlerCustomController", "Confirm Custom")
            self.assertIn(("save", 0, 14), r.trace)
