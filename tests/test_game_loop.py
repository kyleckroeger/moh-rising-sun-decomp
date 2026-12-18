"""GR8E69 loading checks. Run original and rebuilt PowerPC with stubbed external calls."""

import json
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

EXACT = ppc.ROOT / "build/reconstruction/units"
SCREEN, WORLD, TABLE = 0x10020000, 0x10021000, 0x10022000
SETTINGS, PLAYER = 0x10030000, 0x10080000
FOREGROUND = "LoadLevelPlayMovie_ForegroundThread__Fv"
BACKGROUND = "LoadLevelPlayMovie_BackgroundThread__FR9ThreadJob"
SKIP = "MovieCallBack__FP12CMoviePlayer"
TICK = "LoadLevelPlayMovie_ForegroundThread_MovieCallBack__FP12CMoviePlayer"
PHASES = ["Phase02", "Phase03", "Phase04", "Phase05", "Phase08", "Phase09",
          "Phase06", "Phase07", "Phase10", "Animation", "Phase11"]


def addr(name):
    return ppc.symbols[name]["address"]


def byte(r, location, value):
    r.u.mem_write(location, bytes([value]))


def foreground(r, case):
    loop = addr("g_GameLoop")
    state, index, streaming, count = case
    r.wr(loop, index, 0)
    r.wr(loop + 16, state)
    r.wr(addr("g_pWorld"), WORLD)
    r.wr(WORLD, TABLE)
    r.wr(WORLD + 112, streaming)
    r.wf(WORLD + 312, 3.0)
    r.wr(WORLD + 316, count)
    r.slot(TABLE, 40, lambda: r.tracecall("world", r.rr(3), r.fr(1)))
    r.at("TLT_Async_Start__Fv", lambda: r.tracecall("start"))
    r.at("TLT_Async_PercentComplete__Fv", lambda: r.fw(1, 0.5))
    r.cstring(SCREEN, "level")
    r.at("TLT_Async_CurrentFilename__Fv", lambda: SCREEN)
    r.at("TLT_Async_Load__Fv", lambda: r.tracecall("load") or streaming)
    r.at("Gameloop_Progress__FfPc", lambda: r.tracecall(
        "progress", round(r.fr(1), 6), r.text(r.rr(3)) if r.rr(3) else None))
    if state == 3 and index == 1:
        # Exercise the other dispatch branch with a synthetic foreground entry.
        r.wr(addr("g_FixupCallbacks") + 8, 0)
        r.at("Gameloop_LoadLevel_Fixup_Phase03__Fv", lambda: r.tracecall("phase"))
    r.call(FOREGROUND)
    expected = {0: 1, 1: 2, 2: 2 if streaming else 3,
                3: 4 if index == 11 else 3, 4: 4 if streaming else 5, 5: 5}
    assert r.rd(loop + 16) == expected.get(state, 1)
    assert r.rd(loop) == index + int(state == 3 and index == 1)
    if state == 4 and streaming:
        assert r.trace == [("world", WORLD, 1.0),
                           ("progress", 0.9 if count else 0.8, "Compartments")]
    if state == 2:
        assert r.trace == [("progress", 0.3, "level"), ("load",)]
    return r.trace, r.rd(loop), r.rd(loop + 16)


def background(r, _):
    loop = addr("g_GameLoop")
    r.wr(loop, 0)
    r.wr(loop + 16, 3)
    for phase in PHASES:
        r.at("Gameloop_LoadLevel_Fixup_" + phase + "__Fv",
             lambda p=phase: r.tracecall(p, r.rd(loop)))

    def tick():
        r.tracecall("yield", r.rr(3))
        if r.rd(loop) == 11:
            r.wr(loop + 16, 5)

    r.at("THREAD_yieldticks", tick)
    r.call(BACKGROUND, SCREEN)
    assert r.trace[::2] == list(zip(PHASES, range(11)))
    assert r.trace[1::2] == [("yield", 20)] * 11
    return r.trace


def controllers(r, mode):
    r.wr(addr("g_bInMultiplayerMode"), int(mode == "multi"))
    r.wr(addr("g_bCoopMultiplayer"), int(mode == "coop"))
    r.wr(addr("g_NumPlayers"), 4)
    r.wr(addr("g_GameSettings"), SETTINGS)
    r.u.mem_write(SETTINGS + 0x321e0, bytes([2, 0, 3, 1]))
    for i, port in enumerate([255, 1, 3, 2]):
        byte(r, SETTINGS + 0x32033 + i * 20, port)
    r.at("SetController__13CInputManagerUcSc", lambda: r.tracecall("port", r.rr(4), r.rr(5)))
    r.at("SetKeymap__13CInputManagerUcP6KEYMAP",
         lambda: r.tracecall("keys", r.rr(4), r.rr(5) - addr("g_config_keymap")))
    r.at("InitControllerFromOptions__13CGameSettingsi", lambda: r.tracecall("options", r.rr(4)))
    r.call("Gameloop_SetupControllers__Fv")
    ports = {"multi": [0xffffffff, 1, 3, 2], "coop": [3, 0xffffffff], "solo": []}
    assert r.trace == [event for i, port in enumerate(ports[mode])
                       for event in (("port", i, port), ("keys", i, 256 * i), ("options", i))]
    return r.trace


