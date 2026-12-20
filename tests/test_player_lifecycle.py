"""Isolated original/native PPC checks for the player fragments, using stubbed services."""
import math
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_frontend_screens import addr, byte, memory, private
from test_shortlist_partials import Run

ROOT = Path(__file__).resolve().parents[1]
UNITS = ROOT / "build/reconstruction/units"
COMPARISONS = ROOT / "build/comparisons"
PLAYER, VT, NODE, OTHER, WEAPON, TABLE = (0x10010000 + i * 0x4000 for i in range(6))
IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)


def startup(r, mode):
    r.wf(addr("PHYS_RUNSPEED"), 10.0)
    name = "__static_initialization_and_destruction_0"
    r.entries[name] = {"address": private("player.cpp", name)}
    if mode is None:
        r.hooks[r.entries[name]["address"]] = lambda: r.tracecall("initialize", r.rr(3), r.rr(4))
        r.call("_GLOBAL_.I.MP_SPEED_SCALE")
        return r.trace
    r.call(name, *mode)
    return (r.rf(addr("PHYS_STRAFESPEED"), 1), r.rf(addr("WALK_TO_RUN_TRANSITION"), 1),
            r.rf(addr("STAND_TO_WALK_TRANSITION"), 1), r.rf(addr("PLAYERS_VELOCITY_SOUND_RATE"), 1),
            r.rf(private("player.cpp", "CAMERA_STAND_OFFSET"), 16))


def turn_rate(r, value):
    r.fw(1, value)
    r.call("TurnRateToTurnRateMultiplier__Ff")
    return r.fr(1)


def sound(r, node):
    r.wr(NODE, VT)
    r.slot(VT, 0xa8, lambda: r.tracecall("position", r.rr(3)))
    r.at("SetSceneNode__21SceneNodeSoundEmitterP10ISceneNode", lambda: r.tracecall("node", r.rr(4)))
    r.at("SendEvent__15SoundAliasEvent",
         lambda: r.tracecall("send", bool(r.rd(r.rr(3))), r.rd(r.rr(3) + 0x24)))
    r.at("_._9IObserver", lambda: r.tracecall("release", r.rr(4)))
    r.call("PlaySoundAlias__FP10ISceneNodeUi", node, 0x11223344)
    return r.trace


def construct(r, cold):
    r.u.mem_write(PLAYER, b"\xa5" * 0x1f14)
    initialized = addr("_7CMatrix.s_ClassInit")
    r.wr(initialized, int(not cold))
    r.at("InitClass__7CMatrix", lambda: r.wr(initialized, 1))
    for name in ("__15CAIPlayerDoodad", "__14CHearingVolume", "__Q213CPlayerObject12CCameraShake",
                 "GetSlot__7CMatrixUi", "__15CHeadsUpDisplay", "DWI_free"):
        r.at(name, lambda name=name: r.tracecall(name, r.rr(3)))

    def allocate():
        r.tracecall("allocate", r.rr(3))
        return TABLE

    r.at("__builtin_new", allocate)
    result = r.call("__13CPlayerObject", PLAYER)
    return result, r.trace, memory(r, PLAYER, 0x1f14), memory(r, TABLE, 24)


def destroy(r, mode):
    r.wr(PLAYER + 0xe44, OTHER if mode else 0)
    cross = private("player.cpp", "g_pMGCrossHair")
    r.wr(cross, NODE if mode else 0)
    r.wr(PLAYER + 0xe64, TABLE)
    for offset in (0x294, 0x2ac, 0x2c4):
        r.wr(PLAYER + offset, WEAPON + offset)
        r.wr(PLAYER + offset + 16, int(mode == 3))
    for name in ("_._7CSprite", "_._9IObserver", "_._15CHeadsUpDisplay", "_._7CCamera",
                 "_._8ISubject", "_._14CHearingVolume", "_._11CVolCapsule", "_._15CAIPlayerDoodad"):
        r.at(name, lambda name=name: r.tracecall(name, r.rr(3), r.rr(4)))
    for name in ("DWI_free", "__builtin_delete", "__dl__13CPlayerObjectPv"):
        r.at(name, lambda name=name: r.tracecall(name, r.rr(3)))
    r.call("_._13CPlayerObject", PLAYER, mode)
    return r.trace, r.rd(cross), memory(r, PLAYER, 0x1f14)


