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
    for name, address in outside_calls("Gameloop_Shutdown__Fv"):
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


def outside_calls(tested):
    """Every function that mainloop.cpp calls outside itself, and its own functions other than the tested one."""
    unit = json.loads((ppc.ROOT / "config/GR8E69/mainloop.json").read_text())
    own = {f["name"]: f["address"] for f in unit["functions"] if f["name"] != tested}
    assert len(own) == len(unit["functions"]) - 1
    return [(name, int(address, 16)) for name, address in {**unit["externals"], **own}.items()
            if ppc.symbols[name]["type"] == 2]


def loop_calls(r, tested):
    for name, address in outside_calls(tested):
        r.callback(address, lambda n=name: r.tracecall(n) or 0)
    r.wr(addr("g_GameSettings"), SETTINGS)
    r.wr(addr("g_GameFlow"), 0, 0, 0, 0, 0)
    r.wr(addr("g_PauseScreen") + 16, 0, 0, 0)
    r.wr(addr("g_pWorld"), WORLD)
    r.wr(addr("g_pPlayers"), PLAYER, PLAYER + 0x2000)
    r.wr(addr("g_NumPlayers"), 2)


def epilogue(r, case):
    multiplayer, won, credits, pending = case
    loop_calls(r, "Gameloop_Level_Epilogue__Fv")
    r.wr(addr("g_bInMultiplayerMode"), multiplayer)
    r.wr(addr("g_PauseScreen") + 120, pending)
    r.wr(SETTINGS + 0x31664, 0x01030000 | (won << 9))
    r.cstring(addr("g_GameSettings") + 5180, "end.bik")
    r.cstring(addr("g_GameSettings") + 5372, "credits.bik" if credits else "")
    r.at("strrchr", lambda: r.rr(3) + r.text(r.rr(3)).rindex(".") if "." in r.text(r.rr(3)) else 0)
    r.at("TLT_FileExists__FPCc", lambda: 1)
    r.at("PlayMovie__12CMoviePlayerPviPcPFP12CMoviePlayer_b",
         lambda: r.tracecall("play", r.text(r.rr(6))))
    r.at("DoGameloop__10CPauseMenuPCc", lambda: r.tracecall("menu", r.text(r.rr(4))))
    r.call("Gameloop_Level_Epilogue__Fv")
    show = won and not (multiplayer and pending)
    assert r.trace.count(("Process__12ShellManagerUi",)) == 20 + int(show)
    assert r.trace.count(("WaitScreen__Fv",)) == 3
    movies = ["end.MAD"] + (["credits.MAD"] if credits else [])
    assert [t[1] for t in r.trace if t[0] == "play"] == (movies if won and not multiplayer else [])
    if show:
        assert ("menu", "MPOutro.fng" if multiplayer else "Outro.fng") in r.trace
    assert r.rd(addr("g_PauseScreen") + 20) == 1
    return r.trace


def camera_update(r, case):
    count, multi, full, split, expected = case
    loop_calls(r, "UpdateCameras__Ff")
    r.wr(addr("g_NumPlayers"), count)
    r.wr(addr("g_bCoopFullscreen"), full)
    r.wr(addr("g_bInMultiplayerMode"), multi)
    r.wr(SETTINGS + 0x32074, 0x10000000 if split else 0)
    r.wf(addr("g_mpViewports") + 16, 640, 240)
    r.wr(addr("_7CScreen.m_sWidth"), 640)
    r.wr(addr("_7CScreen.m_sHeight"), 480)
    identity = [float(i % 5 == 0) for i in range(16)]
    for i in range(count):
        p = PLAYER + i * 0x2000
        r.wr(p, TABLE)
        r.wr(p + 0x1150, TABLE + 1024)
        r.wf(p + 0xe30, 90.0)
        r.wf(p + 144, *identity[:12], i + 1, 0, 0, 1)
    r.slot(TABLE, 152, lambda: r.wf(r.rr(4), *identity))
    r.slot(TABLE + 1024, 568, lambda: r.tracecall("view", r.rf(r.rr(4) + 48)))
    r.slot(TABLE + 1024, 648, lambda: r.tracecall("ortho"))
    r.slot(TABLE + 1024, 64, lambda: r.tracecall("update", r.fr(1)))
    r.at("GetPlayer__C6CScenei", lambda: PLAYER + 0x2000 * r.rr(4))
    r.at("SetPerspective__7CCameraff", lambda: r.tracecall(
        "angles", round(r.fr(1), 4), round(r.fr(2), 4)))
    r.fw(1, 0.25)
    r.call("UpdateCameras__Ff")
    assert r.trace.count(("angles", *expected)) == count
    assert r.trace.count(("update", 0.25)) == count
    assert [t[1] for t in r.trace if t[0] == "view"] == [(i + 1, 0, 0) for i in range(count)]
    return r.trace


