"""GR8E69 menu callbacks in isolation, using stubbed UI, card and playback services."""

from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import (
    CORE, EXTRA, OBJ, PKG, addr, byte, common, events, hash_name, private,
)
from test_shortlist_partials import Run

PLAY = "PlayMovie__12ShellManager10EMovieTypeib"


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class MenuEventTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def machines(self, unit):
        path = ppc.built_unit(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        for candidate in (None, path):
            r = Run(candidate)
            common(r)
            yield r

    def test_card_change_notifications(self):
        for unit, name in (("frontend_handlerProfileSelect", "20HandlerProfileSelect"),
                           ("frontend_handlerMPProfile", "16HandlerMPProfile")):
            for r in self.machines(unit):
                r.at("Update__Q211CMemoryCard6Deviceb", lambda: r.tracecall("update", r.rr(3)))
                r.at("ChangeOfState__Q211CMemoryCard6Device", lambda: changed)
                r.at("QueueMessage__14PackageHandlerUi", lambda: r.tracecall("event", r.rr(4)))
                r.call("InKeyboard__" + name)
                for changed in (0, 1, 1):
                    r.call("HandleTick__" + name, OBJ)
                event = ("event", hash_name("Device Changed"))
                self.assertEqual(r.trace, [
                    ("update", 0), ("update", 0), ("hash", "Device Changed"), event,
                    ("update", 0), event,
                ])

    def test_level_extras(self):
        for r in self.machines("handler_levelmenu_ctor"):
            r.at(PLAY, lambda: (r.tracecall("movie", r.rr(4), r.rr(5), r.rr(6)), 1)[1])
            for level, movie in [(11, 1), (7, 7)]:
                r.wr(OBJ + 0x50, level)
                for kind, title in enumerate(("Historical", "Veteran", "Animatic", "Letter")):
                    events(r, "HandlerLevelMenu", "Play " + title)
                    self.assertEqual(r.trace[-1], ("movie", kind, movie, 1))

    def test_play_all(self):
        for stop in (0, 3):
            for r in self.machines("handler_moviemenu_ctor"):
                r.wr(CORE, 1)
                r.wr(OBJ + 0x50, 1, *([1] * 9))
                r.at("SOUND_PauseAll__Fb", lambda: r.tracecall("pause", r.rr(3)))
                def play():
                    r.tracecall("movie", r.rr(4), r.rr(5), r.rr(6))
                    return int(r.rr(5) != stop)
                r.at(PLAY, play)
                events(r, "HandlerMovieMenu", "Play All")
                movies = (1, 2, 3) if stop else (1, 2, 3, 4, 5, 7, 8, 9)
                self.assertEqual([t for t in r.trace if t[0] != "hash"],
                                 [("pause", 1)] + [("movie", 1, i, 0) for i in movies] + [("pause", 0)])
                self.assertEqual(r.rd(CORE + 48) >> 31, int(bool(stop)))

    def test_name_suffixes(self):
        for r in self.machines("frontend_handlerMPGameOptions"):
            def copy():
                r.cstring(r.rr(3), r.text(r.rr(4))[:r.rr(5)])
                return r.rr(3)
            r.at("strncpy", copy)
            r.wr(addr("validProNames"), 0)
            for text in ("Red", "LongerName", "Red", "LongerName", "Ignored"):
                r.cstring(EXTRA, text)
                r.call("AddName__FPc", EXTRA)
            self.assertEqual(r.rd(addr("validProNames")), 4)
            self.assertEqual([r.text(r.call("GetName__Fi", i)) for i in range(4)],
                             ["Red-1", "LongerNa-1", "Red-2", "LongerNa-2"])
            self.assertEqual(r.call("GetName__Fi", 4), 0)

    def test_slot_window(self):
        for r in self.machines("frontend_handlerSaveSlotBase"):
            file = "handlerSaveSlotBase.cpp"
            r.wr(private(file, "g_uSlotSelected"), 0)
            r.wr(private(file, "g_uSlotOffset"), 0)
            r.wr(private(file, "PAD_UP"), hash_name("up"))
            r.wr(private(file, "PAD_DOWN"), hash_name("down"))
            r.at("Refresh__19HandlerSaveSlotBase", lambda: r.tracecall("refresh"))
            for key, slots in [("down", [*range(1, 20), 19]), ("up", [*range(18, -1, -1), 0])]:
                for slot in slots:
                    events(r, "HandlerSaveSlotBase", key)
                    self.assertEqual(r.call("GetSelection__C19HandlerSaveSlotBase", OBJ), slot)
            self.assertEqual(r.trace.count(("refresh",)), 40)
            self.assertEqual(r.trace.count(("sound", 10)), 38)

    def test_save_without_cards(self):
        for r in self.machines("frontend_handlerSaveProfile"):
            r.wr(OBJ + 0x50, 1, 1)
            r.wr(EXTRA + 12, 0xbad)
            r.wr(addr("g_hMemoryCard"), CORE)
            r.at("GetProfile__13CGameSettingsUi", lambda: EXTRA)
            r.at("GetDeviceCount__C11CMemoryCard", lambda: 0)
            r.at("GetString__17CUserMessageTablei", lambda: 0)
            r.at("Update__Q211CMemoryCard6Deviceb", lambda: r.tracecall("update", r.rr(3)))
            r.at("SetScript__14PackageHandlerP9FEPackageUlPCc", lambda: r.tracecall("arrow", r.text(r.rr(6))))
            for first in (1, 0):
                r.call("HandleTick__18HandlerSaveProfile", OBJ)
                self.assertEqual(r.trace[-4:], [("update", first), ("text", PKG, "FreeSpace", ""),
                                                ("arrow", "Hide"), ("arrow", "Hide")])
                self.assertEqual(r.rd(EXTRA + 12), 0xbad)

    def test_multiplayer_load(self):
        for r in self.machines("frontend_handlerMPProfile"):
            # A cached entry is selected just as the list shrinks to zero.
            r.wr(OBJ + 0x58, 1)
            r.wr(addr("_16HandlerMPProfile.m_lastProfile"), 0)
            profiles = addr("_16HandlerMPProfile.m_profiles")
            r.cstring(profiles, "player")
            r.wr(profiles + 12, 37)
            byte(r, addr("g_Shell") + 0x18a1, 0b1010)
            r.wr(PKG + 0x28, 0b1000)
            r.at("GetProfile__13CGameSettingsUi", lambda: (r.tracecall("player", r.rr(4)), EXTRA)[1])
            r.at("CopyNameIntoSettings__13CGameSettingsPCci", lambda: r.tracecall("name", r.text(r.rr(4)), r.rr(5)))
            r.at("GetString__C11FELocalizerPCcUl", lambda: 0)
            r.at("FindObjectByName__9FEPackagePCc", lambda: 0)
            events(r, "HandlerMPProfile", "Game Load Selected Profile")
            self.assertIn(("player", 1), r.trace)
            self.assertIn(("name", "player", 1), r.trace)
            self.assertEqual(r.rd(EXTRA + 12), 37)
            self.assertEqual(r.rd(OBJ + 0x54), 1)
            self.assertEqual(r.rd(OBJ + 0x58), 0)
            self.assertEqual([t[2] for t in r.trace if t[0] == "message"], [hash_name("Load Wait")])
            self.assertEqual(r.trace.count(("hash", "Load Wait")), 1)
            # A repeat selection while a load is pending must reuse the cache
            # and must not queue a second load.
            r.wr(OBJ + 0x58, 1)
            r.trace.clear()
            events(r, "HandlerMPProfile", "Game Load Selected Profile")
            self.assertNotIn(("hash", "Load Wait"), r.trace)
            self.assertFalse(any(t[0] in ("player", "name", "message") for t in r.trace))

    def test_slot_sounds(self):
        for r in self.machines("frontend_handlerSaveSlotBase"):
            for index, (name, event, sounds) in enumerate((
                ("SaveSlotSelect.fng", "DrumBack", [9]),
                ("InvalidLoad.fng", "Pad_Back", [9]),
                ("ConfirmOverwriteSlot.fng", "Button_Highlight", [10]),
                ("ConfirmOverwriteSlot.fng", "other", []),
                ("INVALIDLOAD.FNG", "other", [10]),
                ("ConfirmLoad.fng", "other", [10]),
                ("SaveSlotSelect.fng", "Button_Highlight", []),
            )):
                r.trace.clear()
                r.cstring(EXTRA, name)
                self.assertEqual(r.call("HandleSoundEvent__19HandlerSaveSlotBaseUiP8FEObject",
                                        OBJ, hash_name(event), 0), 0)
                self.assertEqual([x[1] for x in r.trace if x[0] == "sound"], sounds)
                self.assertEqual(sum(x[0] == "hash" for x in r.trace), 0 if index else 3)

    def test_slot_accept(self):
        for r in self.machines("frontend_handlerSaveSlotSelect"):
            r.at("IsCoopOnTop__12ShellManagerUc", lambda: top)
            r.at("GetSelection__C19HandlerSaveSlotBase", lambda: 13)
            r.at("StoreSaveData__13CGameSettingsUiUi",
                 lambda: r.tracecall("save", r.rr(4), r.rr(5)))
            r.at("Swap__19HandlerSaveSlotBasePCcP9FEPackage",
                 lambda: r.tracecall("swap", r.text(r.rr(3)), r.rr(4)))
            for coop, multiplayer, top, mask, player in (
                (0, 0, 0, 8, 0), (1, 0, 0, 2, 1), (1, 1, 1, 2, 0),
                (0, 1, 0, 2, 0), (0, 1, 0, 8, 1), (0, 1, 0, 4, 4),
            ):
                r.trace.clear()
                byte(r, addr("g_Shell") + 0x18a1, 0b1010)
                r.wr(addr("g_Shell") + 0x18b8, coop, multiplayer)
                r.wr(PKG + 0x28, mask)
                r.call("OnAccept__21HandlerSaveSlotSelect", OBJ)
                self.assertEqual(r.trace, [("save", 13, player), ("swap", "SaveProfile.fng", PKG)])

    def test_refresh_includes_hidden_slots(self):
        for r in self.machines("frontend_handlerSaveSlotBase"):
            def save():
                slot = r.rr(4)
                r.tracecall("slot", slot)
                r.wr(EXTRA, 0x01030000 if slot == populated else 0)
                return EXTRA
            r.at("GetSaveData__C13CGameSettingsUiUi", save)
            r.at("SetGroupString__14PackageHandlerUiUiPCc", lambda: 0)
            r.at("GetString__17CUserMessageTablei", lambda: 0)
            r.at("SetScript__14PackageHandlerP9FEPackageUlPCc", lambda: 0)
            r.at("QueueMessage__14PackageHandlerUi", lambda: r.tracecall("event", r.rr(4)))
            for populated, label in [(-1, "Empty"), (19, "Not Empty")]:
                r.trace.clear()
                r.call("Refresh__19HandlerSaveSlotBase", OBJ)
                self.assertEqual([t[1] for t in r.trace if t[0] == "slot"], [*range(4), *range(20)])
                self.assertEqual(r.trace[-1], ("event", hash_name(label)))

    def test_global_options_bits(self):
        for r in self.machines("frontend_handlerMPGameOptions"):
            r.wr(OBJ + 0x5c, 22)
            r.wr(CORE + 0x32020, 0x0f1e0000)
            r.at("GetProfile__13CGameSettingsUi", lambda: EXTRA)
            for flags, packed in [(0x80000000, 1), (0x01000000, 2), (0x81000000, 3), (0, 0)]:
                r.wr(CORE + 0x32074, flags)
                events(r, "HandlerMPGameGlobalOptions", "Save Profile")
                self.assertEqual(r.rd(EXTRA + 0xc4e4), ((15 * 4 + packed) << 24) | 0x161e00)
                self.assertEqual(r.trace[-1][2], hash_name("Launch Global Options"))

    def test_option_text(self):
        for r in self.machines("frontend_handlerMPGameOptions"):
            r.wr(OBJ + 0x54, EXTRA, EXTRA + 0x100)
            r.wr(addr("g_Shell") + 0x18bc, 1)
            r.wr(CORE + 0x32020, 0x0f1e0000)
            r.wr(CORE + 0x32074, 0x81000000)
            r.at("sprintf", lambda: r.cstring(r.rr(3), r.text(r.rr(4)) % r.rr(5)))
            r.at("__as__12FEWideStringPCc", lambda: r.tracecall("value", r.rr(3), r.text(r.rr(4))))
            r.call("SetOptionsProperties__20HandlerMPGameOptions", OBJ)
            self.assertEqual([t for t in r.trace if t[0] == "value"], [
                ("value", EXTRA + 0x60, "30"), ("value", EXTRA + 0x160, "30"), ("value", EXTRA + 0x160, "15"),
            ])
            self.assertIn(("script", PKG, "TeamDeathmatch", "Show"), r.trace)
            self.assertIn(("script", PKG, "FFOn", "Show"), r.trace)

    def test_string_overloads(self):
        for r in self.machines("frontend_packageHandler"):
            prefix = "SetObjectString__14PackageHandlerP9FEPackagePCc"
            # The common screen fixture normally stubs the narrow overload.
            del r.hooks[addr(prefix + "T2")]
            r.at("FindObjectByName__9FEPackagePCc", lambda: CORE)
            for kind in ("PCc", "PCs"):
                r.at("__as__12FEWideString" + kind, lambda k=kind: r.tracecall(k, r.rr(3), r.rr(4)))
            r.wr(EXTRA + 0x100, EXTRA + 0x200)
            for overload, kind, offset in [("T2", "PCc", 0x100), ("PCUw", "PCs", 0x100),
                                            ("P12FEWideString", "PCs", 0x200)]:
                r.wr(CORE + 0x1c, 5)
                r.call(prefix + overload, OBJ, PKG, EXTRA, EXTRA + 0x100)
                self.assertEqual(r.trace[-1], (kind, CORE + 0x60, EXTRA + offset))
                self.assertEqual(r.rd(CORE + 0x1c), 0x400005)

    def test_keyboard_suppresses_repeat_prompt(self):
        for r in self.machines("frontend_handlerProfileSelect"):
            r.at("Update__Q211CMemoryCard6Deviceb", lambda: r.tracecall("update", r.rr(3)))
            r.at("GetDeviceCount__C11CMemoryCard", lambda: 0)
            r.at("GetString__C11FELocalizerPCcUl", lambda: 0)
            r.at("FindObjectByName__9FEPackagePCc", lambda: 0)
            for state in ("InSelection", "InKeyboard"):
                r.trace.clear()
                r.call(state + "__20HandlerProfileSelect")
                events(r, "HandlerProfileSelect", "Setup Menu")
                self.assertIn(("update", 1), r.trace)
                self.assertEqual(r.rd(OBJ + 0x58), 4)
                self.assertEqual([t[2] for t in r.trace if t[0] == "message"],
                                 [hash_name("Game No Profiles")] if state == "InSelection" else [])
                self.assertEqual([t[2] for t in r.trace if t[0] == "EnableButton"], ["Profile Group 0"])