def initialize(r, multiplayer):
    r.wr(PLAYER, VT)
    r.wr(PLAYER + 0xd44, 0xffffffff, 0xaaaa5555, 0xffffffff)
    r.wr(addr("g_bInMultiplayerMode"), multiplayer)
    r.wr(addr("_7CScreen.m_sWidth"), 640)
    r.wr(addr("_7CScreen.m_sHeight"), 480)
    r.wr(TABLE + 8, TABLE + 0x100)
    for i in range(82):
        record = TABLE + 0x500 + 12 * i
        r.wr(TABLE + 0x100 + 4 * i, record)
        r.wr(record + 8, i)
    for i in (33, 34, 35, 37, 38, 50):
        r.wf(TABLE + 0x508 + 12 * i, i + 0.5)

    def resource():
        r.tracecall("resource", r.rr(3), r.rr(4))
        return 0 if r.rr(4) else TABLE

    def create():
        r.tracecall("create", r.rr(4), r.rr(5), r.rr(6))
        return WEAPON

    r.at("TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_", resource)
    r.at("CreateWeapon__14CWeaponFactoryiP10ISceneNodei", create)
    r.at("GetStringCRC__FPCc", lambda: 0x5555)
    r.at("Set__6CLine3RC8CVector3T1", lambda: r.wf(r.rr(3), *r.rf(r.rr(4), 4), *r.rf(r.rr(5), 4)))
    r.at("DWI_alloc", lambda: OTHER)
    r.at("__7CSpritePCcQ27CSprite15ESpriteLoadType", lambda: r.rr(3))
    r.at("DebugMsg__FPCce", lambda: r.tracecall("debug", r.text(r.rr(3))))
    r.slot(VT, 0x220, lambda: r.tracecall("reset", r.rr(3)))
    for name in ("Init__15CHeadsUpDisplay", "AddPlayerWeapon__13CPlayerObjecti", "SetInfiniteAmo__7CWeaponb",
                 "StartPlayerCrouched__13CPlayerObject", "Disable__Q213CPlayerObject12LookAtTarget",
                 "Enable__Q213CPlayerObject10TargetFindP13CPlayerObject",
                 "Init__14CHearingVolumeP16IMovingSceneNode7EClsnIdffPFP16IMovingSceneNodeP7CBullet_v"):
        r.at(name, lambda name=name: r.tracecall(name, r.rr(3)))
    r.call("Init__13CPlayerObject", PLAYER)
    return (r.trace, memory(r, PLAYER, 0x1f14), r.rf(WEAPON + 0x36c, 1),
            r.rf(addr("g_fScriptExplosionVelocityScaleOnPlayer"), 2))


def pickup(r, kind):
    amount = -20 if kind == "negative" else 10
    health, script, native, game = OTHER + 0x100, OTHER + 0x200, OTHER + 0x300, OTHER + 0x400
    r.wf(health, 100 if kind == "full" else 6)
    r.wr(PLAYER, VT)
    r.wr(PLAYER + 0x10d8, 2)
    r.wr(script + 8, native)
    r.wr(script + 0x20, game)
    r.wr(game, TABLE)
    r.slot(TABLE, 0x20, lambda: health)
    r.slot(VT, 0xf8, lambda: script)
    r.slot(VT, 0x100, lambda: r.tracecall("notify", r.rr(4)))
    r.wr(NODE + 0x2ec, WEAPON)
    r.wr(WEAPON + 0x300, TABLE + 0x100, 0, 900)
    r.wr(TABLE + 0x110, 40)
    if kind == "grenade":
        r.wr(PLAYER + 0xe78, WEAPON)

    def dump():
        r.wr(r.rr(4), amount, 900, 81, 82, int(kind == "message"), 0, 77, script, 3)
        return 0 if kind == "missing" else OTHER

    r.at("HitDumpObject__FP13CStaticObjectP10PickupInfo", dump)
    r.at("GetWeaponByCRC__C13CPlayerObjecti", lambda: NODE if kind in ("weapon", "ammo") else 0)
    r.at("GetInt__C13TriggerObjectPCc", lambda: 100)
    r.at("GetNumGrenades__C13CPlayerObject", lambda: 1)
    r.at("IsSelectable__C19CPlayerWeaponObject", lambda: int(kind == "ammo"))
    r.at("DoneReloading__19CPlayerWeaponObject", lambda: r.tracecall("reload"))
    r.at("GetString__17CUserMessageTablei", lambda: r.rr(4))
    r.at("appendMessageToPrompt__FPCci", lambda: r.tracecall("prompt", r.rr(3), r.rr(4)))
    r.at("displayPromptBuffer__Fsf", lambda: r.tracecall("display", r.rr(3), r.fr(1)))
    r.at("MarkDumpObjectForDestruction__FP10DumpObject", lambda: r.tracecall("consume", r.rr(3)))
    r.at("BSSendMessage__FUsP8BSObjectP13TriggerObjectT1Pv", lambda: r.tracecall("message", r.rr(3), r.rr(7)))
    for name in ("AddAmo__7CWeapons", "AddAmo__19CPlayerWeaponObjecti", "CycleWeapon__13CPlayerObjectii",
                 "PlaySoundAlias__FP10ISceneNodeUi", "BSObjectTriggerEvent__FP8BSObjectUsPvT0b"):
        r.at(name, lambda name=name: r.tracecall(name, r.rr(3), r.rr(4)))
    r.call("HitPickup__13CPlayerObjectP13CStaticObject", PLAYER, OTHER)
    return r.trace, r.rf(health, 1)[0], r.rd(NODE + 0x3f0)