def level_settings(r, case):
    saved, count, mission, label_index = case
    loop_calls(r, "LoadLevelSettings__Fv")
    r.wr(WORLD + 8, TABLE)
    r.wr(SETTINGS + 0x31664, (mission << 24) | (3 << 16) | 1)
    r.wr(addr("g_pPopUpMessageHandler"), SCREEN)
    r.at("TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_",
         lambda: WORLD if r.rr(3) == 27 and not r.rr(4) else 0)
    r.at("GetCurrentSavePointID__C13CGameSettings", lambda: saved)
    r.at("SetCurrentCompartmentID__13CGameSettingsUii",
         lambda: r.tracecall("set", r.rr(4), r.rr(5)))
    r.at("GetString__17CUserMessageTablei", lambda: SCREEN + r.rr(4))
    r.at("SetLandmarkStampString__FPCc", lambda: r.tracecall("place", r.rr(3) - SCREEN))
    r.at("SetTimeStampString__FPCc", lambda: r.tracecall("time", r.rr(3) - SCREEN))
    r.at("SetFogColour__Q24EAGL26RenderContextExtensionBaseGQ24EAGL6Colour",
         lambda: r.tracecall("fog", r.rd(r.rr(4))))
    r.at("SetClearColor__7CScreenRC6CColor", lambda: r.tracecall("clear", r.rd(r.rr(4))))
    r.at("sqrtf", lambda: r.fw(1, r.fr(1) ** 0.5))
    r.at("SetDefaultLight__6CLightQ26CLight14EDefaultLightsRC8CVector3G6CColorf",
         lambda: r.tracecall("light", r.rr(3), r.fr(1), r.rf(r.rr(4)) if r.rr(3) else None))

    def field(i):
        return TABLE + 0x400 + 16 * i + 8

    for i in range(102):
        r.wr(TABLE + 4 * i, field(i) - 8)
        r.wr(field(i), i)
    r.wr(field(101) - 4, count, 17, 18)
    for i in (5, 6, 11, 12, 22, 29, 36, 43):
        r.wf(field(i), i + 0.5)
    for i in (23, 30, 37):
        r.wf(field(i), 0.0)
        r.wf(field(i + 1), 0.0 if i == 30 else 2.0)
        r.wf(field(i + 2), 0.0)
    r.call("LoadLevelSettings__Fv")
    writes = [] if saved or count == 1 else [("set", i, 0) for i in range(4)]
    if not saved:
        writes.extend(("set", i, 17 + i) for i in range(count))
    assert r.trace[:len(writes) + 2] == writes + [
        ("place", 226 + label_index), ("time", 238 + label_index)]
    assert r.rd(SETTINGS + 0x31664) & 511 == (70 << 1) | 1
    assert ("fog", 0x0404057F) in r.trace and ("clear", 0x0D0E0FFF) in r.trace
    assert r.rd(addr("g_fog") + 68) == 0x08090AFF
    assert r.rf(addr("g_fog") + 80)[::2] == (11.5, 12.5)
    for i in range(2):
        camera = PLAYER + i * 0x2000 + 0x1150
        assert r.rf(camera + 56, 2) == (5.5, 6.5) and r.rd(camera + 352) == 1
    assert [e for e in r.trace if e[0] == "light"] == [
        ("light", 0, 22.5, None), ("light", 1, 29.5, (0, 1, 0)),
        ("light", 2, 36.5, (0, 0, 0)), ("light", 3, 43.5, (0, 1, 0))]
    return r.trace