def skip_movie(r, key):
    r.wr(PLAYER, int(key is not None))
    r.at(FOREGROUND, lambda: r.tracecall("tick"))
    r.at("Update__13CInputManagerf", lambda: r.tracecall("poll", r.fr(1)))
    r.at("GetNumDevices__C14CDeviceManager", lambda: 2)
    r.at("GetValue__C13CInputManagerUcUs", lambda: r.tracecall("key", r.rr(4), r.rr(5))
         or int(r.rr(4) == 1 and r.rr(5) == key))
    result = r.call(TICK, PLAYER)
    assert result == int(key not in (112, 119))
    if key is None:
        assert r.trace == [("tick",)]
    else:
        assert r.trace[:2] == [("tick",), ("poll", 1.0)]
        assert r.trace[-1] == ("key", 1, 112 if key == 112 else 119)
    return r.trace, result


def demo(r, case):
    count, intro, input_seen, enabled = case
    ticks, autoplay = addr("g_countTickPlayDemoMovie"), addr("g_autoPlayDemoMovie")
    flow = addr("g_GameFlow")
    r.wf(ticks, count)
    r.wf(autoplay, 0)
    r.wr(flow + 4, 1, 0, 0)
    r.wr(SCREEN + 0x54, intro)
    r.wr(addr("g_Shell") + 64, SETTINGS)
    r.wr(SETTINGS, enabled)
    r.at("GetInputAnyDevice__C13CInputManager", lambda: input_seen)
    r.at("PlayMovie__12ShellManagerP16_ShellMoviePathsb",
         lambda: r.tracecall("play", r.rr(4) - r.rr(3), r.rr(5)))
    r.at("Update__13CInputManagerf", lambda: r.tracecall("input", r.fr(1)))
    r.fw(1, 1.0)
    r.call("PlayDemoMovie_Update__FfP13CStaticScreen", SCREEN)
    if input_seen:
        assert r.rd(SCREEN + 0x54) == 0 and r.rf(ticks, 1)[0] == 0
    elif count == 5399 and intro == 2:
        assert r.rd(flow + 12) == 1 and r.rf(autoplay, 1)[0] == 1
    elif count >= 1799:
        assert r.trace == ([("play", 14920, 1), ("input", 1.0)] if enabled else [])
        assert r.rf(ticks, 1)[0] == 0
    return r.trace, r.rd(ticks), r.rd(autoplay), r.rd(flow + 12), r.rd(SCREEN + 0x54)


