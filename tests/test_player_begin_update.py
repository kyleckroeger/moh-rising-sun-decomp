"""Run isolated BeginUpdate frames against GR8E69 and the linked player unit.

The original game and optional Unicorn are required. Dependency stubs expose the
order, arguments and side effects of calls. No scene or hardware is emulated.
"""

import math
import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_frontline_player import initialize, addr, data, PLAYER, PATH, FLAGS, TABLE, WEAPON


ROOT = Path(__file__).resolve().parents[1]
CANDIDATE = ROOT / "build/reconstruction/units/player_begin_update"
SETTINGS = 0x10100000
HEADER = 0x10023000
SCRIPT = 0x10025000
AI = 0x10028000
GUN = 0x10030000
THROWN = 0x10040000
TRIGGER = 0x10043000
IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)


def mounted(r, mode):
    acquire = mode in ("acquire", "reject")
    hierarchy = mode == "hierarchy"
    r.wr(PATH, r.rd(PATH) | (1 << 11 if acquire else 1 << 15) | (1 << 12 if hierarchy else 0))
    r.wr(PLAYER + 0xE7C, GUN, GUN + 0x1000 if hierarchy else 0, GUN)
    r.wr(PLAYER + 0xE94, WEAPON if mode == "turret" else 0, WEAPON)
    r.wf(PLAYER + 0xFA4, 1)
    r.wf(PLAYER + 0xE14, 0.75, 0.25, 0.2, 0.1)
    r.wf(PLAYER + 0xFF0, 0, 1, 0)
    r.wf(PLAYER + 0xEA0, 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 5, 6, 7, 1)
    r.wf(PLAYER + 0xEE0, *IDENTITY)
    r.wf(GUN + 0x9F0, *IDENTITY)
    r.wr(GUN, GUN + 0x400)
    r.wr(GUN + 0x1000, GUN + 0x400)
    r.wr(TRIGGER + 8, TRIGGER + 0x100)
    r.wf(addr("MMG_TURNSPEED"), 0.06)
    r.wf(addr("osc.9081"), 0.25)

    def get_world():
        r.tracecall("gun matrix", r.rr(3))
        r.wf(r.rr(4), *IDENTITY)

    def look():
        r.tracecall("look", r.rf(r.rr(4) + 48), r.rf(r.rr(5), 1), r.rf(r.rr(6), 1))

    def hier_update():
        r.tracecall("hier update", r.rr(3), r.rr(4), r.fr(1))
        if r.rr(4):
            r.wf(GUN + 0x9F0 + 16, 1, 0, 0)

    r.slot(GUN + 0x400, 0x130, lambda: r.rr(3))
    r.slot(GUN + 0x400, 0x98, get_world)
    r.slot(GUN + 0x400, 0xA8, lambda: r.wf(r.rr(4), 1, 0 if mode == "reject" else 4, 3))
    r.slot(GUN + 0x400, 0xF8, lambda: TRIGGER)
    r.slot(GUN + 0x400, 0x238, lambda: r.tracecall("gun write", r.rf(r.rr(4), 16)))
    r.at("cosf", lambda: r.fw(1, math.cos(r.fr(1))))
    r.at("MathFunAtan2F__Fff", lambda: r.fw(1, math.atan2(r.fr(1), r.fr(2))))
    r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), 1, 4, 3))
    r.at("GetRotationMatrix__C13TriggerObjectR7CMatrix", lambda: r.wf(r.rr(4), *IDENTITY))
    r.at("ShakeCamera__13CPlayerObjectRfT1f", lambda: r.tracecall("shake", r.rr(4), r.rr(5), r.fr(1)))
    r.at("UpdatePlayer__Q213CPlayerObject12LookAtTargetRC7CMatrixRfT2f", look)
    r.at("DoBeginUpdate__11CHierObjectfb", hier_update)
    r.at("GetSlot__7CMatrixUi", lambda: r.wf(r.rr(3), *IDENTITY))
    r.at("Rotate__7CMatrixRC8CVector3f", lambda: r.tracecall("pitch", r.rf(r.rr(4)), r.fr(1)))
    r.at("SetFromMatrix__11CQuaternionRC7CMatrix", lambda: r.tracecall("quaternion", r.rf(r.rr(4), 16)))
    r.at("SetRotation__11CHierObjectR11CQuaternion", lambda: r.tracecall("rotate", r.rr(3)))
    r.at("SetPlayersMountedMGPositions__13CPlayerObjectP7CMatrix", lambda: r.tracecall("mount", r.rf(r.rr(4), 16)))