def draw_frame(r, case):
    count, coop, fullscreen, paused, timer, fading = case
    multi = count > 1
    loop_calls(r, "Gameloop_Draw__Ff")
    r.wr(addr("g_NumPlayers"), count)
    r.wr(addr("g_bInMultiplayerMode"), multi)
    r.wr(addr("g_bMPEndLevel"), 1)
    r.wr(addr("g_bBeginMPEndGameFadeOut"), 1)
    r.wf(addr("g_MPShowScoreTimer"), timer)
    r.wr(addr("g_bCoopMultiplayer"), coop)
    r.wr(addr("g_bCoopFullscreen"), fullscreen)
    r.wr(addr("g_PauseScreen") + 16, paused)
    byte(r, addr("g_PauseScreen") + 124, 1)
    byte(r, addr("g_iActiveViewPort"), 3)
    r.wr(addr("g_bGameLoopDrawNeedsWait"), 1)
    r.wr(addr("g_pDrawContext"), WORLD)
    r.wr(addr("_.tmp_0.11101"), 0)
    for i in range(7):
        r.wr(addr("g_mpViewports") + i * 112 + 24, i + 10)
    for i in range(count):
        r.wr(PLAYER + i * 0x2000 + 0x10d8, i)
        r.wr(PLAYER + i * 0x2000 + 0x1c28, i == 0)
    for context in (WORLD, SCREEN):
        r.wr(context + 548, TABLE)
    r.slot(TABLE, 16, lambda: r.tracecall("begin", r.rr(3), r.rr(4)))
    r.slot(TABLE, 24, lambda: r.tracecall("end", r.rr(3)))
    r.at("GetPlayer__C6CScenei", lambda: PLAYER + 0x2000 * r.rr(4))
    r.at("GetOrthographicDrawContext__C11CScreenEAGL", lambda: SCREEN)
    r.at("IsReady__C13CInputManagerSc", lambda: 1)
    r.at("SetCamera__6CSceneP7CCamera", lambda: r.tracecall("camera", r.rr(4)))
    r.at("Draw__15CHeadsUpDisplayf", lambda: r.tracecall("hud", r.rr(3)))
    r.at("DrawFragCount__15CHeadsUpDisplaybT1", lambda: r.tracecall(
        "frags", r.rd(addr("g_viewport") + 24), r.rr(4), r.rr(5)))
    r.at("SetFogEnable__Q24EAGL26RenderContextExtensionBaseb",
         lambda: r.tracecall("fog", r.rr(4)))
    r.at("FadeOut__6CFaderG6CColorf", lambda: r.tracecall("fade", r.fr(1)))
    r.at("IsFading__6CFader", lambda: fading)
    r.fw(1, 0.5)
    r.call("Gameloop_Draw__Ff")
    assert r.trace[0] == ("WaitScreen__Fv",)
    assert [e for e in r.trace if e[0] == "fog"] == [("fog", 1), ("fog", 0)]
    views = [1] if paused else [0] if fullscreen else range(count)
    assert [e[1] for e in r.trace if e[0] == "camera"] == [
        PLAYER + 0x2000 * i + 0x1150 for i in views]
    assert r.trace.count(("hud", PLAYER + 0x1410)) == 1
    assert r.trace.count(("frags", 15, 1, 0)) == int(count == 3 and not paused)
    assert r.trace.count(("fade", 60.0)) == int(multi and not timer)
    assert r.rd(addr("g_GameFlow") + 8) == int(multi and not timer and not fading)
    assert r.rf(addr("g_MPShowScoreTimer"), 1)[0] == (timer - 0.5 if timer and multi else timer)
    assert r.rd(addr("_.tmp_0.11101")) == 1
    assert r.rd(WORLD + 192) == addr("ident.11100")
    return r.trace


def restart(r, case):
    multi, saved, mission = case
    loop_calls(r, "Gameloop_Restart__Fv")
    r.wr(addr("g_bInMultiplayerMode"), multi)
    r.wr(addr("g_OneShotLoadState"), 0)
    r.wr(addr("g_logicalFrameNum"), 7)
    r.wr(WORLD, TABLE)
    r.wr(WORLD + 112, 1)
    r.wr(SETTINGS + 0x31664, (mission << 24) | (2 << 16))
    r.slot(TABLE, 40, lambda: r.wr(WORLD + 112, 0))
    r.at("GetInstance__7CSkyBox", lambda: SCREEN)
    r.at("GetCurrentSavePointID__C13CGameSettings", lambda: saved)
    r.at("GetCurrentOneShotBankID__13CGameSettings", lambda: 4)
    r.at("LoadOneShotSound__Fiii", lambda: r.tracecall("load", r.rr(3), r.rr(4), r.rr(5)))
    for i in range(2):
        byte(r, SETTINGS + 0x32024 + 20 * i, 10 + i)
        r.wr(PLAYER + 0x2000 * i + 4376, 1)
    r.call("Gameloop_Restart__Fv")
    assert r.rd(addr("g_logicalFrameNum")) == 0
    assert r.trace.count(("ReInit__13CPlayerObject",)) == 1 + multi
    assert r.trace.count(("WaitScreen__Fv",)) == 1
    assert r.rd(PLAYER + 4376) == 0
    assert r.rd(PLAYER + 0x2000 + 4376) == 1 - multi
    if mission in (1, 5):
        assert ("load", 4 if saved else 1, mission, 2) in r.trace
    else:
        assert r.rd(addr("g_OneShotLoadState")) == 2
    if multi:
        assert r.rd(PLAYER + 0x2000 + 0x10d8) == 1
    return r.trace