def intro_movie(r, case):
    settings = addr("g_GameSettings")
    kind, load, size, subtitles, status = case
    r.wr(settings, SETTINGS)
    r.wr(settings + 4980, load, size)
    r.wr(SETTINGS, 7)
    byte(r, SETTINGS + 0x321e0, 1)
    r.wr(SETTINGS + 4 + 0xc598 + 44, subtitles << 31)
    r.wr(SCREEN + 0x54, kind)
    r.wr(addr("g_pWorld"), WORLD)
    r.wr(PLAYER, TABLE)
    r.at("GetSingleton__4Game", lambda: PLAYER)
    r.slot(TABLE, 32, lambda: PLAYER + 128)
    r.at("Add__6ThreadPFR9ThreadJob_vPviT1T1",
         lambda: r.tracecall("job", r.rr(4), r.rr(6)))
    r.at("GetCurrentSavePointID__C13CGameSettings", lambda: int(status == "resume"))

    def paths():
        r.cstring(r.rr(4), "name.mov" if status != "plain" else "name")
        r.cstring(r.rr(5), "subtitle")
        r.cstring(r.rr(6), "timing")

    def extension():
        pos = r.text(r.rr(3)).rfind(chr(r.rr(4)))
        return r.rr(3) + pos if pos >= 0 else 0

    def borrow():
        r.tracecall("borrow", r.rd(r.rr(4)))
        r.wr(r.rr(4), 4096)
        return WORLD + 1024

    r.at("Gameloop_GetIntroMovieInfo__F15EPlayIntroMoviePcN21", paths)
    r.at("strrchr", extension)
    r.at("TLT_FileExists__FPCc", lambda: r.tracecall("exists", r.text(r.rr(3)))
         or int(status != "missing"))
    r.at("__12CMoviePlayer", lambda: r.wr(r.rr(3), 1))
    r.at("_._12CMoviePlayer", lambda: r.tracecall("destroy"))
    r.at("SetupSubtitle__12CMoviePlayerbPcN32i",
         lambda: r.tracecall("subs", r.rr(4), r.text(r.rr(5)), r.text(r.rr(8)), r.rr(9)))
    r.at("Borrow__12CWorldObjectRi", borrow)
    r.at("Return__12CWorldObject", lambda: r.tracecall("return"))
    r.at("Gameloop_WaitLoadLevelStart__FP13CStaticScreen", lambda: r.tracecall("start"))
    r.at("Gameloop_WaitLoadLevelDone__FP13CStaticScreenbPvi",
         lambda: r.tracecall("done", r.rr(4), r.rr(5), r.rr(6)))
    r.at("PlayMovie__12CMoviePlayerPviPcPFP12CMoviePlayer_b",
         lambda: r.tracecall("play", r.rd(r.rr(3)), r.rr(4), r.rr(5), r.rr(7)))
    r.call("Gameloop_LoadLevelPlayIntroMovie__FP13CStaticScreen", SCREEN)
    expected = [("job", addr(BACKGROUND), 0xfffffffd)]
    if status != "resume":
        expected.append(("exists", "name" if status == "plain" else "name.MAD"))
    if status in ("resume", "missing"):
        expected.append(("done", int(status == "resume"), 0, 0))
    else:
        during = kind in (1, 2) or (kind == 0 and load)
        if during:
            expected.append(("start",))
        if subtitles:
            expected.append(("subs", 0, "subtitle", "timing", 7))
        if size:
            expected.append(("borrow", size))
        heap = (WORLD + 1024, 4096) if size else (0, 0)
        play = ("play", int(kind not in (1, 2)), *heap, addr(TICK if during else SKIP))
        done = ("done", 1, *heap)
        expected.extend([play, done] if during else [done, play])
        if size:
            expected.append(("return",))
        expected.append(("destroy",))
    assert r.trace == expected, (r.trace, expected)
    return r.trace


def shutdown(r, saved):
    manifest = ppc.ROOT / "config/GR8E69/mainloop_shutdown.json"
    for name in json.loads(manifest.read_text())["externals"]:
        if ppc.symbols[name]["type"] == 2:
            r.at(name, lambda n=name: r.tracecall(n))
    r.at("GetCurrentSavePointID__C13CGameSettings", lambda: saved)
    r.at("SetCurrentCompartmentID__13CGameSettingsUii",
         lambda: r.tracecall("clear", r.rr(4), r.rr(5)))
    r.wr(addr("g_pWorld"), WORLD)
    r.wr(WORLD, TABLE)
    r.slot(TABLE, 16, lambda: r.tracecall("world", r.rr(4)))
    r.wr(addr("g_pPlayers"), PLAYER, 0)
    r.wr(addr("g_NumPlayers"), 2)
    r.wr(addr("g_bInMultiplayerMode"), 1)
    r.wr(PLAYER, TABLE + 64)
    r.wr(PLAYER + 0x10e0, TABLE + 128)
    r.slot(TABLE + 64, 16, lambda: r.tracecall("delete", r.rr(4)))
    r.slot(TABLE + 128, 24, lambda: r.tracecall("script", r.rr(3)))
    r.wr(addr("g_idSet"), 9, 8, 7, 6)
    r.wr(addr("g_pDrawContext"), SCREEN)
    r.call("Gameloop_Shutdown__Fv")
    ids = [r.rd(addr("g_idSet") + 4 * i) for i in range(4)]
    assert ids == ([9, 8, 7, 6] if saved else [0, 1, 2, 3])
    assert [t for t in r.trace if t[0] == "clear"] == (
        [] if saved else [("clear", i, 0) for i in range(4)])
    assert r.trace.index(("world", 3)) < r.trace.index(("script", PLAYER + 0x10e0))
    assert r.trace.index(("script", PLAYER + 0x10e0)) < r.trace.index(("delete", 3))
    for name in ("g_pWorld", "g_pPlayers", "g_pDrawContext"):
        assert not r.rd(addr(name))
    return r.trace, ids