def frame(r, case):
    mode, controls = case
    initialize(r)
    r.wr(addr("g_GameSettings"), SETTINGS)
    r.wf(SETTINGS + 40, 1.5)
    r.wr(addr("g_GameFlow") + 4, 0)
    r.wr(addr("g_cheats") + 8, 0, int(mode == "jump"))
    r.wr(addr("g_inputMgr") + 0x23F4, 0)
    r.wf(addr("PHYS_STRAFESPEED"), 0.1)
    r.wf(addr("PHYS_RUNSPEED"), 0.12)
    r.wf(addr("PHYS_JUMPSPEED"), 0.09)
    r.wf(addr("PHYS_TURNSPEED"), 0.05)
    r.wf(addr("PHYS_UPDOWN_PERCENT"), 0.5)
    r.wf(addr("SPIN_THRESHOLD"), 80)
    r.wf(addr("MIN_ANG_VEL_Z"), -0.05)
    r.wf(addr("MAX_ANG_VEL_Z"), 0.05)
    r.wf(addr("STAND_TO_WALK_TRANSITION"), 0.01)
    r.wf(addr("WALK_TO_RUN_TRANSITION"), 0.08)
    r.wf(addr("CAMERA_CROUCH_OFFSET"), 0, 0, 0.125)
    r.wr(PLAYER + 0x220, SCRIPT)
    r.wr(PLAYER + 0x44, AI)
    r.wr(AI + 0x72C, AI + 0x900)
    r.slot(AI + 0x900, 0x28, lambda: r.tracecall("pre", r.rr(3)))
    r.wr(PLAYER + 0xE64, HEADER)
    r.wr(HEADER + 8, HEADER)
    r.wf(PLAYER + 0x18C, 0.25)
    r.wf(PLAYER + 0x1A0, 0, 0, 1.5, 1)
    r.wf(PLAYER + 0xE30, 31, 25, 32, 120)
    r.wf(PLAYER + 0x278, -0.25)
    r.wr(PATH, 1 << 30)
    r.wr(FLAGS, 1 << 31)

    def input_value():
        r.tracecall("input", r.rr(4), r.rr(5))
        if mode in ("resize", "resize_air") and r.rr(5) == 7:
            # This axis is read after computing camera Z, before refreshing +0x270.
            r.tracecall("resize", *r.rf(PLAYER + 0xDB8, 1))
            r.wf(PLAYER + 0x1A8, 2.75)
        return controls.get(r.rr(5), 0)

    def clamp():
        r.tracecall("clamp", r.fr(1), r.fr(2), r.fr(3))
        r.fw(1, max(r.fr(2), min(r.fr(1), r.fr(3))))

    def turn():
        r.tracecall("turn", r.fr(1))
        r.fw(1, 1)

    def light():
        r.tracecall("light", r.rr(3), r.fr(1))

    r.at("TurnRateToTurnRateMultiplier__Ff", turn)
    r.at("GetValue__C13CInputManagerUcUs", input_value)
    r.at("Get_PlayerControllerSetting__13CGameSettingsi", lambda: 0)
    r.at("GetCurrentWeapon__C13CPlayerObject", lambda: 0)
    r.at("GetCurrentPlayerWeapon__C13CPlayerObject", lambda: r.rd(PLAYER + 0xE70))
    r.at("GetPlayer__C6CScenei", lambda: PLAYER)
    r.at("Update__19CLightVolumeManagerf", light)
    r.at("_M_increment__Q24_STLt10_Rb_global1ZbPQ24_STL18_Rb_tree_node_base", lambda: HEADER)
    r.at("MathFunClamp__H1Zf_X01X01X01_X01", clamp)
    r.at("TransitionFOV__13CPlayerObjectff", lambda: r.tracecall("fov", r.fr(1), r.fr(2)))
    r.at("SlowMOH_Start__FffffP8BSObject", lambda: r.tracecall("slow", *(r.fr(i) for i in range(1, 5))))
    r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b", lambda: r.tracecall("event", *(r.rr(i) for i in range(3, 8))))
    r.at("PlaySounds__13CPlayerObjectbT1ff", lambda: r.tracecall("sound", r.rr(4), r.rr(5), r.fr(1), r.fr(2)))
    r.at("DisplayHint__Fv", lambda: r.tracecall("hint"))
    r.at("Shoot__19CPlayerWeaponObject16EWeaponShootTypei", lambda: r.tracecall("shoot", r.rr(3), r.rr(4), r.rr(5)))
    r.at("Shoot__7CWeapon16EWeaponShootTypeff", lambda: r.tracecall("shoot", r.rr(3), r.rr(4), r.fr(1), r.fr(2)))
    r.at("PeekLeftRight__13CPlayerObject", lambda: r.tracecall("peek"))

    world, volume = HEADER + 0x400, HEADER + 0x800
    r.wr(addr("g_scene") + 24, world)
    r.wr(world, world + 0x100)
    r.wr(volume, volume + 0x100)
    r.slot(world + 0x100, 0x90, lambda: volume)
    collision_result = int(mode in ("air", "multi_air", "resize_air", "peek_contact"))
    if mode == "other_contact":
        collision_result = 2
    r.slot(volume + 0x100, 0x48, lambda: collision_result)
    r.at("Set__6CLine3RC8CVector3T1", lambda: r.tracecall("probe", r.rf(r.rr(4)), r.rf(r.rr(5))))
    for name in ("__9CVolFiberRC6CLine3", "__10CCollision", "_._10CCollision", "_._9CVolFiber"):
        r.at(name, lambda: None)
    r.at("DisablePassThru__10CCDBObjectb", lambda: r.tracecall("pass", r.rr(3)))

    if mode in ("acquire", "reject", "turret", "hierarchy", "fixed"):
        mounted(r, mode)
    elif mode in ("air", "multi_air", "resize_air"):
        r.wr(PATH, 0)
        r.wf(PLAYER + 0x240, 0.2, 0.1, -0.1)
    elif mode == "peek_contact":
        r.wr(PATH, 1 << 30)
    elif mode == "other_contact":
        r.wr(PATH, 0)
    elif mode == "climb":
        r.wr(PATH, 1 << 23)
    elif mode == "landing":
        r.wr(PATH, r.rd(PATH) | 1 << 16)
        r.wr(FLAGS, r.rd(FLAGS) | 1 << 28)
        r.wf(PLAYER + 0xE10, 9.5)
        r.at("IsInvincible__C13CPlayerObject", lambda: 0)
        r.at("AddHitDirection__15CHeadsUpDisplayUi", lambda: r.tracecall("hit", r.rr(4)))
        r.at("SetFeedback__13CInputManagerUcUcUcff",
             lambda: r.tracecall("feedback", r.rr(4), r.rr(5), r.rr(6), r.fr(1), r.fr(2)))
        r.slot(TABLE, 0x100, lambda: r.tracecall("fall", r.rr(4), r.rr(5), r.rr(6)))
    elif mode == "halt":
        r.wr(FLAGS, r.rd(FLAGS) | 1 << 20)

        def halt():
            r.tracecall("halt", r.rr(3), r.rf(PLAYER + 0x240))
            r.wf(PLAYER + 0x240, 0, 0, 0)

        r.slot(TABLE, 0x228, halt)
    elif mode in ("aim", "held", "release"):
        r.wr(HEADER + 8, HEADER + 0x80)
        r.wr(HEADER + 0x80 + 20, WEAPON)
        r.wr(PLAYER + 0xE70, WEAPON)
        r.wr(WEAPON + 0x3AC, 2)
        r.wf(WEAPON + 0x384, 12, 0.5)
        if mode == "held":
            r.wr(PATH, r.rd(PATH) | 1 << 27)
        if mode == "release":
            r.wr(FLAGS, r.rd(FLAGS) | 3 << 12)
    elif mode in ("axis130", "axis132"):
        r.wr(PLAYER + 0xE70, WEAPON)
        r.wr(WEAPON + 0x3AC, 1)
        r.at("Get_PlayerControllerSetting__13CGameSettingsi", lambda: 4)

        def buttons():
            r.tracecall("buttons", r.rr(4), r.rr(5), r.rr(7))
            r.wr(r.rr(6), (18 if mode == "axis130" else 16) << 16, 0)

        r.at("GetControllerButtons__13CGameSettingsiiPsi", buttons)
    elif mode == "binocular":
        r.wr(PATH, r.rd(PATH) | 1 << 24)
        r.wr(FLAGS, r.rd(FLAGS) | 1 << 30 | 1 << 22)
        r.wr(SCRIPT + 0x20, TRIGGER)
        r.at("TriggerActivateMessages__FP10BSGO_Basicb", lambda: r.tracecall("activate", r.rr(3), r.rr(4)))
        r.at("Disable__Q213CPlayerObject12LookAtTarget", lambda: r.tracecall("disable"))
        r.at("SetHideWeapon__13CPlayerObjectb", lambda: r.tracecall("hide", r.rr(4)))
        r.at("FreeBinocularOverlay__13CPlayerObject", lambda: r.tracecall("free"))
    elif mode == "impulse":
        r.wr(PATH, r.rd(PATH) | 1 << 18)
        r.wf(PLAYER + 0x250, 0.15, 0.25, 0.3, 1)
        r.at("FastInverse__7CMatrixRC7CMatrix", lambda: r.wf(r.rr(3), *IDENTITY))
    elif mode == "death":
        r.wf(PLAYER + 0xDC0, 5)
        r.at("UpdateDeathSequence__13CPlayerObjectf", lambda: r.tracecall("death", r.fr(1)))

    if mode in ("multi", "multi_air"):
        r.wr(addr("g_bInMultiplayerMode"), 1)
        r.wf(addr("MP_SPEED_SCALE"), 0.7)
        r.wr(PLAYER + 0x1C88, 3)
        r.wf(PLAYER + 0xD54, 12)
        r.wr(SETTINGS + 44, 1 << 24)
    elif mode == "trigger":
        r.wr(PLAYER + 0xE78, THROWN)
        r.wr(PLAYER + 0x1090, TRIGGER)
        r.wr(TRIGGER + 8, TRIGGER + 0x100)
        r.wf(PLAYER + 0x1094, 0.25, 1.0)
        r.at("Update__7CWeaponfb", lambda: r.tracecall("update", r.rr(3), r.fr(1), r.rr(4)))
        r.at("GetForward__C7CCameraR8CVector3", lambda: r.wf(r.rr(4), 0, 0, 1))
        r.at("GetPosition__C7CCameraR8CVector3", lambda: r.wf(r.rr(4), 2, 3, 4))
        r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), 1, 2, 3))
        r.at("GetMatrix__C13TriggerObjectR7CMatrix", lambda: r.wf(r.rr(4), *IDENTITY))
        r.slot(TABLE, 0xA8, lambda: r.wf(r.rr(4), 1, 2, 3))
        r.slot(TABLE, 0xC0, lambda: r.wf(r.rr(4), 0, 1, 0))
        r.slot(TABLE, 0xF8, lambda: SCRIPT)
        r.at("acosf", lambda: r.fw(1, math.acos(r.fr(1))))

    r.fw(1, 1)
    r.call("BeginUpdate__13CPlayerObjectf", PLAYER)
    return r.trace, data(r, PLAYER, 0x1D30), data(r, THROWN + 0x330, 32), data(r, addr("osc.9081"), 16)