def update(r, case):
    paused, screenshot, dead, seconds = case
    loop_calls(r, "Gameloop_Update__FP13CStaticScreen")
    r.wr(addr("g_bInMultiplayerMode"), 1)
    r.wr(addr("g_bMPEndLevel"), 0)
    r.wr(addr("g_bDisableSound"), 0)
    r.wr(addr("g_SoundMan") + 0x86f8, 0)
    r.wr(addr("g_PauseScreen") + 16, paused)
    r.wf(addr("g_frameDel"), 1.0)
    r.wf(addr("g_mpTimeLimit"), seconds)
    r.wr(addr("g_logicalFrameNum"), 3)
    r.at("ScreenshotIsActive", lambda: screenshot)
    r.at("GetPlayer__C6CScenei", lambda: PLAYER + 0x2000 * r.rr(4))
    r.at("SlowMOH_Update__FRf", lambda: r.wf(r.rr(3), 0.25))
    r.at("UpdateSubtitles__Ff", lambda: r.tracecall("subtitles", r.fr(1)))
    r.at("Gameloop_Draw__Ff", lambda: r.tracecall("draw", r.fr(1)))
    r.at("GetHitpoints__C13CPlayerObject", lambda: r.fw(1, 0 if dead else 5))
    r.call("Gameloop_Update__FP13CStaticScreen", SCREEN)
    assert ("subtitles", 0 if screenshot else 1) in r.trace
    assert ("draw", 0 if screenshot else 1 if paused else 0.25) in r.trace
    assert (("Pause__10MotionBlurv",) in r.trace) == bool(paused or screenshot)
    assert (("PerformSavePointResponse__13CGameSettings",) in r.trace) != bool(dead)
    assert r.rd(addr("g_bMPEndLevel")) == int(not paused and not screenshot and seconds == 1)
    assert r.rd(addr("g_SoundMan") + 0x86f8) == 1
    assert r.rd(addr("g_logicalFrameNum")) == 4
    return r.trace, r.rf(PLAYER + 0x1c54, 1)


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
        self.paired(EXACT / "mainloop", foreground,
                    [(s, 0, 0, 0) for s in (0, 1, 2, 3, 4, 5, 8)] +
                    [(2, 0, 1, 0), (3, 1, 0, 0), (3, 11, 0, 0),
                     (4, 0, 1, 0), (4, 0, 1, 2)])

    def test_background(self):
        self.paired(EXACT / "mainloop", background, [None])

    def test_controllers(self):
        self.paired(EXACT / "mainloop", controllers, ["multi", "coop", "solo"])

    def test_player_setup(self):
        self.paired(EXACT / "mainloop", players, range(5))

    def test_skip(self):
        self.paired(EXACT / "mainloop", skip_movie, [None, 0, 112, 119])

    def test_idle_demo(self):
        self.paired(EXACT / "mainloop", demo,
                    [(1798, 0, 0, 1), (1799, 0, 0, 1), (1799, 0, 0, 0),
                     (5399, 2, 0, 1), (5399, 2, 1, 1)])

    def test_intro_movie(self):
        self.paired(EXACT / "mainloop", intro_movie,
                    [(0, 0, 0, 0, "resume"), (1, 1, 0, 0, "missing"),
                     (0, 0, 0, 0, "ok"), (0, 1, 2048, 1, "ok"),
                     (1, 0, 2048, 0, "ok"), (2, 0, 0, 1, "plain")])

    def test_shutdown(self):
        self.paired(EXACT / "mainloop", shutdown, [0, 1])

    def test_epilogue(self):
        self.paired(EXACT / "mainloop", epilogue, [
            (0, 0, 0, 0), (0, 1, 0, 0), (0, 1, 1, 0), (1, 1, 0, 0), (1, 1, 0, 1)])

    def test_camera_update(self):
        self.paired(EXACT / "mainloop", camera_update, [
            (1, 0, 0, 0, (1.5708, 1.1781)), (2, 1, 0, 1, (1.5708, 0.5890)),
            (2, 0, 0, 1, (0.7854, 1.1781)), (2, 0, 1, 1, (1.5708, 1.1781))])

    def test_restart(self):
        self.paired(EXACT / "mainloop", restart, [(1, 0, 3), (0, 1, 1), (0, 0, 5)])

    def test_frame_update(self):
        self.paired(EXACT / "mainloop", update, [
            (0, 0, 0, 8), (0, 0, 1, 1), (0, 1, 0, 4), (1, 0, 0, 3)])

    def test_level_settings(self):
        self.paired(EXACT / "mainloop", level_settings,
                    [(0, 2, 1, 2), (0, 1, 2, 12), (1, 2, 4, 11)])

    def test_draw_frame(self):
        self.paired(EXACT / "mainloop", draw_frame, [
            (1, 0, 0, 0, 0, 0), (2, 1, 1, 0, 3, 0), (2, 0, 0, 1, 0, 1),
            (3, 0, 0, 0, 0, 0), (4, 0, 0, 0, 1, 0)])