def matrix_services(r):
    r.wr(addr("_7CMatrix.s_ClassInit"), 1)

    def rotate():
        r.tracecall("axis", r.rf(r.rr(4)), r.fr(1))
        r.wf(r.rr(3), *IDENTITY)

    r.at("BuildRot__7CMatrixRC8CVector3f", rotate)
    r.wr(NODE, VT)
    r.wr(OTHER, TABLE)
    r.wr(PLAYER + 0xe84, NODE)
    r.slot(VT, 0x98, lambda: r.wf(r.rr(4), *IDENTITY[:12], 3, 4, 5, 1))


def eject(r, success):
    matrix_services(r)
    r.wf(PLAYER + 0x1010, *IDENTITY)
    r.at("CreateSpecialThrownObject__FP13TriggerObjectii", lambda: OTHER if success else 0)
    r.slot(TABLE, 0xf0, lambda: r.tracecall("collision", r.rr(4)))
    r.slot(TABLE, 0x278, lambda: r.tracecall("position", r.rf(r.rr(4))))
    r.slot(TABLE, 0x28, lambda: r.tracecall("update", r.fr(1)))
    r.at("SetVelocity__13CThrownObjectR8CVector3", lambda: r.tracecall("velocity", r.rf(r.rr(4))))
    r.at("SetFromMatrix__11CQuaternionRC7CMatrix", lambda: r.tracecall("orientation", r.rr(3), r.rf(r.rr(4), 16)))
    randoms = iter((0.2, 0.4, -0.25, 2.25, 0.125, 1.5))

    def random():
        r.tracecall("range", r.fr(1), r.fr(2))
        r.fw(1, next(randoms))

    r.at("MathFunRandomReal__Fff", random)
    r.call("EjectMountedMGShell__13CPlayerObject", PLAYER)
    return r.trace


def draw(r, case):
    sides, enabled, owner = case
    matrix_services(r)
    context = PLAYER + 0x3000
    r.wr(context + 0x114, context + 0x200)
    r.wr(context + 0x218, owner)
    r.wr(addr("g_bInMultiplayerMode"), 1)
    r.wr(addr("_Q24EAGL8ViewPort.gpViewProjectionMatrix"), context + 0x300)
    r.wf(context + 0x300, *IDENTITY)
    r.wr(addr("g_pStaticObjectMuzzleFlashNPC"), OTHER)
    r.wr(PLAYER + 0xd44, 0x08008000, 0, 0x40000 if sides else 0)
    r.wr(PLAYER + 0xe98, WEAPON)
    r.wr(PLAYER + 0xfc4, 2, 42, 0)
    r.wf(PLAYER + 0xfe0, 1, 2, 3, 1)
    r.wr(WEAPON + 0x350, 0x02000000)
    r.wf(WEAPON + 0x35c, 1.25)
    r.wr(NODE + 0x218, 0x80000)
    r.wf(PLAYER + 0xea0, *IDENTITY)
    r.wf(PLAYER + 0xf60, *IDENTITY[:12], 1, 2, 3, 1)
    byte(r, PLAYER + 0x10d4, sides)
    r.at("GetCurrentWeapon__C13CPlayerObject", lambda: WEAPON)
    r.at("GetCurrentPlayerWeapon__C13CPlayerObject", lambda: 0)
    r.at("GetMuzzleFlashStatus__7CWeapon", lambda: enabled)
    r.at("CreateMuzzlePuff__7CWeaponiRC7CMatrix", lambda: r.tracecall("puff", r.rr(4), r.rf(r.rr(5), 16)))
    r.slot(TABLE, 0x238, lambda: r.tracecall("flash", r.rf(r.rr(4), 16)))
    r.slot(TABLE, 0x70, lambda: r.tracecall("draw", r.rr(4)))
    r.call("Draw__13CPlayerObjectR12CDrawContext", PLAYER, context)
    return r.trace, r.rd(PLAYER + 0xd44), r.rd(WEAPON + 0x350), r.rf(PLAYER + 0x1050, 16)


