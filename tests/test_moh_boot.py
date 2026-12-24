"""GR8E69 Moh3.cpp probes with stubbed disc, video and input services."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native, trace

LOADER, BUFFER = 0x10100000, 0x10101000


@unittest.skipUnless(ppc.Uc, "Install Unicorn for PowerPC probes")
class BootRecovery(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def pair(self, unit, probe):
        path = native(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        result = probe(Run())
        self.assertEqual(result, probe(Run(path)))
        return result

    def test_main_intro(self):
        def run(r):
            profile, card = 0x10200000, 0x10300000
            r.wr(addr("g_GameSettings"), profile)
            r.wr(profile + 0x31664, (mission << 24) | (level << 16))
            r.wr(addr("g_hMemoryCard"), 0)
            r.wr(card, 1)
            r.wr(LOADER + 84, valid, resume)
            r.wr(addr("g_pScreen"), BUFFER)
            r.wr(BUFFER + 100, BUFFER + 256)
            r.slot(BUFFER + 256, 48, lambda: r.tracecall("clear", r.rr(4)))
            r.at("Instance__9MohLoader", lambda: LOADER)
            r.at("Alloc__11CMemoryCard", lambda: r.wr(r.rr(3), card) or r.rr(3))
            for name in ("__main", "ClearReturningFlag__11MohLoaderGc", "InitRomFont__Fv", "InitCORE__Fv",
                         "RestoreCheats__Fv", "GetLoadImageFileName__FPciiii", "strncpy", "GcDisplayLoadingScreen__FPCc",
                         "MEM_totalunused", "MEM_largestunused", "LUAInit__Fv", "InitAILuaInterface__Fv",
                         "DisableBackground__14CSaveGamePopup", "DrawScreensFull__13CStaticScreen",
                         "DrawScreens__13CStaticScreen", "InitClass__16CMemoryCardPopup"):
                trace(r, name)
            trace(r, "OnStartup__11CMemoryCard", 1)
            trace(r, "StartLoading__13CStaticScreenii10ELanguagesb", 5)
            trace(r, "SetCurrentMissionAndLevel__13CGameSettingsUiUi", 3)
            r.at("DrawLoadingProgress__13CStaticScreenfPc", lambda: r.tracecall("progress", r.fr(1), r.text(r.rr(4))))
            r.rw(1, 0x10ff0000)
            # Stop before level selection. The remainder of main needs the game loop.
            stop = addr("CurrentLevelIsShell__C13CGameSettings")
            r.u.emu_start(addr("main"), stop, count=600)
            self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_PC), stop)
            self.assertEqual(r.rd(addr("g_hMemoryCard")), card)
            self.assertEqual(r.rd(card), 1)
            return r.trace, r.rd(addr("g_StaticScreen") + 84)

        cases = [(0, 0, 0, 0), (0, 1, 1, 16), (1, 0, 1, 1),
                 (1, 1, 5, 4), (1, 0, 5, 16), (2, 0, 2, 1)]
        for valid, resume, mission, level in cases:
            with self.subTest(valid=valid, resume=resume, mission=mission, level=level):
                events, intro = self.pair("moh_main", run)
                cold = valid != 1 and not resume
                self.assertEqual(intro, int(cold))
                missions = [e[2:] for e in events if e[0].startswith("SetCurrentMission")]
                self.assertEqual(missions, [(1, 16)] if cold else [])
                self.assertIn(("OnStartup__11CMemoryCard", 0x10300000), events)
                full = valid == 1 and mission in (1, 5) and level != 16
                self.assertEqual(("DrawScreensFull__13CStaticScreen",) in events, full)
                self.assertEqual(events.count(("GcDisplayLoadingScreen__FPCc",)), 0 if valid == 1 else 2)

    def test_main_profile_volumes(self):
        # Enter the independent block after controller setup. ClearTimer changes
        # the current settings so a profile fetched too early would be stale.
        def run(r):
            settings = 0x10200000
            r.wr(addr("g_GameSettings"), 0x10300000)
            r.u.mem_write(settings + 0x321e0, bytes([player, 0, 0, 0]))
            for i in range(4):
                r.wf(settings + 4 + 0xc598 * i + 0x14, i + 0.25, i + 0.75)
            trace(r, "PlayDemoMovie_Reset__Fv")
            r.at("ClearTimer__Fv", lambda: r.wr(addr("g_GameSettings"), settings))
            r.rw(1, 0x10ff0000)
            stop = addr("SoundSetVolumes__Fff")
            r.u.emu_start(addr("main") + 0x584, stop, count=60)
            self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_PC), stop)
            self.assertEqual(r.rd(addr("g_GameFlow")), 1)
            return r.fr(1), r.fr(2)

        for player in range(4):
            with self.subTest(player=player):
                self.assertEqual(self.pair("moh_main", run), (player + 0.25, player + 0.75))

    def test_module(self):
        def run(r):
            attempts = iter([-1, 7, 8])
            opened = iter([0, 1])
            close = iter([0, 0, 1])
            reads = iter([20, 64])

            def read():
                target, length, offset = (r.rr(i) for i in (4, 5, 6))
                r.tracecall("read", length, offset)
                if length == 4096:
                    self.assertEqual(target % 32, 0)
                    r.wr(target + 24, 0x80001100, 64)
                    r.wr(target + 44, 1 << 16)
                    r.wr(target + 68, 4096, BUFFER, 0, 40, 72)
                    return length
                self.assertEqual(target, BUFFER)
                return next(reads)

            def finish():
                result = next(close)
                r.tracecall("close", result)
                return result

            r.at("DVDConvertPathToEntrynum", lambda: next(attempts))
            r.at("DVDFastOpen", lambda: next(opened))
            r.at("DVDSafeRead__FP11DVDFileInfoPvii", read)
            r.at("DVDClose", finish)
            r.at("IsResetConsoleRequested__11MohLoaderGc", lambda: 0)
            trace(r, "memset", 3)
            trace(r, "DCFlushRangeNoSync", 2)
            trace(r, "ICInvalidateRange", 2)
            trace(r, "OSResetSystem", 3)
            for name in ("PPCSync", "VISetBlack", "VIFlush", "VIWaitForRetrace", "PAD_restore",
                         "MEM_restore", "GXAbortFrame", "SetReturningFlag__11MohLoaderGc"):
                trace(r, name)
            r.callback(0x80001100, lambda: r.tracecall("entry"))
            r.call("LoadModule__11MohLoaderGcPCc", LOADER, BUFFER)
            return r.trace

        self.assertEqual(self.pair("moh_load_module", run), [
            ("close", 0), ("close", 0), ("read", 4096, 0), ("memset", BUFFER, 0, 72),
            ("read", 64, 4096), ("read", 64, 4096), ("DCFlushRangeNoSync", BUFFER, 96),
            ("ICInvalidateRange", BUFFER, 96), ("PPCSync",), ("close", 1), ("VISetBlack",),
            ("VIFlush",), ("VIWaitForRetrace",), ("PAD_restore",), ("MEM_restore",),
            ("GXAbortFrame",), ("VIWaitForRetrace",), ("OSResetSystem", 2, 0x80000000, 0),
            ("SetReturningFlag__11MohLoaderGc",), ("entry",),
        ])

    def test_reset_hold(self):
        def run(r):
            r.wr(0x800000f8, 4000000)
            r.wr(LOADER + 96, BUFFER + 128)
            r.slot(BUFFER + 128, 48, lambda: r.tracecall("invalidate", r.rr(3)))
            r.at("PAD_update", lambda: None)
            r.at("PAD_getdataptr", lambda: BUFFER + r.rr(3) * 12)
            r.at("OSGetTime", lambda: r.rw(4, ms * 1000) or 0)
            r.at("__divdi3", lambda: r.rw(4, r.rr(4) // r.rr(6)) or 0)
            trace(r, "RequestReset__11MohLoaderGc", 1)
            r.wr(BUFFER + 12, 0x16000000)
            for ms in (23, 523, 524):
                r.call("CheckForControllerReset__11MohLoaderGc", LOADER)
                if ms < 524:
                    self.assertEqual(r.trace, [])
            r.wr(BUFFER + 12, 0)
            r.call("CheckForControllerReset__11MohLoaderGc", LOADER)
            return r.trace, r.rd(addr("got_reset.9270") + 4)

        self.assertEqual(self.pair("moh_pad", run),
                         ([("invalidate", LOADER), ("RequestReset__11MohLoaderGc", LOADER)], 0))

    def test_resume_frame(self):
        def run(r):
            nesting = addr("g_beginEndNestLevel")
            r.wr(nesting, initial)
            r.wr(addr("_7CScreen.m_spScreen"), BUFFER)
            r.wr(BUFFER + 100, BUFFER + 256)
            r.slot(BUFFER + 256, 64, lambda: 0)
            r.slot(BUFFER + 256, 48, lambda: r.tracecall("clear", r.rr(4)))
            r.at("Get__Q24EAGL6Device", lambda: BUFFER + 512)
            r.at("GetCurrentRenderContext__CQ24EAGL6Device", lambda: BUFFER + 768)
            r.wr(BUFFER + 780, BUFFER + 1024)
            r.slot(BUFFER + 1024, 8, lambda: r.tracecall("begin"))
            r.slot(BUFFER + 1024, 16, lambda: r.tracecall("end"))
            r.at("WaitScreen__Fv", lambda: r.tracecall("wait", r.rd(nesting)))
            trace(r, "SOUND_PauseAll__Fb", 1)
            r.call("DiscErrorCleared__Fv")
            return r.trace, r.rd(nesting)

        for initial in (0, 2):
            middle = [("wait", initial or 1)] * 2
            if not initial:
                middle = [("begin",)] + middle + [("end",)]
            self.assertEqual(self.pair("moh_disc_resume", run),
                             ([("clear", 1)] + middle + [("clear", 0), ("SOUND_PauseAll__Fb", 0)], initial))

    def test_game_modes(self):
        def run(r):
            profile = 0x10200000
            r.wr(addr("g_GameSettings"), profile)
            r.wr(profile + 0x31664, (mission << 24) | (level << 16))
            r.wr(profile + 0x3201c, 0x03090000)
            r.wr(profile + 0x32074, flags)
            r.wr(profile + 0x321e8, 1)
            r.wr(addr("g_NumPlayers"), 4)
            r.wr(addr("g_bTeamDM"), 1)
            r.wr(addr("g_bInMultiplayerMode"), 0)
            r.wr(addr("g_bCoopMultiplayer"), 0)
            r.wr(LOADER + 96, BUFFER)
            r.slot(BUFFER, 8, lambda: r.tracecall("loader"))
            r.wr(BUFFER + 256, BUFFER + 512)
            r.slot(BUFFER + 512, 16, lambda: r.tracecall("game"))
            r.at("Instance__9MohLoader", lambda: LOADER)
            r.at("GetSingleton__4Game", lambda: BUFFER + 256)
            for name in (
                "DWI_getallocid", "DWI_setallocid", "SoundDisable__Fb", "InitREAL__Fv",
                "Init__7CScreen", "SetCurrent__11CScreenEAGL", "SetClear__11CScreenEAGLb",
                "MathLLAngleInit__Fv", "OSGetTick", "MathFunSRandom__FUi", "Init__13CGameSettings",
                "Init__13CInputManager", "SetKeymap__13CInputManagerUcP6KEYMAP",
                "Init__Q34EALA9Character9Animation", "Init__19GlobalColorModifierv",
                "InitClass__16CDrawContextEAGL", "InitClass__7CCamera", "InitClass__12CCompartmentP7CScreen",
                "InitClass__11CStaticMeshP7CScreen", "InitClass__7CSpriteP7CScreen",
                "InitClass__11CAnimObjectP7CScreen", "InitClass__13CPlayerObjectP7CScreenP7CCamera",
                "InitClass__7CSkyBox", "InitClass__17CProjectileBulletP7CScreen",
                "Init__10CPSManagerP7CScreenP6CScene", "InitClass__6CLightP6CScene",
                "InitClass__5CFontP7CScreen", "InitClass__14CSoldierObject", "Init__6CFader",
                "Init__16CDestructorQueue", "NightRunnerInit__Fv", "Init__13CStaticScreenP7CScreen",
                "TLT_Async_StartSystem__Fv", "GetSoundModeValue__13CGameSettingsi", "SoundInit__F10ESoundMode",
            ):
                r.at(name, lambda: 0)
            loading = iter([1, 0])
            r.at("TLT_Async_LoadSystem__Fv", lambda: next(loading))
            r.at("SetClearColor__7CScreenRC6CColor", lambda: r.tracecall("color", r.rd(r.rr(4))))
            trace(r, "SYNCTASK_run", 1)
            trace(r, "THREAD_yieldticks", 1)
            r.call("InitCORE__Fv")
            modes = [r.rd(addr(s)) for s in ("g_NumPlayers", "g_bInMultiplayerMode", "g_bCoopMultiplayer",
                                             "g_bTeamDM", "g_bBotsActive", "g_levelWeaponSetID")]
            return modes, r.rd(profile + 0x321e8), r.trace

        for mission, level, flags, expected, single in (
            (1, 16, 0x48000000, [4, 0, 0, 1, 0, 9], 1),
            (1, 2, 0x41000000, [3, 1, 0, 1, 1, 9], 0),
            (1, 2, 0x08000000, [2, 0, 1, 0, 0, 9], 0),
            (2, 1, 0x08000000, [1, 0, 0, 0, 0, 9], 1),
            (4, 1, 0x48000000, [3, 1, 0, 0, 1, 9], 0),
        ):
            self.assertEqual(self.pair("moh_init_core", run), (expected, single, [
                ("loader",), ("color", 255), ("game",), ("SYNCTASK_run", 0), ("THREAD_yieldticks", 0),
            ]))

    def test_restart(self):
        def run(r):
            profile = 0x10200000
            r.wr(addr("g_GameSettings"), profile)
            r.wr(profile, 5)
            r.wr(profile + 0x31664, 0x01020200)
            r.wr(addr("g_GameFlow"), 0, 0, 0, 1)
            r.wr(addr("g_hMemoryCard"), BUFFER)
            r.wr(BUFFER, refs, BUFFER + 512)
            r.slot(BUFFER + 512, 8, lambda: r.tracecall("release", r.rr(4)))

            def filename():
                r.tracecall("filename", *(r.rr(i) for i in range(4, 11)))
                r.cstring(r.rr(3), "loading")

            def copy():
                r.cstring(r.rr(3), r.text(r.rr(4)))
                return r.rr(3)

            r.at("BuildLoadingScreenFileName__FPcibN22iii", filename)
            r.at("Instance__9MohLoader", lambda: LOADER)
            r.at("strncpy", copy)
            trace(r, "VMQuit")
            trace(r, "DVDConvertPathToEntrynum", 0, 7)
            r.at("DVDFastOpen", lambda: r.wr(r.rr(4) + 52, 35) or 1)
            r.at("DWI_allocalign", lambda: BUFFER + 1024)
            r.at("DVDSafeRead__FP11DVDFileInfoPvii", lambda: r.rr(5))
            trace(r, "DVDClose")
            trace(r, "ShutdownCORE__Fv")
            trace(r, "LoadModule__11MohLoaderGcPCvUl", 3)
            r.call("RestartGame__Fv")
            return r.text(LOADER + 4), r.rd(addr("g_hMemoryCard")), r.rd(BUFFER), r.trace

        for refs in (1, 2):
            expected = [("filename", 1, 1, 0, 0, 1, 2, 5), ("VMQuit",)]
            if refs == 1:
                expected.append(("release", 3))
            expected.extend([("DVDConvertPathToEntrynum",), ("DVDClose",), ("ShutdownCORE__Fv",),
                             ("LoadModule__11MohLoaderGcPCvUl", LOADER, BUFFER + 1024, 64)])
            self.assertEqual(self.pair("moh_restart", run), ("loading", 0, refs - 1, expected))

    def test_error_message(self):
        def run(r):
            r.wr(addr("_7CScreen.m_spScreen"), BUFFER)
            r.wr(addr("_7CScreen.m_sWidth"), 704)
            r.wr(addr("_7CScreen.m_sHeight"), 480)
            r.wr(addr("_7CScreen.m_sVideoMode"), mode)
            r.wr(addr("g_beginEndNestLevel"), 1)
            r.wr(BUFFER + 100, BUFFER + 256)
            r.slot(BUFFER + 256, 64, lambda: 1)
            r.slot(BUFFER + 256, 48, lambda: r.tracecall("clear", r.rr(4)))
            r.at("Get__Q24EAGL6Device", lambda: BUFFER + 512)
            r.at("GetCurrentRenderContext__CQ24EAGL6Device", lambda: BUFFER + 768)
            r.at("NewViewPort__Q24EAGL17RenderContextBase", lambda: BUFFER + 1024)
            for name in ("EnableMotionBlur__Q24EAGL22RenderContextExtensionfb",
                         "SetViewMatrix__Q24EAGL8ViewPortRC7MATRIX4", "SetShape__Q24EAGL8ViewPortffffff",
                         "SetOrthographicScreenSpace__Q24EAGL8ViewPortff", "BeginView__Q24EAGL8ViewPort",
                         "ClearViewPort__Q24EAGL8ViewPortQ24EAGL10ClearFlags", "__Q24EAGL12GeoPrimState",
                         "Use__CQ24EAGL21GeoPrimStateExtension", "GXSetProjection", "GXSetCurrentMtx",
                         "ResetToDefault__Q24EAGL8TevStage", "EndView__Q24EAGL8ViewPort", "WaitScreen__Fv",
                         "Update__13CInputManagerf", "_._Q24EAGL12GeoPrimState"):
                r.at(name, lambda: 0)
            r.at("BuildScale__Q24EAGL9Transformffff", lambda: r.tracecall("scale", round(r.fr(1), 4)))
            r.at("C_MTXOrtho", lambda: r.tracecall("bounds", r.fr(3), r.fr(4)))
            trace(r, "DrawMessage__FiiPCc", 3)
            r.at("DeleteViewPort__Q24EAGL17RenderContextBasePQ24EAGL8ViewPort",
                 lambda: r.tracecall("delete", r.rr(4)))
            r.at("GetNumPorts__C14CDeviceManager", lambda: 2)
            r.at("SetFeedback__13CInputManagerUcUcUcff", lambda: r.tracecall("stop", r.rr(4)))
            trace(r, "SOUND_PauseAll__Fb", 1)
            r.call("TEMP_DisplayMessage__FPCcN30", 10, 11, 12, 13)
            return r.trace

        for mode in (0, 1):
            expected = [("clear", 0)]
            if mode:
                expected.extend([("scale", 1.1), ("bounds", 22.0, 682.0)])
            expected.extend(("DrawMessage__FiiPCc", 704, 196 + i * 36, 10 + i) for i in range(4))
            expected.extend([("delete", BUFFER + 1024), ("stop", 0), ("stop", 1),
                             ("SOUND_PauseAll__Fb", 1), ("clear", 1)])
            self.assertEqual(self.pair("moh_message", run), expected)
