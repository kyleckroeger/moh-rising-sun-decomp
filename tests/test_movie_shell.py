"""Original and isolated native GR8E69 movies, shell startup, save and time-scale behavior."""

import math
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run


ROOT = Path(__file__).resolve().parents[1]
OBJ, DATA, CORE = 0x10030000, 0x10040000, 0x10100000
ENGINE, FONT, TABLE, FRAME = 0x10200000, 0x10300000, 0x10400000, 0x10500000
VIDEO = "_7CScreen.m_sVideoMode"
DISPLAY = "Draw__Q24RCMP11VD_SUBTITLEPQ24EAGL12DrawTexturedPQ24RCMP11AV_SUBTITLE"


def addr(name):
    return ppc.symbols[name]["address"]


def blank(r, *names):
    for name in names:
        r.at(name, lambda: None)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class MovieShellTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def machines(self, unit):
        path = ROOT / "build/reconstruction/units" / unit
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        for candidate in (None, path):
            with self.subTest(unit=unit, native=bool(candidate)):
                r = Run(candidate)
                r.wr(addr("g_GameSettings"), CORE)
                yield r

    def test_player_profile_reset(self):
        path = ROOT / "build/reconstruction/units/profile_total_reset"
        if not (path / "compiled.elf").exists():
            self.skipTest("Build the profile reset unit first")

        def reset(candidate, sku, language, stereo):
            r = Run(candidate)
            r.wr(addr("g_GameSettings"), CORE)
            r.wr(addr("g_GameSettings") + 0xb0, sku)
            r.wr(CORE, language)
            r.u.mem_write(OBJ - 4, b"\xa5" * (0xc598 + 8))
            r.u.mem_write(addr("g_cheats"), b"\x7f" * 56)
            r.at("OSGetSoundMode", lambda: stereo)
            r.at("TotalReset__9SSaveData", lambda: r.tracecall("save", r.rr(3) - OBJ))
            r.at("Reset__12SPlayerStats", lambda: r.tracecall("stats", r.rr(3) - OBJ))

            def copy():
                dst, src, length = (r.rr(i) for i in (3, 4, 5))
                self.assertEqual((dst - OBJ, src, length), (0xc3c0, 0x802ac2e8, 17))
                self.assertEqual(r.text(src), "DEFAULT")
                r.u.mem_write(dst, r.text(src).encode().ljust(length, b"\0"))
                return dst

            r.at("strncpy", copy)
            r.call("TotalReset__14SPlayerProfile", OBJ)
            saves = [("save", 0x6c + i * 2388) for i in range(20)]
            stats = [("stats", base + i * 100) for i in range(11) for base in (0xbafc, 0xbf68)]
            self.assertEqual(r.trace, saves + stats)
            self.assertEqual(r.u.mem_read(addr("g_cheats"), 56), bytes(56))
            self.assertEqual(r.u.mem_read(OBJ + 0xc3c0, 17 * 17), b"DEFAULT".ljust(289, b"\0"))
            self.assertEqual(r.u.mem_read(OBJ + 28, 1)[0], 0 if stereo else 2)
            self.assertEqual(r.rd(OBJ + 44) >> 31, int(sku == 1 and language != 0))
            self.assertEqual((r.rd(OBJ - 4), r.rd(OBJ + 0xc598)), (0xa5a5a5a5,) * 2)
            return r.u.mem_read(OBJ, 0xc598)

        for args in [(1, 0, 0), (1, 2, 1), (0, 2, 0), (1, -1, 1)]:
            with self.subTest(settings=args):
                self.assertEqual(reset(None, *args), reset(path, *args))

    def test_subtitle_files(self):
        for r in self.machines("shell_rcmpplayer"):
            r.wr(OBJ + 8, 1)
            r.wr(OBJ + 268, 4)
            r.wr(addr(VIDEO), 1)
            r.wr(addr("s_iMemClass"), 5)
            r.wr(addr("_4RCMP.rcmp_sys"), r.callback(0x80001200, lambda: TABLE), 0, 7)
            for offset, text in [(12, "text"), (76, "font"), (204, "index")]:
                r.cstring(OBJ + offset, text)
            files = {"text": DATA, "font": FONT}
            r.at("TLT_FileExists__FPCc", lambda: r.text(r.rr(3)) in files)
            r.at("DWI_setclassid", lambda: r.tracecall("heap", r.rr(3)) or 3)

            def load():
                if r.rr(4):
                    r.wr(r.rr(4), 48)
                name = r.text(r.rr(3))
                r.tracecall("load", name, r.rr(5))
                return files[name]

            r.at("TLT_LoadFileNormal__FPCcPii", load)
            r.at("FONT_create", lambda: FONT + 100)
            blank(r, "__Q24RCMP17AV_SUBTITLE_ARRAY", "__Q24RCMP11VD_SUBTITLE", "LOCALE_create")
            r.at("Init__Q24RCMP17AV_SUBTITLE_ARRAYPvUi",
                 lambda: r.tracecall("table", r.rr(3), r.rr(4), r.rr(5)))
            r.at("WhichLanguageColumn__12CMoviePlayeri", lambda: 2)
            r.at("LOCALE_setstate", lambda: r.tracecall("language", r.rr(5)))
            r.at("DWI_alloc", lambda: ENGINE)
            r.at("Init__Q24RCMP11VD_SUBTITLEPvbP4FONTT1PQ24RCMP17AV_SUBTITLE_ARRAY",
                 lambda: r.tracecall("display", *(r.rr(i) for i in range(3, 9))))
            r.at("SetScale__Q24RCMP11VD_SUBTITLEff",
                 lambda: r.tracecall("scale", round(r.fr(1), 2), round(r.fr(2), 2)))
            r.at("DWI_free", lambda: r.tracecall("free", r.rr(3)))
            setup = "SetupSubtitle__12CMoviePlayer"
            self.assertEqual(r.call(setup, OBJ), 0)
            self.assertEqual(r.trace, [])
            files["index"] = FRAME
            self.assertEqual(r.call(setup, OBJ), 1)
            self.assertEqual(r.trace, [
                ("heap", 5), ("load", "text", 5), ("load", "font", 5), ("load", "index", 7),
                ("table", TABLE, FRAME, 48), ("language", 2),
                ("display", ENGINE, DATA, 1, FONT + 100, 0, TABLE), ("scale", 0.76, 1.15),
                ("free", FRAME), ("heap", 3),
            ])

    def test_movie_subtitle_time(self):
        for r in self.machines("shell_rcmpplayer"):
            get = "GetSubtitle__12CMoviePlayer"
            self.assertEqual(r.call(get, OBJ), 0)
            r.wf(OBJ + 316, 100.5)
            r.wr(OBJ + 320, TABLE)
            r.at("FindSubtitle__Q24RCMP17AV_SUBTITLE_ARRAYUi", lambda: r.rr(4))
            for mode, result in [(0, 100), (1, 120)]:
                r.wr(addr(VIDEO), mode)
                self.assertEqual(r.call(get, OBJ), result)

    def test_movie_skip_and_viewport_balance(self):
        for r in self.machines("shell_rcmpplayer"):
            player, context, display, view = DATA, 0x10600000, 0x10610000, 0x10620000
            r.wr(addr("_4RCMP.rcmp_sys"), r.callback(0x80001200, lambda: player), 0, 7)
            r.wr(addr("g_beginEndNestLevel"), 1)
            r.wr(addr(VIDEO), 0)
            r.wf(CORE + 24, 0.5)
            r.wr(context + 12, TABLE)
            r.wr(display + 4, TABLE + 100)
            r.wr(FRAME + 4, FRAME + 32)
            r.wr(FRAME + 36, (320 << 16) | 200)
            r.slot(TABLE, 8, lambda: r.tracecall("begin"))
            r.slot(TABLE, 16, lambda: r.tracecall("end"))
            r.slot(TABLE, 24, lambda: r.wf(r.rr(4), 640, 480))
            r.slot(TABLE + 100, 16, lambda: r.tracecall("position", r.fr(1), r.fr(2)))
            r.slot(TABLE + 100, 24, lambda: r.tracecall("scale", r.fr(1), r.fr(2)))
            r.slot(TABLE + 100, 32, lambda: r.tracecall("frame", r.rr(4)))
            r.slot(TABLE + 100, 48, lambda: r.tracecall("complete"))
            r.at("DWI_setclassid", lambda: 9)
            r.at("Get__Q24EAGL6Device", lambda: ENGINE)
            r.at("GetCurrentRenderContext__CQ24EAGL6Device", lambda: context)
            r.at("NewViewPort__Q24EAGL17RenderContextBase", lambda: view)
            r.at("GetFirstFrame__Q24RCMP9AV_PLAYERUii", lambda: r.tracecall("delay", r.rr(5)) or FRAME)
            r.at("SetVol__Q24RCMP9AV_PLAYERUi", lambda: r.tracecall("volume", r.rr(4)))
            r.at("EAGL_VD_create__4RCMPPQ24RCMP7DECODERPQ24RCMP5FRAMEPQ24EAGL6DevicePQ24EAGL13RenderContext",
                 lambda: display)
            r.at("IsTimeForDecode__Q24RCMP9AV_PLAYER", lambda: 1)
            r.at("GetFrame__Q24RCMP9AV_PLAYERf", lambda: 0)
            r.at("DeleteViewPort__Q24EAGL17RenderContextBasePQ24EAGL8ViewPort",
                 lambda: r.tracecall("delete", r.rr(4)))
            blank(r, "__Q24EAGL12DrawTextured", "Init__Q24EAGL12DrawTextured",
                  "SetViewMatrix__Q24EAGL8ViewPortRC7MATRIX4", "SetShape__Q24EAGL8ViewPortffffff",
                  "SetOrthographicScreenSpace__Q24EAGL8ViewPortff",
                  "__Q24RCMP9AV_PLAYERPCciT1iQ34RCMP9AV_PLAYER9LOAD_ENUMQ34RCMP9AV_PLAYER10SOUND_ENUM",
                  "STREAM_setgreedylevel", "Pause__Q24RCMP9AV_PLAYER", "SetSpeed__12CMoviePlayerf",
                  "UnPause__Q24RCMP9AV_PLAYER", "SetSubtitle__Q24RCMP9AV_PLAYERPQ24RCMP17AV_SUBTITLE_ARRAY",
                  "BeginView__Q24EAGL8ViewPort", "ClearViewPort__Q24EAGL8ViewPortQ24EAGL10ClearFlags",
                  "EndView__Q24EAGL8ViewPort", "SYNCTASK_run", "THREAD_yieldticks", "_._Q24EAGL12DrawTextured")
            callback = r.callback(0x80001204, lambda: r.tracecall("skip", r.rr(3)) or 0)
            play = "Play__12CMoviePlayerPcPFP12CMoviePlayer_b"
            self.assertEqual(r.call(play, OBJ, FONT, callback), 0)
            self.assertEqual(r.trace, [
                ("delay", 33), ("volume", 63), ("position", 0.0, 40.0), ("scale", 2.0, 2.0),
                ("end",), ("begin",), ("frame", FRAME), ("end",), ("skip", OBJ), ("complete",),
                ("begin",), ("delete", view),
            ])
            self.assertEqual(r.rd(addr("g_beginEndNestLevel")), 1)

    def test_subtitle_layout(self):
        for r in self.machines("ea_subtitle_draw"):
            r.wr(OBJ + 16, TABLE, FONT, 0)
            r.wr(FONT + 32, 0x12345678)
            r.wf(FONT + 56, 3, 4)
            r.wr(DATA, 10, 20, 100, 50)
            r.wr(DATA + 24, 2, 4, 0, 0xFF112233, FRAME, DATA + 100, DATA + 200)
            r.at("GetPos__Q24RCMP11VD_SUBTITLEPfT1", lambda: r.wf(r.rr(4), 5, 6))
            r.at("GetScale__Q24RCMP11VD_SUBTITLEPfT1", lambda: r.wf(r.rr(4), 1, 2))
            r.at("floorf", lambda: r.fw(1, math.floor(r.fr(1))))
            r.call(DISPLAY, OBJ, ENGINE, 0)
            for wide, suffix in [(0, "a"), (1, "w")]:
                r.wr(OBJ + 40, wide)
                r.at("FONT_getrect" + suffix, lambda: r.wf(r.rr(5), 2, 3, 21, 12))
                r.at("FONT_drawtext" + suffix, lambda: r.tracecall(
                    "text", r.rr(4), r.fr(1), r.fr(2), r.rd(FONT + 32), r.rf(FONT + 56, 2)))
                r.call(DISPLAY, OBJ, ENGINE, DATA)
                self.assertEqual(r.trace[-1], ("text", DATA + 200, 56, 117, 0x112233FF, (1, 2)))
                self.assertEqual(r.rf(FONT + 56, 2), (3, 3))
                self.assertEqual(r.rd(FONT + 32), 0x12345678)

    def test_slow_moh(self):
        for r in self.machines("shell_slow_moh"):
            r.at("MathFunClamp__H1Zf_X01X01X01_X01",
                 lambda: r.fw(1, max(r.fr(2), min(r.fr(1), r.fr(3)))))
            r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b",
                 lambda: r.tracecall("event", r.rr(3), r.rr(4), r.rr(6), r.rr(7)))
            r.wr(addr("g_pSlowMohBSObject"), TABLE)
            for i, f in enumerate([2, 3, 4, 0.5], 1):
                r.fw(i, f)
            r.call("SlowMOH_Start__FffffP8BSObject", OBJ)
            for elapsed, scaled in [(2, 1.5), (4, 2), (3, 1.875), (1, 1)]:
                r.wf(DATA, elapsed)
                r.call("SlowMOH_Update__FRf", DATA)
                self.assertEqual(r.rf(DATA, 1), (scaled,))
            r.call("SlowMOH_Stop__Fv")
            self.assertEqual(r.trace, [("event", who, 115, who, 0) for who in (TABLE, OBJ)])
            self.assertEqual(r.rd(addr("g_pSlowMohBSObject")), 0)

    def test_save_response(self):
        for r in self.machines("shell_GameSettingsSave"):
            pending, paused = OBJ + 0xC0, addr("g_PauseScreen") + 16
            r.at("StoreSaveData__13CGameSettingsb", lambda: r.tracecall("soft", r.rr(4)))
            r.at("Instance__22CSaveGameKeyboardPopup", lambda: DATA)
            r.at("CreateName__22CSaveGameKeyboardPopup", lambda: r.wr(CORE + 48, 0x04000000))
            r.at("PushSaveScreen__10CPauseMenu", lambda: r.tracecall("save"))
            save = "PerformSavePointResponse__13CGameSettings"
            r.wr(pending, 1, 0)
            r.wr(paused, 1)
            r.call(save, OBJ)
            self.assertEqual((r.rd(pending), r.trace), (1, []))
            r.wr(paused, 0)
            r.call(save, OBJ)
            self.assertEqual((r.rd(pending), r.trace), (0, [("save",)]))
            r.wr(pending, 1, 1)
            r.call(save, OBJ)
            self.assertEqual((r.rd(pending), r.rd(pending + 4)), (0, 0))
            self.assertEqual(r.trace[-1], ("soft", 1))

    def test_sku_and_difficulty(self):
        for r in self.machines("settings_sku"):
            r.at("SetSection__11CConfigFilePCc", lambda: r.tracecall("section", r.text(r.rr(4))))
            r.at("strcasecmp", lambda: int(r.text(r.rr(3)).lower() != r.text(r.rr(4)).lower()))
            r.at("DebugMsg__FPCce", lambda: r.tracecall("warning"))
            for sku, result in [("Tw", 6), ("JP", 7), ("invalid", 0)]:
                r.at("AsString__11CConfigFilePCcPci", lambda: r.cstring(r.rr(5), sku))
                r.call("SetSkuType__13CGameSettingsR11CConfigFile", OBJ, DATA)
                self.assertEqual(r.rd(OBJ + 176), result)
            self.assertEqual(r.trace, [("section", "game")] * 3 + [("warning",)])
        for r in self.machines("shell_GameSettingsUnlocks"):
            r.u.mem_write(CORE + 0x321E0, bytes([1, 3]))
            settings = addr("g_GameSettings")
            r.call("Set_currentDifficulty__13CGameSettingsUc", settings, 4)
            r.wr(addr("g_bCoopMultiplayer"), 1)
            r.call("Set_currentDifficulty__13CGameSettingsUc", settings, 2)
            self.assertEqual(r.u.mem_read(CORE + 0xC598 + 21, 1), b"\4")
            for player in range(4):
                self.assertEqual(r.u.mem_read(CORE + player * 0xC598 + 0xBF68, 1)[0],
                                 2 if player in (1, 3) else 0)

    def test_shell_controller_restore(self):
        for r in self.machines("frontend_shellManager"):
            sh = addr("g_Shell")
            r.wr(addr("g_GameFlow") + 4, 1)
            r.wr(addr("_7CScreen.m_sWidth"), 640)
            r.wr(addr("_7CScreen.m_sHeight"), 480)
            r.wf(addr("g_fAuthoredWidth"), 640)
            r.wf(addr("g_fAuthoredHeight"), 480)
            r.wr(addr("g_LanguageDir"), FONT)
            r.wr(CORE + 0x32074, 0x08000000)
            r.u.mem_write(CORE + 0x3201C, bytes([2]))
            r.u.mem_write(CORE + 0x321E0, bytes([1, 0]))
            for i, port in enumerate([2, 3]):
                r.u.mem_write(CORE + 0x32033 + 20 * i, bytes([port]))
            allocs = iter([ENGINE, DATA, FRAME, TABLE, OBJ])
            r.at("DWI_alloc", lambda: next(allocs))
            blank(r, "BuildScale__Q24EAGL9Transformffff", "AppendTranslate__Q24EAGL9Transformfff",
                  "__7FEngine", "__12ShellFactory", "__11ShellLoader", "Startup__12ShellFactory",
                  "Startup__11ShellLoader", "__11FELocalizer", "__10CUnplugged", "Init__10CUnplugged",
                  "SetExecution__7FEngineb", "ResetActiveControllerIndicies__12ShellManager",
                  "ResetCoopJoinInfo__12ShellManagerSc")
            r.at("CurrentLevelIsShell__C13CGameSettings", lambda: 1)
            r.at("WasLastGameSinglePlayer__13CGameSettings", lambda: 0)
            r.at("InitLocalizer__12ShellManagerPCcT1", lambda: r.tracecall("locale", r.text(r.rr(4)), r.rr(5)))
            r.at("SetNumberJoyPads__12ShellManagerUc", lambda: r.tracecall("count", r.rr(4)))
            r.at("SetController__13CInputManagerUcSc", lambda: r.tracecall("port", r.rr(4), r.rr(5)))
            r.at("QueuePackagePush__7FEnginePCcP9FEPackageUl", lambda: r.tracecall("push", r.rr(4), r.rr(6)))
            self.assertEqual(r.call("Startup__12ShellManagerPc", sh, DATA), 0)
            self.assertEqual(r.trace, [("locale", "shell.loc", FONT), ("count", 2),
                                       ("port", 0, 3), ("port", 1, 2), ("push", DATA, 255)])
            self.assertEqual(r.rd(ENGINE + 288), sh)
            self.assertEqual(r.u.mem_read(CORE + 0x321E5, 1), b"\3")

    def test_shell_nested_label(self):
        for r in self.machines("frontend_shellManagerScreens"):
            r.wr(OBJ + 64, ENGINE)
            r.wr(OBJ + 76, TABLE)
            r.wr(DATA + 24, 5)
            r.wr(DATA + 92, FRAME)
            r.wr(FRAME + 24, 2)
            r.wr(FRAME + 88, FONT)
            r.wr(TABLE, CORE)
            r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)))
            r.at("GetString__C11FELocalizerPCcUl", lambda: TABLE)
            r.at("__as__12FEWideStringPCs", lambda: r.tracecall("assign", r.rr(3), r.rr(4)))
            self.assertEqual(r.call("LocalizeObjects__12ShellManagerP8FEObject", OBJ, DATA), 0)
            self.assertEqual(r.trace, [("assign", FRAME + 96, CORE)])
            self.assertEqual(r.rd(FRAME + 28), 0x00400000)

    def test_render_context_initialization(self):
        for unit, ctor, offset, count in [
                ("frontend_shellManager", "__12ShellManager", 0xa0, 64),
                ("frontend_FengInterface", "__14CFengInterfaceP7FEngine", 0x60, 1)]:
            for r in self.machines(unit):
                blank(r, "__19CShellMovieSettings")
                r.at("__builtin_new", lambda: DATA)
                r.at("BuildIdentity__Q24EAGL9Transform", lambda: r.tracecall("identity", r.rr(3)))
                r.at("BuildScale__Q24EAGL9Transformffff",
                     lambda: r.tracecall("scale", r.fr(1), r.fr(2), r.fr(3), r.fr(4)))
                r.at("AppendTranslate__Q24EAGL9Transformfff",
                     lambda: r.tracecall("origin", r.fr(1), r.fr(2), r.fr(3)))
                for dim, size in [("Width", 640), ("Height", 480)]:
                    r.wr(addr("g_Screen" + dim), size if count == 64 else 0)
                    r.wr(addr("_7CScreen.m_s" + dim), size)
                    r.wf(addr("g_fAuthored" + dim), size / 2)
                r.call(ctor, OBJ, ENGINE)
                self.assertEqual(r.trace, [("identity", OBJ + offset + i * 96) for i in range(count)] +
                                 [("scale", 2, 2, 1, 1), ("origin", 320, 240, 0)])
                for i in range(64):
                    self.assertEqual(r.rf(OBJ + offset + i * 96 + 64, 4), (float(i < count),) * 4)

    def test_deleting_destructors(self):
        for unit, dtor, offset in [("frontend_shellManager", "_._12ShellManager", 0x28),
                                   ("frontend_FengInterfaceDraw", "_._14CFengInterface", 0x1874)]:
            for r in self.machines(unit):
                r.at("Shutdown__12ShellManager", lambda: r.tracecall("shutdown"))
                r.at("_._19CShellMovieSettings", lambda: r.tracecall("movie"))
                r.at("__builtin_delete", lambda: r.tracecall("free", r.rr(3)))
                r.wr(OBJ + offset + 4, DATA, 0)
                r.call(dtor, OBJ, 1)
                shutdown = [("shutdown",), ("movie",)] if unit == "frontend_shellManager" else []
                self.assertEqual(r.trace, shutdown + [("free", DATA), ("free", OBJ)])

    def test_pause_loop_transition(self):
        for present in (0, 1):
            for r in self.machines("pausemenu_processuievent"):
                r.wr(OBJ + 4, 1)
                r.wr(OBJ + 16, 5)
                r.wr(OBJ + 116, FONT)
                r.wr(addr("g_bDisableSound"), 1)
                r.wf(addr("g_frameDel"), 1.25)
                r.wr(ENGINE + 548, TABLE)
                r.wr(TABLE + 20, r.callback(0x80001200, lambda: r.tracecall("begin", r.rr(4))))
                r.wr(TABLE + 28, r.callback(0x80001240, lambda: r.tracecall("end")))
                blank(r, "SetRect__9CViewportffff", "Set__8CFrustumRC7CCameraR7CScreenR9CViewport",
                      "Transform__8CFrustumRC7CMatrix", "UpdateUnplugged__10CPauseMenu",
                      "DrawUnplugged__10CPauseMenu", "PerformPostDrawUpdates__12ShellManager",
                      "SYNCTASK_run", "SoundSync__Fv")
                r.at("Update__13CInputManagerf", lambda: r.tracecall("input", r.fr(1), r.rd(OBJ + 16)))
                r.at("HasScreen__12ShellManagerPCc", lambda: present if r.rr(4) == FONT else 0)
                r.at("Process__12ShellManagerUi", lambda: r.tracecall("process", r.rr(4)))
                r.at("Reset__10CPauseMenuPCcb", lambda: r.tracecall("reset", r.rr(4), r.rr(5)))
                r.at("GetOrthographicDrawContext__C11CScreenEAGL", lambda: ENGINE)
                r.at("Draw__12ShellManager", lambda: r.tracecall("draw"))

                def wait():
                    r.tracecall("wait")
                    if r.trace.count(("wait",)) >= 2:
                        r.wr(OBJ + 4, 0)

                r.at("WaitScreen__Fv", wait)
                r.call("DoGameloop__10CPauseMenuPCc", OBJ, DATA)
                frame = [("process", 25), ("begin", 0), ("draw",), ("end",), ("wait",)]
                intro = [("input", 1.25, 1)]
                after = [("process", 20)] * (5 * present) + [("reset", DATA, 1)]
                self.assertEqual(r.trace, intro + after + frame + intro + (after if present else []) + frame)
                self.assertEqual(r.rd(OBJ + 16), 5)