class PlayerBeginUpdate(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires original GR8E69 and optional Unicorn")
        if not (CANDIDATE / "compiled.elf").exists():
            raise unittest.SkipTest("Run reconstruct.py first")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, mode, controls):
        case = mode, controls
        original = ppc.normalized(frame(ppc.Run(), case))
        candidate = ppc.normalized(frame(ppc.Run(CANDIDATE), case))
        self.assertEqual(original[0], candidate[0])
        for first, second in zip(original[1:], candidate[1:]):
            self.assertEqual([i for i, (x, y) in enumerate(zip(first, second)) if x != y], [])
        if mode in ("resize", "resize_air"):
            self.assertEqual(struct.unpack_from(">f", original[1], 0x270)[0], 2.75)
        if mode == "multi_air":
            x, y = struct.unpack_from(">ff", original[1], 0x240)
            self.assertAlmostEqual(math.hypot(x, y), 0.12 * 0.7)
        return original[0]

    def test_movement(self):
        for mode in ("walk", "air", "climb", "halt"):
            with self.subTest(mode=mode):
                trace = self.check(mode, {6: -100, 7: 48, 8: 12, 9: -32, 113: 1})
                self.assertEqual(trace[-1], ("hint",))
                self.assertEqual("probe" in [e[0] for e in trace], mode != "climb")
        self.assertIn(("sound", 1, 1, 0, 1), self.check("jump", {10: 1}))

    def test_ground_contact_sound_flag(self):
        for mode, expected in (("air", 0), ("peek_contact", 1), ("other_contact", 1), ("climb", 0)):
            with self.subTest(mode=mode):
                trace = self.check(mode, {})
                self.assertEqual([c[1] for c in trace if c[0] == "sound"], [expected])
                self.assertEqual([c[1] for c in trace if c[0] == "pass"], [] if mode == "climb" else [1, 0])

    def test_capsule_end_is_read_again_after_movement(self):
        for mode, grounded in (("resize", 1), ("resize_air", 0)):
            with self.subTest(mode=mode):
                trace = self.check(mode, {})
                self.assertIn(("resize", 1.625), trace)
                self.assertIn(("sound", grounded, 0, 0, 1), trace)

    def test_multiplayer_air(self):
        trace = self.check("multi_air", {6: -100, 7: 48, 8: 12, 9: -32, 113: 1})
        self.assertIn(("sound", 0, 0, 0, 1), trace)
        self.assertNotIn(("hint",), trace)

    def test_fall_damage(self):
        trace = self.check("landing", {})
        self.assertEqual([e[1] for e in trace if e[0] == "hit"], [1, 3, 4, 2])
        self.assertIn(("fall", 225, 12, 0), trace)

    def test_weapon_inputs(self):
        for mode, value, aiming in (("aim", 32, False), ("aim", 33, True), ("held", 16, False), ("held", 17, True)):
            with self.subTest(mode=mode, value=value):
                trace = self.check(mode, {15: value, 13: 1, 22: 1})
                self.assertEqual(("peek",) in trace, aiming)
                self.assertIn(("light", WEAPON + 0x2A4, 1), trace)
        trace = self.check("release", {})
        self.assertEqual([e[2] for e in trace if e[0] == "event"], [149, 150])

    def test_mounts(self):
        for mode in ("acquire", "reject", "turret", "hierarchy", "fixed"):
            with self.subTest(mode=mode):
                trace = self.check(mode, {8: 110, 9: 64, 13: 1})
                events = [e[2] for e in trace if e[0] == "event"]
                self.assertEqual(170 in events, mode == "reject")
                self.assertEqual(22 in events, mode == "turret")
                if mode == "hierarchy":
                    self.assertEqual(
                        [e[1:3] for e in trace if e[0] == "hier update"],
                        [(GUN, 1), (GUN, 0), (GUN + 0x1000, 0)],
                    )
                    self.assertIn(("pitch", (1, 0, 0), 0), trace)

    def test_alternate_input(self):
        for axis in (130, 132):
            trace = self.check("axis" + str(axis), {15: 80, axis: -40})
            self.assertIn(("buttons", 0, 1, 14), trace)
            self.assertIn(("input", 0, axis), trace)
        trace = self.check("binocular", {12: 1, 133: -80})
        self.assertIn(("activate", TRIGGER, 0), trace)
        self.assertIn(("free",), trace)

    def test_impulse_and_state(self):
        self.assertEqual(sum(e[0] == "clamp" for e in self.check("impulse", {10: 1})), 3)
        self.assertIn(("death", 1), self.check("death", {6: -60}))
        self.assertNotIn(("hint",), self.check("multi", {6: -80, 8: 45, 9: 63, 113: 1}))

    def test_look_trigger(self):
        self.assertIn(("event", TRIGGER, 265, 0, SCRIPT, 0), self.check("trigger", {}))