def look(r, case):
    active, remaining, node = case
    matrix_services(r)
    look_at = PLAYER + 0x1cf0
    r.wr(look_at + 0x34, active)
    r.wf(look_at + 0x30, remaining)
    r.wr(look_at + 0x14, node)
    r.wf(look_at + 0x20, 2, 3, 1, 1)
    r.wf(PLAYER + 0x50, *IDENTITY)
    r.wf(PLAYER + 0x274, 0.8, -0.3)
    r.wf(private("player.cpp", "g_CameraOffset"), 0, 0, 1, 1)
    r.slot(VT, 0xa8, lambda: r.wf(r.rr(4), 2, 1, 3))
    r.at("sqrtf", r.sqrt)
    r.at("atan2f", lambda: r.fw(1, math.atan2(r.fr(1), r.fr(2))))
    r.at("asinf", lambda: r.fw(1, math.asin(r.fr(1))))
    r.fw(1, 0.5)
    r.call("UpdatePlayer__Q213CPlayerObject12LookAtTargetRC7CMatrixRfT2f",
           look_at, PLAYER + 0x50, PLAYER + 0x274, PLAYER + 0x278)
    return r.trace, r.rf(PLAYER + 0x274, 2), r.rf(look_at + 0x20, 5)


class PlayerLifecycle(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires original GR8E69 and optional Unicorn")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, body, case):
        candidate = UNITS / unit
        if not (candidate / "compiled.elf").exists():
            candidate = COMPARISONS / ("compare_" + unit)
        if not (candidate / "compiled.elf").exists():
            self.skipTest("Run reconstruct.py and comparisons.py first")
        expected = ppc.normalized(body(Run(), case))
        actual = ppc.normalized(body(Run(candidate), case))
        self.assertEqual(actual, expected)
        return actual

    def test_startup(self):
        self.assertEqual(self.check("startup_playerEntry", startup, None), (("initialize", 1, 65535),))
        for mode in ((1, 65535), (0, 65535), (1, 23)):
            self.check("startup_player", startup, mode)

    def test_turn_rate_boundary(self):
        for rate, expected in ((0, 0.5), (0.25, 0.75), (0.5, 1), (0.75, 1.75), (1, 2.5)):
            self.assertEqual(self.check("player_turn_rate", turn_rate, rate), expected)

    def test_sound_emitter(self):
        for node in (NODE, 0):
            self.check("player_sound_alias", sound, node)

    def test_construction(self):
        for cold in (True, False):
            result, trace, _, _ = self.check("player_constructor", construct, cold)
            self.assertEqual(result, PLAYER)
            self.assertIn(("allocate", 24), trace)

    def test_destruction(self):
        for mode in (0, 2, 3):
            trace, crosshair, _ = self.check("player_destructor", destroy, mode)
            self.assertEqual(crosshair, 0)
            self.assertEqual(("__dl__13CPlayerObjectPv", PLAYER) in trace, bool(mode & 1))

    def test_init(self):
        for multiplayer in (0, 1):
            self.check("player_init", initialize, multiplayer)

    def test_hit_pickup(self):
        for kind in ("missing", "weapon", "ammo", "grenade", "message", "health", "full", "negative"):
            with self.subTest(kind=kind):
                trace, health, _ = self.check("player_hit_pickup", pickup, kind)
                self.assertEqual(("consume", OTHER) in trace, kind not in ("missing", "full"))
                if kind == "negative":
                    self.assertEqual(health, 0)

    def test_mounted_shell(self):
        self.assertEqual(self.check("player_eject_shell", eject, False), ())
        trace = self.check("player_eject_shell", eject, True)
        self.assertEqual(len([event for event in trace if event[0] == "range"]), 6)
        self.assertEqual(trace[-1], ("update", 1.0))

    def test_muzzle_flash(self):
        for case in ((0, 0, 0), (0, 1, 1), (1, 1, 0), (2, 1, 0), (3, 1, 0)):
            with self.subTest(case=case):
                trace, _, _, _ = self.check("player_draw", draw, case)
                self.assertEqual(sum(e[0] == "draw" for e in trace), case[1] * (2 if case[0] == 3 else 1))

    def test_look_at(self):
        for case in ((0, 1, NODE), (1, 0, NODE), (1, 0.25, NODE), (1, 1, 0), (1, 2, NODE)):
            with self.subTest(case=case):
                self.check("player_look_update", look, case)