def players(r, count):
    r.wr(addr("g_GameSettings"), SETTINGS)
    r.wr(addr("g_bInMultiplayerMode"), int(count > 0))
    r.wr(addr("g_bCoopMultiplayer"), 0)
    r.wr(addr("g_NumPlayers"), count or 1)
    r.wr(addr("_7CScreen.m_sWidth"), 640)
    r.wr(addr("_7CScreen.m_sHeight"), 480)
    for i in range(count):
        byte(r, SETTINGS + 0x32024 + i * 20, i + 10)
        byte(r, SETTINGS + 0x32034 + i * 20, 3 - i)
    r.at("Gameloop_Progress__FfPc", lambda: r.tracecall("progress", r.text(r.rr(3))))
    r.at("DWI_getallocid", lambda: SCREEN)
    r.at("DWI_setallocid", lambda: r.tracecall("scope", r.rr(3)))
    r.at("SetRect__9CViewportffff", lambda: r.tracecall(
        "rect", r.rr(3) - addr("g_mpViewports"), *(r.fr(i) for i in range(1, 5))))
    pool = iter(PLAYER + 0x2000 * i for i in range(count or 1))
    r.at("__nw__13CPlayerObjectUi", lambda: r.tracecall("size", r.rr(3)) or next(pool))
    r.at("__13CPlayerObject", lambda: r.rr(3))
    r.at("Init__13CPlayerObject", lambda: r.tracecall("init", r.rr(3)))
    r.at("RestartPlayer__FP13CPlayerObjectbUc", lambda: r.tracecall("restart", r.rr(5)))
    r.at("InitMultiplayer__13CPlayerObjectP13SMPPlayerDatab",
         lambda: r.tracecall("multi", r.rr(4) - SETTINGS))
    r.at("AddPlayer__6CSceneP13CPlayerObject", lambda: r.tracecall("add", r.rr(4)))
    r.at("BSSendMessage__FUsP8BSObjectP13TriggerObjectT1Pv",
         lambda: r.tracecall("message", r.rr(3)))
    r.at("GetCurrentSavePointID__C13CGameSettings", lambda: 8)
    r.at("FindPlayerStartTriggerAndCreatePlayer__FiUi",
         lambda: r.tracecall("start", r.rr(3), r.rr(4)))
    r.at("SetPerspective__7CCameraff", lambda: r.tracecall(
        "perspective", r.rr(3), r.fr(1), r.fr(2)))
    r.at("SetCamera__6CSceneP7CCamera", lambda: r.tracecall("camera", r.rr(4)))
    r.call("Gameloop_LoadLevel_Fixup_Phase07__Fv")
    if count:
        rects = [t for t in r.trace if t[0] == "rect"]
        assert len(rects) == 7 and rects[-1] == ("rect", 672, 0, 0, 640, 480)
        assert [r.rd(addr("g_mpViewports") + i * 112 + 24) for i in range(7)] == [0, 1, 0, 1, 2, 3, 0]
        assert ("message", 334) in r.trace
    else:
        assert ("start", 0, 8) in r.trace and ("camera", addr("g_camera")) in r.trace
    for i in range(count or 1):
        player = PLAYER + i * 0x2000
        assert r.rd(addr("g_pPlayers") + 4 * i) == player
        assert r.rd(player + 0x10dc) == i and r.rd(player + 0x1c50) == player
        assert r.rd(player + 0x10d8) == (i if count <= 2 else 3 - i)
        assert ("camera", player + 0x1150) in r.trace
        if count:
            assert ("restart", 10 + i) in r.trace
            assert ("multi", 0x32024 + 20 * i) in r.trace
    assert r.trace[-1] == ("scope", SCREEN)
    return r.trace


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class GameLoopRuntime(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def paired(self, unit, fn, cases):
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_foreground(self):
        self.paired(EXACT / "mainloop_workers", foreground,
                    [(s, 0, 0, 0) for s in (0, 1, 2, 3, 4, 5, 8)] +
                    [(2, 0, 1, 0), (3, 1, 0, 0), (3, 11, 0, 0),
                     (4, 0, 1, 0), (4, 0, 1, 2)])

    def test_background(self):
        self.paired(EXACT / "mainloop_workers", background, [None])

    def test_controllers(self):
        self.paired(EXACT / "mainloop_controllers", controllers, ["multi", "coop", "solo"])

    def test_player_setup(self):
        self.paired(EXACT / "mainloop_players", players, range(5))

    def test_skip(self):
        self.paired(EXACT / "mainloop_wait", skip_movie, [None, 0, 112, 119])

    def test_idle_demo(self):
        self.paired(ppc.BASE / "compare_mainloop_demo_update", demo,
                    [(1798, 0, 0, 1), (1799, 0, 0, 1), (1799, 0, 0, 0),
                     (5399, 2, 0, 1), (5399, 2, 1, 1)])

    def test_intro_movie(self):
        self.paired(ppc.BASE / "compare_mainloop_intro_play", intro_movie,
                    [(0, 0, 0, 0, "resume"), (1, 1, 0, 0, "missing"),
                     (0, 0, 0, 0, "ok"), (0, 1, 2048, 1, "ok"),
                     (1, 0, 2048, 0, "ok"), (2, 0, 0, 1, "plain")])

    def test_shutdown(self):
        self.paired(EXACT / "mainloop_shutdown", shutdown, [0, 1])
