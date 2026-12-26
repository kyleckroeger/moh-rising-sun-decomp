"""Isolated GR8E69 callbacks with stubbed UI, card, font and input services."""

from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_audio_scheduling import chain
from test_frontend_screens import (
    BUTTON, CORE, ENG, EXTRA, OBJ, PKG, VT, addr, byte, common, events, hash_name, memory,
)
from test_shortlist_partials import Run
from test_sound_lists import allocator

PROFILE = CORE + 4
SETUP = CORE + 0x3201C


def strings(r):
    def copy():
        length = r.rr(5)
        data = r.text(r.rr(4)).encode()[:length].ljust(length, b"\0")
        r.u.mem_write(r.rr(3), data)
        return r.rr(3)

    def compare():
        count = r.rr(5)
        a = r.text(r.rr(3))[:count]
        b = r.text(r.rr(4))[:count]
        return (a > b) - (a < b)

    r.at("strncpy", copy)
    r.at("strncmp", compare)
    r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)))


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class OnlineMenuTests(unittest.TestCase):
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
            with self.subTest(unit=unit, native=bool(candidate)):
                r = Run(candidate)
                common(r)
                strings(r)
                yield r

    def test_pause_movie_waits(self):
        sp = 0x10FF0000
        depth = 336
        for r in self.machines("pausemenu_movie_waits"):
            def wait():
                r.tracecall("wait", r.rr(1), r.rd(r.rr(1)))

            r.at("WaitScreen__Fv", wait)
            for what in ("Historical", "Letters"):
                r.trace.clear()
                r.u.mem_write(sp - depth, b"\xa5" * depth)
                r.call("Play" + what + "Movie__10CPauseMenu", OBJ)
                self.assertEqual(r.trace, [("wait", sp - depth, sp)] * 3)
                self.assertEqual(r.rr(1), sp)
                self.assertEqual(r.u.mem_read(sp - depth + 4, depth - 4), b"\xa5" * (depth - 4))

    def test_leaderboard_overlay(self):
        for r in self.machines("compare_handler_leaderboard"):
            for flags, mode, suffix in [(0, 0, ""), (0x01000000, 1, "Team"),
                                        (0x81000000, 2, "Team")]:
                r.trace.clear()
                r.wr(SETUP + 0x58, flags)
                r.call("HandleEvent__18HandlerLeaderboardUiP8FEObjectUl", OBJ,
                       hash_name("Open Leaderboard"), 0, 5)
                self.assertEqual(r.rd(OBJ + 0x50), mode)
                self.assertEqual(r.trace[-2:], [
                    ("sound", 11), ("push", ENG, "MPLeaderboardOverlay" + suffix + ".fng", PKG, 5)
                ])

    def test_leaderboard_rows(self):
        # Use the original reserve and sort specializations. Only the drawing,
        # allocator and game-specific actor lookups need simulated services.
        for team, both, grow in ((False, True, False), (True, True, False),
                                 (True, False, False), (True, True, True)):
            traces = []
            for r in self.machines("compare_handler_leaderboard"):
                r.wr(SETUP + 0x58, 0x01000000 if team else 0)
                r.wr(addr("g_NumPlayers"), 2)
                r.wr(addr("g_NumBotsCreated"), 1)
                r.wr(addr("g_BotMan") + 0x40, EXTRA + 0x200)
                r.string_stubs()
                r.at("GetPlayer__C6CScenei", lambda: EXTRA + r.rr(4) * 0x100)
                r.at("__builtin_new", lambda: allocate(r.rr(3)))
                r.at("__builtin_delete", lambda: r.tracecall("free", r.rr(3)))
                allocations = []

                def allocate(size):
                    base = 0x10100000 + sum(allocations)
                    allocations.append(size)
                    return base

                if grow:
                    # Force both slow append paths by leaving the vector empty.
                    r.at("reserve__Q24_STLt6vector2ZQ218HandlerLeaderboard6Player"
                         "ZQ24_STLt9allocator1ZQ218HandlerLeaderboard6PlayerUi", lambda: None)
                for i, name in enumerate(("left", "right", "bot")):
                    actor = EXTRA + 0x100 * i
                    table = VT + 0x400 * i
                    r.wr(actor, table)
                    r.cstring(actor + 16, name)
                    r.wr(CORE + 0x32078 + 24 * i, 0, 0, 3 + i, 2 + i, 1)
                    r.slot(table, 688, lambda actor=actor: actor + 16)
                    r.slot(table, 696, lambda i=i: int(i == 1 or not both))
                    r.slot(table, 704, lambda i=i: i)
                r.at("drawTeamTotals__18HandlerLeaderboardiiPCQ218HandlerLeaderboard6Player",
                     lambda: r.tracecall("team", r.rr(4), r.rr(5), r.rd(r.rr(6) + 12),
                                         r.rd(r.rr(6) + 16), r.rd(r.rr(6) + 20), r.rd(r.rr(6) + 28)))
                r.at("drawPlayerData__18HandlerLeaderboardiPCQ218HandlerLeaderboard6Player",
                     lambda: r.tracecall("row", r.rr(4), r.text(r.rr(5)), r.rd(r.rr(5) + 20)))
                r.call("HandleEvent__18HandlerLeaderboardUiP8FEObjectUl", OBJ,
                       hash_name("Draw Leaderboard"), 0, 1)
                traces.append((r.trace, allocations))
                rows = [entry for entry in r.trace if entry[0] == "row"]
                self.assertEqual(sorted((e[2], e[3]) for e in rows), [("bot", 2), ("left", 0), ("right", 1)])
                self.assertEqual([e[1] for e in rows], [0, 1, 3] if team and both else [0, 1, 2])
                if team and both:
                    self.assertIn(("team", 0, 0, 8, 6, 2, 2), r.trace)
                    self.assertIn(("team", 1, 2, 4, 3, 1, 1), r.trace)
                if team and not both:
                    self.assertIn(("team", 1, 0, 12, 9, 3, 3), r.trace)
                self.assertEqual(allocations, [32, 64, 128] if grow else [96])
            self.assertEqual(traces[0], traces[1])

    def test_online_launcher(self):
        for r in self.machines("handler_netconfwarning"):
            r.wr(CORE + 0x32074, 0xE0000000)
            r.at("SetNextMissionAndLevel__13CGameSettingsUiUii",
                 lambda: r.tracecall("level", r.rr(4), r.rr(5), r.rr(6)))
            events(r, "HandlerOnlineNetConfWarning", "Launch Net Config Utility")
            events(r, "HandlerOnlineNetConfWarning", "Launch Online")
            self.assertEqual(r.trace, [
                ("hash", "Launch Net Config Utility"), ("hash", "Launch Online"), ("level", 4, 1, 0)
            ])
            self.assertEqual(r.rd(addr("g_GameFlow") + 12), 1)
            self.assertEqual(r.rd(CORE + 0x32074), 0xA0000000)
            self.assertEqual(memory(r, SETUP, 1), b"\1")

    def test_online_profile_fallback_and_opposing_skin(self):
        for r in self.machines("frontend_handlerOnlineOptions"):
            r.wr(OBJ + 0x54, *range(30))
            r.cstring(PROFILE, "Test")
            r.u.mem_write(PROFILE + 0xC4E1, bytes([2, 3]))
            r.at("GetProfile__13CGameSettingsUi", lambda: PROFILE)
            r.at("GetNameFromSettings__13CGameSettingsi", lambda: PROFILE)
            r.at("SetGroupShowOnly__14PackageHandlerUlUl", lambda: r.tracecall("show", r.rr(5)))
            r.at("IsSkinUnlocked__20HandlerOnlineOptionsi", lambda: 0)
            r.at("FindNextUnlockedSkin__20HandlerOnlineOptionscccc",
                 lambda: (r.tracecall("unlock", *(r.rr(i) for i in range(4, 8))), 21)[1])
            events(r, "HandlerOnlineOptions", "Setup Menu")
            self.assertEqual(memory(r, OBJ + 0x50, 2), bytes([2, 21]))
            self.assertIn(("unlock", 18, 1, 15, 29), r.trace)
            self.assertIn(("text", PKG, "Online Name String", "Test"), r.trace)
            self.assertEqual([item[1] for item in r.trace if item[0] == "show"], [2, 21])
            events(r, "HandlerOnlineOptions", "Confirm Options")
            self.assertEqual(memory(r, PROFILE + 0xC4E1, 2), bytes([2, 21]))

    def test_favorites_clear_stale_entries_before_repopulation(self):
        for r in self.machines("frontend_handlerOnlineFavorites"):
            r.wr(OBJ + 0x50, EXTRA)
            first = PROFILE + 0xC3C0 + 17
            for i in range(16):
                r.cstring(first + 17 * i, "old")
            r.wr(EXTRA + 32, EXTRA + 64, 1)
            r.wr(EXTRA + 64, EXTRA + 96)
            r.cstring(EXTRA + 96, "new")
            r.at("GetProfile__13CGameSettingsUi", lambda: PROFILE)
            r.at("GetNumRows__7ListBox", lambda: 2)
            r.at("GetRowByIndex__7ListBoxl", lambda: EXTRA + 32 if r.rr(4) == 0 else 0)
            r.at("SetFavorite__22HandlerOnlineFavoritesPCc", lambda: r.tracecall("store", r.text(r.rr(4))))
            events(r, "HandlerOnlineFavorites", "Exit Fav Screen")
            self.assertEqual([r.text(first + i * 17) for i in range(16)], [""] * 16)
            self.assertEqual([item for item in r.trace if item[0] == "store"], [("store", "new")])

    def test_mp_limits_and_sparse_controller_mask(self):
        for r in self.machines("frontend_handlerMPGameOptions"):
            r.at("SetOptionsProperties__20HandlerMPGameOptions", lambda: r.tracecall("refresh"))
            for name, offset, start, step, end in (
                ("Kill", 5, 255, "Right", 0), ("Kill", 5, 0, "Left", 255),
                ("Kill", 5, 10, "Left", 9), ("Kill", 5, 10, "Right", 15),
                ("Time", 4, 60, "Right", 5), ("Time", 4, 5, "Left", 60),
            ):
                r.wr(BUTTON + 16, hash_name(name + "SelectionButton"))
                byte(r, SETUP + offset, start)
                events(r, "HandlerMPGameOptions", "Pad_" + step)
                self.assertEqual(memory(r, SETUP + offset, 1), bytes([end]))
            shell = addr("g_Shell")
            byte(r, shell + 0x18A0, 0b1010)
            events(r, "HandlerMPGameOptions", "Goto Controller Layout", 8)
            self.assertEqual(r.rd(shell + 0x18A8), 1)
            self.assertEqual(r.trace.count(("refresh",)), 7)

    def test_split_screen_selectors_and_waiters(self):
        for r in self.machines("compare_handler_split_event"):
            shell = addr("g_Shell")
            r.u.mem_write(shell + 0x18A0, bytes([0, 0b1010, 0, 0]))
            r.wr(OBJ + 0x5C, 8)
            events(r, "HandlerSplitScreen", "Split Screen Init")
            self.assertEqual(memory(r, shell + 0x18A0, 1), b"\2")
            self.assertEqual([item for item in r.trace if item[0] == "push"], [
                ("push", ENG, "MPWaiting.fng", PKG, 2),
                ("push", ENG, "MPSelectProfile.fng", PKG, 8),
            ])
            byte(r, shell + 0x18A2, 10)
            events(r, "HandlerSplitScreen", "Split Screen Continue")
            self.assertEqual(memory(r, shell + 0x18A2, 1), b"\x08")
            self.assertEqual(r.rd(OBJ + 0x5C), 2)
            self.assertIn(("push", ENG, "MPProfileNameEntry.fng", PKG, 2), r.trace)

    def test_coop_properties_clear_auto_and_select_vertical(self):
        for r in self.machines("frontend_handlerCoopGameOptions"):
            r.wr(CORE + 0x32074, 0xB4000000)
            r.call("SetOptionsProperties__22HandlerCoopGameOptions", OBJ)
            self.assertEqual(r.rd(CORE + 0x32074), 0x94000000)
            self.assertEqual([item[2] for item in r.trace if item[-1] == "Show"],
                             ["FFOn", "SplitVertical", "ShareHealthOn", "ShareAmmoOff"])

    def test_pause_sequences_toggle_invincibility(self):
        for r in self.machines("pausemenu_cheat_codes"):
            r.wr(addr("g_NumPlayers"), 2)
            r.wr(addr("g_pPlayers"), EXTRA + 32, EXTRA + 64)
            r.wr(addr("g_cheats"), 0)
            r.wr(OBJ + 0x68, 0)
            r.at("GetValue__C13CInputManagerUcUs", lambda: int(r.rr(5) == button))
            r.at("SetHealthMax__13CPlayerObject", lambda: r.tracecall("health", r.rr(3)))
            r.at("DebugMsg__FPCce", lambda: r.tracecall("debug", r.text(r.rr(4))))
            results = []
            for button in (122, 123, 120, 118):
                results.append(r.call("CheckCheatCodes__10CPauseMenu", OBJ))
            self.assertEqual(results, [0, 0, 0, 1])
            self.assertEqual(memory(r, OBJ + 0x28, 5), bytes([3, 12, 64, 16, 0]))
            self.assertEqual(r.trace, [("debug", "ON"), ("health", EXTRA + 32), ("health", EXTRA + 64)])

    def test_popup_positions_and_repeat_refresh(self):
        method = "AddPopUpMessage__19PopUpMessageHandlerPcUcUsUsUcfUcUcUcUcUcis"
        for r in self.machines("pum_add"):
            r.wf(addr("_7CScreen.m_sWidthScale"), 1.0)
            r.wf(addr("_7CScreen.m_sHeightScale"), 1.0)
            r.wr(addr("g_bCoopMultiplayer"), 1)
            r.wr(addr("g_NumPlayers"), 2)
            r.wr(addr("lastUsedSlotOnTop.8031"), -1)
            r.at("CheckForEmptySlot__19PopUpMessageHandlerUc", lambda: 1)
            r.at("GetString__12PopUpMessage", lambda: EXTRA)
            r.at("UpdateScroll__19PopUpMessageHandlerUcs", lambda: r.tracecall("scroll", r.rr(4)))
            r.at("Set_onScreenTime__12PopUpMessagef", lambda: r.tracecall("seconds", r.fr(1)))
            r.at("Set_screenLocs__12PopUpMessageUsUs", lambda: r.tracecall("xy", r.rr(4), r.rr(5)))
            r.at("Set_rgba__12PopUpMessageUcUcUcUc",
                 lambda: r.tracecall("color", *(r.rr(i) for i in range(4, 8))))
            r.at("Set_property__12PopUpMessageUc", lambda: r.tracecall("property", r.rr(4)))
            r.at("Set_top__12PopUpMessageUs", lambda: r.tracecall("top", r.rr(4)))
            for setter in ("SetString__12PopUpMessagePCc", "Set_placement__12PopUpMessageUc",
                           "Set_viewportID__12PopUpMessages", "Set_bottom__12PopUpMessageUs",
                           "Set_messageID__12PopUpMessages", "Set_textSize__12PopUpMessageUc",
                           "ChangeAvailability__12PopUpMessageUc"):
                r.at(setter, lambda: None)
            r.cstring(EXTRA, "a" * 75)
            for position, (x, y) in enumerate([(320, 144), (93, 401), (128, 296), (37, 23), (320, 3)]):
                r.trace.clear()
                r.fw(1, 2.5)
                r.wr(0x10FF0008, 2, 3, 4, -1, 91)
                r.call(method, OBJ, EXTRA, position, 37, 23, 7, 8, 1)
                self.assertIn(("xy", x, y), r.trace)
                self.assertIn(("color", 1, 2, 3, 4), r.trace)
                self.assertIn(("seconds", 5.0), r.trace)
                self.assertIn(("property", 8), r.trace)
                if position == 1:
                    self.assertIn(("top", 412), r.trace)
            self.assertEqual(r.text(EXTRA), "a" * 59)
            r.trace.clear()
            r.fw(1, 1.25)
            r.call(method, OBJ, EXTRA, 4, 37, 23, 7, 8, 1)
            self.assertEqual(r.trace, [("seconds", 1.25)])

    @staticmethod
    def setup_subtitles(r):
        base = addr("g_subtitle_queue")
        chain(r, base, [])
        r.wr(base + 4, 0)
        r.wr(addr("g_subtitle_queue_initialized"), 0)
        r.wr(addr("g_pPopUpMessageHandler"), OBJ)
        r.wr(addr("MAX_SUBTITLE_LINES"), 2)
        r.wr(addr("g_NumPlayers"), 1)
        r.wr(EXTRA, 0xAABBCCFF)
        sizes = allocator(r)
        text = EXTRA + 64
        r.at("GetString__17CUserMessageTablei", lambda: text)
        r.at("isdigit", lambda: int(48 <= r.rr(3) <= 57))
        def first_of():
            chars = r.text(r.rr(4))
            for i, ch in enumerate(r.text(r.rr(3))):
                if ch in chars:
                    return r.rr(3) + i
            return 0
        def find():
            offset = (r.text(r.rr(3)) + "\0").find(chr(r.rr(4)))
            return 0 if offset < 0 else r.rr(3) + offset
        r.at("strpbrk", first_of)
        r.at("strchr", find)
        method = "DisplaySubtitle__FiG6CColor"
        return base, text, sizes, method

    def test_subtitle_queue(self):
        for r in self.machines("pum_display_subtitle"):
            base, text, sizes, method = self.setup_subtitles(r)
            r.cstring(text, "Hidden")
            self.assertEqual(r.call(method, -1, EXTRA), 0)
            self.assertEqual(r.call(method, 12, EXTRA), 0)
            self.assertEqual(sizes, [])
            r.cstring(text, "^First  [2.5]Second\\nThird")
            self.assertEqual(r.call(method, 12, EXTRA), 1)
            self.assertEqual(sizes, [1760])
            self.assertEqual(r.rd(base), 3)
            lines = []
            node = r.rd(base + 20)
            for _ in range(3):
                lines.append((r.text(node + 28), *r.rf(node + 8)))
                self.assertEqual(r.rd(node + 24), 0xAABBCCFF)
                node = r.rd(node + 4)
            self.assertEqual(node, base + 16)
            self.assertEqual(lines, [
                ("First", 0.0, 0.0, 3.0),
                ("Second", 2.5, 2.5, 2.0),
                ("Third", 2.5, 3.0, 3.0),
            ])

    def test_subtitle_markers_line_lengths_and_capacity(self):
        cases = [
            ["^"],
            ["^" + " " * 21 + "[2.25]Word"],
            ["^Hello[1]there"],
            ["^First[1.25]  [2.75]Second", "^Third[.5]Fourth"],
            ["^\\n[0.125]  One\\n\\n  [1]Two"],
            ["^A[7.]B[00.025]C[3]D"],
            ["^First   [0.15]Second[5.0]Third"],
            ["^" + "A" * k + "[2.25]word" for k in (38, 39, 40, 41)],
            ["^" + "A" * k for k in (39, 40, 41, 81)],
            ["^" + "abc " * 18],
            ["^abc[0.05]def"] * 12,
            ["^" + "Line\\n" * 21 + "tail"],
            ["^abc\\nxyz"],
            ["^a\\nb[1.0001]c\\nd"],
        ]
        for messages in cases:
            with self.subTest(messages=messages):
                traces = []
                for r in self.machines("pum_display_subtitle"):
                    base, text, sizes, method = self.setup_subtitles(r)
                    frames = []
                    for message in messages:
                        r.cstring(text, message)
                        result = r.call(method, 12, EXTRA)
                        count = r.rd(base)
                        self.assertLessEqual(count, 20)
                        node = r.rd(base + 20)
                        lines = []
                        for _ in range(count):
                            lines.append((r.text(node + 28), *r.rf(node + 8), r.rd(node + 24)))
                            node = r.rd(node + 4)
                        self.assertEqual(node, base + 16)
                        frames.append((result, lines, tuple(sizes)))
                    traces.append(frames)
                self.assertEqual(len(traces), 2)
                self.assertEqual(*traces)

    def test_multiplayer_name_and_save_use_joined_player_index(self):
        method = "HandleSaveGameEvent__14PackageHandlerUiP8FEObject"
        for unit in ("frontend_handlerNameEntry", "frontend_packageHandlerEvents"):
            for r in self.machines(unit):
                r.wr(addr("g_Shell") + 0x18BC, 1)
                byte(r, addr("g_Shell") + 0x18A1, 0b1010)
                r.wr(PKG + 0x28, 8)
                r.wr(PROFILE + 12, 0xBAD)
                r.at("GetProfile__13CGameSettingsUi", lambda: (r.tracecall("profile", r.rr(4)), PROFILE)[1])
                if unit.endswith("entry_init"):
                    r.cstring(OBJ + 0x54, "Guest")
                    r.at("InKeyboard__20HandlerProfileSelect", lambda: None)
                    r.at("InKeyboard__16HandlerMPProfile", lambda: None)
                    r.at("TotalReset__14SPlayerProfile", lambda: None)
                    r.at("CopyNameIntoSettings__13CGameSettingsPCci",
                         lambda: r.tracecall("name", r.text(r.rr(4)), r.rr(5)))
                    r.at("InitializeFinishedLevelData__13CGameSettingsi", lambda: None)
                    r.at("HandleEvent__22HandlerVirtualKeyboardUiP8FEObjectUl", lambda: 0)
                    events(r, "HandlerNameEntry", "Text Entry Done")
                    self.assertIn(("name", "Guest", 1), r.trace)
                    self.assertTrue(r.rd(PROFILE + 44) & 0x04000000)
                else:
                    r.hooks.pop(addr(method))
                    r.at("CalculateCumulativeStats__13CGameSettings", lambda: None)
                    r.at("GetProfilesCRCValue__13CGameSettings", lambda: 0x2345)
                    r.call(method, OBJ, hash_name("Game Save Current Profile"), BUTTON)
                    self.assertIn(("hash", "Split Screen Continue"), r.trace)
                    self.assertEqual(r.rd(addr("g_Shell") + 0x3C00), 0x2345)
                self.assertIn(("profile", 1), r.trace)

    def test_objective_prompt_bounds(self):
        for r in self.machines("Objectives"):
            r.wr(addr("g_pPopUpMessageHandler"), EXTRA)
            r.at("GetString__17CUserMessageTablei", lambda: EXTRA + r.rr(4))
            r.at("GetStringLength__17CUserMessageTablei", lambda: 7)
            add = "AddObjective__17CPlayerObjectivesUiUibN23"
            change = "ChangeObjectivePrompt__17CPlayerObjectivesUiUi"
            show = "ShowObjective__17CPlayerObjectivesUi"
            for i in (1, 10):
                r.call(add, OBJ, i, 50, int(i != 1), 0, 0)
            self.assertEqual((r.rd(OBJ + 200), r.rd(OBJ + 204)), (1, 1))
            r.call(change, OBJ, 10, 132)
            self.assertEqual((r.rd(OBJ), r.rd(OBJ + 180)), (EXTRA + 50, EXTRA + 132))
            self.assertEqual(memory(r, OBJ + 184, 1), b"\7")
            self.assertEqual(r.rd(OBJ + 196), 0)
            r.call(show, OBJ, 10)
            self.assertEqual((r.rd(OBJ + 16), r.rd(OBJ + 196)), (0, 1))

            # Include the slots on either side of the ten objective records.
            before = memory(r, OBJ - 40, 280)
            for i in (0, 11, 0xFFFFFFFF):
                r.call(add, OBJ, i, 101, 1, 1, 1)
                r.call(change, OBJ, i, 144)
                r.call(show, OBJ, i)
                self.assertEqual(memory(r, OBJ - 40, 280), before)

    def test_mp_initialization_from_single_player_and_resumed_match(self):
        # Source mode, saved mask, initial shell byte and four player skins.
        cases = (
            (1, 1, 1, (21, 2, 17, 14)), (1, 0xB, 0xB, (21, 2, 17, 14)),
            (1, 0x83, 0x83, (14, 15, 29, 30)), (1, 0xF, 0xF, (0, 15, 30, 255)),
            (0, 0xA, 0, (21, 2, 17, 14)), (0, 0x83, 0, (14, 15, 29, 30)),
            (0, 0x91, 0x4E, (21, 2, 17, 14)), (0, 0x2F, 0xC0, (14, 15, 29, 30)),
        )
        for single, players, initial, skins in cases:
            seen = []
            for r in self.machines("frontend_handlerMPGameOptions"):
                r.wr(addr("g_GameFlow") + 4, 1)
                r.wr(addr("g_Shell") + 0x18BC, 1)
                byte(r, addr("g_Shell") + 0x18A0, initial)
                byte(r, CORE + 0x321E5, players)
                byte(r, CORE + 0x321E6, 1)
                byte(r, SETUP + 3, 5)
                for i, skin in enumerate(skins):
                    profile = PROFILE + i * 50584
                    r.cstring(profile, "User%d" % i)
                    r.u.mem_write(profile + 0xC4E3, bytes([3, 21, skin, 12]))
                r.at("WasLastGameSinglePlayer__13CGameSettings", lambda: single)
                r.at("GetProfile__13CGameSettingsUi", lambda: PROFILE + r.rr(4) * 50584)
                r.at("GetName__Fi", lambda: PROFILE + r.rr(3) * 50584)
                r.at("AddName__FPc", lambda: r.tracecall("register", r.text(r.rr(3))))
                r.at("SetNextMissionAndLevel__13CGameSettingsUiUii",
                     lambda: r.tracecall("mission", r.rr(4), r.rr(5), r.rr(6)))
                r.at("SetObjectListIndex__14PackageHandlerPcUi",
                     lambda: r.tracecall("list", r.text(r.rr(4)), r.rr(5)))
                r.at("FindObjectByName__9FEPackagePCc", lambda: BUTTON)
                r.at("SetOptionsProperties__20HandlerMPGameOptions", lambda: r.tracecall("refresh"))
                self.assertEqual(r.call("Init__20HandlerMPGameOptionsPCc", OBJ, EXTRA), 0)
                self.assertIn(("mission", 2, 1 if single else 5, 0), r.trace)
                expected_mask = initial if single else (initial & 0xF0) | players
                self.assertEqual(r.rd(PKG + 0x28), expected_mask)
                if single:
                    self.assertEqual(memory(r, SETUP + 4, 2), bytes([5, 12]))
                    count = bin(players & 15).count("1")
                    for i, skin in enumerate(skins[:count]):
                        entry = SETUP + 8 + 20 * i
                        self.assertEqual(memory(r, entry, 2), bytes([skin >= 15, skin % 15]))
                        self.assertEqual(r.text(entry + 2), "User%d" % i)
                    self.assertEqual(memory(r, SETUP + 6, 1), bytes([int(count == 1)]))
                else:
                    self.assertEqual(memory(r, SETUP, 1), bytes([bin(players & 15).count("1")]))
                    self.assertEqual(memory(r, SETUP + 4, 1), bytes([15]))
                seen.append((r.trace, memory(r, SETUP, 0x1D0), memory(r, OBJ + 0x50, 12)))
            self.assertEqual(seen[0], seen[1])

    def test_save_profile_device_cycle_and_decline(self):
        for r in self.machines("frontend_handlerSaveProfile"):
            r.wr(addr("g_hMemoryCard"), EXTRA + 32)
            r.wr(EXTRA + 36, VT + 128)
            r.slot(VT + 128, 16, lambda: r.tracecall("quiet", r.rr(4)))
            r.wr(EXTRA + 64, VT + 256)
            r.slot(VT + 256, 24, lambda: 1)
            r.at("GetProfile__13CGameSettingsUi", lambda: PROFILE)
            r.at("GetDeviceCount__C11CMemoryCard", lambda: 3)
            r.at("GetDevice__C11CMemoryCardUi", lambda: EXTRA + 64)
            r.at("SetDeviceText__18HandlerSaveProfileUi", lambda: r.tracecall("label", r.rr(4)))
            r.at("GetProfilesCRCValue__13CGameSettings", lambda: 42)
            r.at("RestoreProfileDevices__13CGameSettings", lambda: r.tracecall("devices"))
            r.at("RestoreSlotBackup__13CGameSettings", lambda: r.tracecall("slot"))
            r.wr(PROFILE + 12, 0xBAD)
            for name, expected in (("Previous", 2), ("Next", 0xBAD), ("Next", 0)):
                events(r, "HandlerSaveProfile", name + " Save Device")
                self.assertEqual(r.rd(PROFILE + 12), expected)
                self.assertIn(("label", expected), r.trace)
                self.assertEqual(r.trace[-1], ("quiet", 1))
            r.trace.clear()
            events(r, "HandlerSaveProfile", "Decline Save Profile")
            self.assertEqual(r.trace, [("slot",), ("devices",), ("switch", ENG, "SaveSlotSelect.fng", PKG)])

    def test_listbox_width_clipping(self):
        for r in self.machines("shell_dListBox"):
            r.cstring(OBJ, "P_")
            r.wr(OBJ + 0x14, 0, 0)
            r.wr(OBJ + 0x9C, ENG)
            r.wr(OBJ + 0xA4, EXTRA, EXTRA + 4)
            r.wr(OBJ + 0xB4, EXTRA + 8, EXTRA + 12)
            r.wr(EXTRA, EXTRA + 32, 0, 0)
            r.wr(EXTRA + 32, EXTRA + 64, 2, 1)
            r.wr(EXTRA + 64, EXTRA + 96, 0)
            r.cstring(EXTRA + 96, "ABCDEFGHIJ")
            r.wr(BUTTON + 24, 2, 0, 0, EXTRA)
            r.at("GetNumScreenRows__7ListBox", lambda: 2)
            r.at("SetRowScript__7ListBoxlUl", lambda: r.tracecall("row", r.rr(4), r.rr(5)))
            r.at("FindObject__C7FEnginePCcT1", lambda: BUTTON)
            r.at("GetRowFieldWidth__7ListBoxUc", lambda: 7)
            r.at("GetRenderedSize__5CFontPCcRfT2", lambda: r.wf(r.rr(5), len(r.text(r.rr(4)))))
            r.at("strcat", lambda: r.cstring(r.rr(3), r.text(r.rr(3)) + r.text(r.rr(4))))
            r.at("__as__12FEWideStringPCc", lambda: r.tracecall("clip", r.text(r.rr(4))))
            r.at("FindScript__C8FEObjectUl", lambda: r.rr(4))
            r.at("SetScript__8FEObjectP8FEScriptb", lambda: r.tracecall("hide", r.rr(4)))
            r.call("Update__7ListBox", OBJ)
            self.assertIn(("clip", "ABCD..."), r.trace)
            self.assertIn(("hide", hash_name("Hide")), r.trace)
            self.assertIn(("row", 0, hash_name("Highlight")), r.trace)
            self.assertIn(("row", 1, hash_name("Hide")), r.trace)
            self.assertEqual(r.rd(BUTTON + 28), 0x400000)

            # An unordered first width enters the loop. An unordered second width ends it.
            r.trace.clear()
            r.at("GetRenderedSize__5CFontPCcRfT2", lambda: r.wf(r.rr(5), float("nan")))
            r.call("Update__7ListBox", OBJ)
            self.assertIn(("clip", "ABCDEFGHI..."), r.trace)
