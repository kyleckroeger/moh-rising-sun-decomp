"""Isolated GR8E69 player tests. The game loop and graphics hardware are not run.

The fixtures compare original and recompiled PPC calls with the same player,
input, event, trigger and camera state. Requires the pinned original and Unicorn.
"""

import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc

ROOT = Path(__file__).resolve().parents[1]
COMPARE = ROOT / "build/comparisons"
UNITS = ROOT / "build/reconstruction/units"
PLAYER = 0x10010000
WORLD = PLAYER + 0x50
CAMERA = PLAYER + 0x90
PATH = PLAYER + 0xD44
FLAGS = PLAYER + 0xD4C
WEAPON = 0x10018000
TABLE = 0x10020000


def addr(symbol):
    return ppc.symbols[symbol]["address"]


def data(r, address, length):
    return bytes(r.u.mem_read(address, length))


def initialize(r):
    r.wr(PLAYER, TABLE)
    r.wr(addr("_7CMatrix.s_ClassInit"), 1)
    r.wr(addr("g_bInMultiplayerMode"), 0)
    r.wr(addr("g_bCoopMultiplayer"), 0)
    for matrix in (WORLD, CAMERA):
        r.wf(matrix, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 2, 3, 1)
    r.wf(PLAYER + 0xDB0, 0.0, 0.5, 1.3, 1.0)
    r.wf(PLAYER + 0x260, 7, 8, 9, 1)
    r.at("sqrtf", r.sqrt)

    def rotation():
        r.tracecall("rotation", r.rf(r.rr(4)), r.fr(1))
        r.wf(r.rr(3), 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)

    r.at("BuildRot__7CMatrixRC8CVector3f", rotation)
    r.at("BuildRotZ__7CMatrixf", lambda: r.tracecall("yaw", r.rr(3), r.fr(1)))
    r.at(
        "SetTMLocalToWorld__7CCameraRC7CMatrix",
        lambda: r.tracecall("camera", r.rr(3), r.rf(r.rr(4), 16)),
    )
    r.at("AttemptUpdate__7CCameraf", lambda: r.tracecall("update", r.rr(3), r.fr(1)))


def capsule(r, case):
    crouch, height, speed, radius, peek = case
    initialize(r)
    r.wr(PATH, 0x00200001 | (0x00100000 if peek else 0))
    r.wf(PLAYER + 0x270, height)
    r.wf(PLAYER + 0x28C, speed)
    r.wf(PLAYER + 0x18C, radius)
    r.at(
        "TransformedCopy__11CVolCapsuleRC7IVolumeRC7CMatrix",
        lambda: r.tracecall("transform", r.rr(3), r.rr(4), r.rr(5)),
    )
    r.fw(1, 1.0)
    name = (
        "StartPlayerCrouched__13CPlayerObject"
        if crouch
        else "UpdateHeight__13CPlayerObjectf"
    )
    r.call(name, PLAYER)
    # Set invalidates both length caches. Ignore their uninitialized payloads.
    line = PLAYER + 0x190
    return (
        r.trace,
        r.rd(PATH),
        r.rd(PLAYER + 0x270),
        data(r, line, 48),
        data(r, line + 56, 8),
    )


def peek(r, case):
    flags, value, dx = case
    initialize(r)
    r.wr(PATH, flags)
    r.wr(PLAYER + 0x10DC, 3)
    r.wf(PLAYER + 0xDE0, 1.0 + dx, 2.0, 3.0, 1.0)
    r.wf(PLAYER + 0x274, 0.2)
    r.wf(PLAYER + 0x240, 10, 11, 12, 1)

    def user_input():
        r.tracecall("input", r.rr(3), r.rr(4), r.rr(5))
        return value

    r.at("GetValue__C13CInputManagerUcUs", user_input)
    r.call("PeekLeftRight__13CPlayerObject", PLAYER)
    return (
        r.trace,
        r.rd(PATH),
        r.rd(PLAYER + 0xE54),
        r.rf(WORLD + 48),
        r.rf(PLAYER + 0xDF0),
        r.rf(PLAYER + 0x240),
    )


def sound(r, case):
    moving, start, fall, dt, speed, timer, flags, coop, multi = case
    initialize(r)
    r.wr(addr("g_bInMultiplayerMode"), multi)
    r.wr(addr("g_bCoopMultiplayer"), coop)
    r.wf(addr("PLAYERS_VELOCITY_SOUND_RATE"), 0.1)
    r.wf(addr("PHYS_RUNSPEED"), 0.08)
    r.wf(addr("MP_SPEED_SCALE"), 0.75)
    r.wr(PATH, flags)
    r.wf(PLAYER + 0xD50, timer)
    r.wf(PLAYER + 0x230, speed, 0, 3, 1)
    r.u.mem_write(PLAYER + 0x10C0, struct.pack(">hh", 0 if start else 51, 0))
    r.at(
        "SendEvent__17OpCodesSoundEvent",
        lambda: r.tracecall("sound", data(r, r.rr(3), 60)),
    )
    r.at(
        "MakeNoise__FP10ISceneNodeifi",
        lambda: r.tracecall("noise", r.rr(3), r.rr(4), r.fr(1), r.rr(5)),
    )
    r.fw(1, fall)
    r.fw(2, dt)
    r.call("PlaySounds__13CPlayerObjectbT1ff", PLAYER, moving, start)
    return r.trace, r.rd(PLAYER + 0x10C0), r.rd(PLAYER + 0xD50), r.rd(FLAGS)


def facing(r, case):
    flags, mp, yaw, pitch, recoil, weapon = case
    initialize(r)
    r.wr(PATH, flags)
    r.wr(addr("g_bInMultiplayerMode"), mp)
    r.wf(PLAYER + 0x274, yaw, pitch, 0.1, -0.2, 0, 0)
    r.wf(PLAYER + 0xE4C, 0.3, recoil)
    r.wf(PLAYER + 0x1130, -0.2, pitch)
    r.wf(WEAPON + 0x394, 8.0)
    r.at("GetCurrentPlayerWeapon__C13CPlayerObject", lambda: WEAPON if weapon else 0)
    r.at(
        "UpdatePlayer__Q213CPlayerObject12LookAtTargetRC7CMatrixRfT2f",
        lambda: r.tracecall("look", r.rr(3), r.rr(4), r.rr(5), r.rr(6), r.fr(1)),
    )
    for symbol in (
        "DetectTargets__Q213CPlayerObject10TargetFindR7CMatrix",
        "ChooseTarget__Q213CPlayerObject10TargetFind",
        "ClearTargets__Q213CPlayerObject10TargetFind",
    ):
        r.at(symbol, lambda symbol=symbol: r.tracecall(symbol, r.rr(3)))

    def shake():
        r.tracecall("shake", r.rr(3), r.rr(4), r.rr(5), r.fr(1))
        r.wf(r.rr(4), 0.02)
        r.wf(r.rr(5), 0.03)

    def random_signed():
        r.tracecall("random", r.fr(1), r.fr(2))
        r.fw(1, -0.05)

    r.at("ShakeCamera__13CPlayerObjectRfT1f", shake)
    r.at("MathFunRandomRealSigned__Fff", random_signed)
    r.at("UpdateMovePath__13CPlayerObjectf", lambda: r.tracecall("path", r.fr(1)))
    r.fw(1, 0.5)
    r.call("AttemptUpdateFacing__13CPlayerObjectf", PLAYER)
    return (
        r.trace,
        r.rf(PLAYER + 0x274, 6),
        r.rf(PLAYER + 0xE4C, 2),
        r.rf(PLAYER + 0x1130),
        r.rd(addr("angVelX")),
        r.rd(addr("angVelZ")),
        data(r, CAMERA, 64),
    )


def attempt(r, case):
    flags, control, mp, coop, velocity = case
    initialize(r)
    r.wr(PATH, flags)
    r.wr(FLAGS, control | 0x4000)
    r.wr(addr("g_bInMultiplayerMode"), mp)
    r.wr(addr("g_bCoopMultiplayer"), coop)
    r.wf(addr("g_MPAnimMeshZOffset"), 0.05)
    r.wf(PLAYER + 0x274, 0.4, -0.1, 0, 0, 0.1, 0.2)
    r.wf(PLAYER + 0x230, 0.5, -0.3, velocity)
    r.wf(PLAYER + 0x10A0, 9, 8, 7, 1, 0.2, 0.3)
    r.wr(PLAYER + 0x10BC, 1)
    for offset in (0x29C, 0x2B4, 0x2CC, 0xD40):
        r.wr(PLAYER + offset, 77)
    r.at(
        "AttemptUpdateFacing__13CPlayerObjectf",
        lambda: r.tracecall("face", r.rr(3), r.fr(1)),
    )
    r.at(
        "UpdateHeight__13CPlayerObjectf",
        lambda: r.tracecall("height", r.rr(3), r.fr(1)),
    )
    r.slot(TABLE, 72, lambda: r.tracecall("volumes", r.rr(3)))

    def aim():
        r.tracecall("aim", r.rr(3), r.rr(6))
        r.wf(r.rr(4), -0.2)
        r.wf(r.rr(5), 0.1)

    r.at("UpdatePlayer__Q213CPlayerObject9AimAdjustRfT1RC7CCamera", aim)
    r.fw(1, 1.5)
    r.call("AttemptUpdate__13CPlayerObjectf", PLAYER)
    return (
        r.trace,
        r.rd(PATH),
        r.rd(FLAGS),
        r.rf(PLAYER + 0x230),
        r.rf(PLAYER + 0x274, 2),
        data(r, WORLD, 128),
        r.rd(PLAYER + 0x10C8),
        data(r, PLAYER + 0x290, 64),
        r.rd(PLAYER + 0xD40),
    )


def mounted(r, case):
    hierarchy, multi, turret, override, busy, release = case
    initialize(r)
    root, child, mesh, obj, trigger, props, alternate, current, body, text = [
        0x10030000 + i * 0x2000 for i in range(10)
    ]
    r.wr(addr("g_bInMultiplayerMode"), multi)
    r.wr(addr("g_NumPlayers"), 2)
    r.wf(addr("CAMERA_STAND_OFFSET"), 0, 0.1, 1.1, 1)
    r.wr(addr("g_pMGTriggerObject") + 12, trigger + 80, trigger, 0)
    r.wr(PLAYER + 0x220, obj)
    r.wr(PLAYER + 0xE70, current)
    r.wr(PLAYER + 0xE8C, WEAPON, WEAPON, WEAPON if turret else WEAPON + 0x1000)
    r.wr(PLAYER + 0x1144, body)
    r.wr(WEAPON + 0x300, props)
    r.wf(WEAPON + 0x310, 0.25)
    r.wr(props + 4, 0xA0005)
    r.wr(props + 12, 0xB0000)
    r.wr(obj + 8, trigger)
    r.u.mem_write(text, b"gun\0")
    for part in (root, child):
        r.wr(part, TABLE)
        r.wr(part + 76, part + 100)
        r.wr(part + 100, mesh)
        r.wf(part + 0x9F0 + 16, 0.5, 0.25, 0.125)
    r.wr(mesh + 48, 4)
    for i, code in enumerate((0x48C00881, 0xE6E804D5, 0xE6E804D5, 0x11BC0F1F)):
        node = mesh + 80 * (i + 1)
        r.u.mem_write(node, data(r, WORLD, 64))
        r.wf(node + 48, i, i, i + 2)
        r.wr(node + 64, code)

    def get_position():
        r.tracecall("position", r.rr(3))
        r.wf(r.rr(4), 5, 6, 7)

    def get_float():
        key = r.text(r.rr(4))
        r.tracecall("float", key)
        values = {
            "MaxHorizontalAngle": 18,
            "MaxVerticleAngle": 60,
            "MuzzleFlashScale": 2 if override else 0,
            "TurretTurnScale": 1.5,
        }
        r.fw(1, values[key])

    def get_bool():
        key = r.text(r.rr(4))
        r.tracecall("bool", key)
        return turret if key == "Turret" else override

    def get_string():
        r.tracecall("string", r.text(r.rr(4)))
        return text

    def string_crc():
        r.tracecall("crc", r.text(r.rr(3)))
        return 12345

    def trigger_matrix():
        r.tracecall("trigger_matrix", r.rr(3))
        r.u.mem_write(r.rr(4), data(r, WORLD, 64))

    def angles():
        r.tracecall("angles")
        r.wf(r.rr(4), 1.8)
        r.wf(r.rr(5), 0.0)
        r.wf(r.rr(6), -0.2)

    r.slot(TABLE, 304, lambda: r.rr(3) if hierarchy else 0)
    r.slot(TABLE, 248, lambda: obj)
    r.slot(TABLE, 232, lambda: 17)
    r.slot(TABLE, 240, lambda: r.tracecall("collision", r.rr(3), r.rr(4)))
    r.slot(TABLE, 168, get_position)
    r.slot(TABLE, 568, lambda: r.tracecall("reset", r.rr(3), r.rf(r.rr(4), 16)))
    r.at("GetSubObject__11CHierObjecti", lambda: child if r.rr(4) == 2 else 0)
    r.at("GetBool__C13TriggerObjectPCc", get_bool)
    r.at("GetFloat__C13TriggerObjectPCc", get_float)
    r.at("GetInt__C13TriggerObjectPCc", lambda: 60)
    r.at("GetString__C13TriggerObjectPCc", get_string)
    r.at("GetStringCRC__FPCc", string_crc)
    r.at("GetChildType__C13TriggerObject", lambda: 0xF6798FE8 if override else 0)
    r.at(
        "GetWeaponPropertiesByCRC__14CWeaponFactoryiPi",
        lambda: alternate if override else 0,
    )
    r.at("GetBulletByCRC__14CBulletFactoryUi", lambda: 13)
    r.at("GetCRC__C13TriggerObjectPCc", lambda: 0x456 if override else 0)
    r.at("DoneReloading__7CWeapon", lambda: r.tracecall("reload", r.rr(3)))
    r.at("SearchForClosestMachineGun__FP10ISceneNodef", lambda: 1)
    r.at("IsMGUsed__FP13TriggerObject", lambda: busy)
    r.at(
        "MarkMGAsUsed__FP13TriggerObjectb",
        lambda: r.tracecall("used", r.rr(3), r.rr(4)),
    )
    r.at(
        "BSObjectTriggerEvent__FP8BSObjectUsPvT0b",
        lambda: r.tracecall("event", r.rr(3), r.rr(4), r.rr(7)),
    )
    r.at(
        "Shoot__7CWeapon16EWeaponShootTypeff",
        lambda: r.tracecall("shoot", r.rr(3), r.rr(4), r.fr(1), r.fr(2)),
    )
    r.at("GetAttachPoint__14CSoldierObjectPCc", lambda: 2)
    r.at(
        "SetDrawDelay__19CPlayerWeaponObjecti",
        lambda: r.tracecall("draw", r.rr(3), r.rr(4)),
    )
    r.at("ToEulerXYZ__C7CMatrixRfN21", angles)
    r.at("GetMatrix__C13TriggerObjectR7CMatrix", trigger_matrix)
    r.at(
        "SetRotation__11CHierObjectR11CQuaternion",
        lambda: r.tracecall("release", r.rr(3), r.rf(r.rr(4), 4)),
    )

    def snapshot():
        return (
            data(r, PATH, 0x1050 - 0xD44),
            data(r, WEAPON + 0x300, 20),
            data(r, props, 16),
            data(r, alternate, 16),
            r.rd(root + 0x988),
            r.rd(child + 0x988),
            r.rd(current + 0x3F0),
            r.rd(body + 3064 + 2 * 112),
            data(r, WORLD, 128),
        )

    name = "SetUsingMountedMachineGun__13CPlayerObjectbP13CStaticObject"
    r.call(name, PLAYER, 1, root)
    started = snapshot()
    if release:
        if release == 2:
            r.wr(PATH, (r.rd(PATH) & ~0x800) | 0x8000)
        r.call(name, PLAYER, 0, 0)
    return r.trace, started, snapshot()


cases = {
    "player_set_mounted": (
        mounted,
        [
            (0, 0, 0, 0, 0, 0),
            (0, 1, 1, 1, 1, 1),
            (0, 1, 0, 1, 0, 2),
            (1, 0, 0, 0, 1, 1),
            (1, 0, 1, 0, 0, 2),
            (1, 1, 0, 1, 0, 2),
        ],
    ),
    "player_play_sounds": (
        sound,
        [
            (1, 1, 5.0, 1, 0.2, 0, 0, 0, 0),
            (0, 0, 4.0, 1, 0, 0, 0, 0, 0),
            (1, 1, 0.25, 1, 0, 1, 0, 0, 0),
            (1, 0, 0, 1, 0.1, 1, 0, 0, 0),
            (1, 0, 5, 12, 0.12, 0, 0, 0, 1),
            (1, 0, 0, 1, 0.05, 0, 0, 1, 0),
            (0, 0, 0, 1, 0.05, 0, 0x800000, 0, 0),
            (1, 0, 0, 1, 0.3, 0.2, 0x80000, 0, 0),
        ],
    ),
    "player_start_crouched": (capsule, [(1, 1.1, 0, 0.39, 0)]),
    "player_update_height": (
        capsule,
        [
            (0, 0.9, 0.4, 0.39, 0),
            (0, 0.5, -0.1, 0.39, 0),
            (0, 0.8, 0, 0.39, 0),
            (0, 0.75, 0.1, 0.39, 1),
            (0, 0.7, 0, 2, 1),
        ],
    ),
    "player_peek_side": (
        peek,
        [
            (0x1000000, 127, 0),
            (0, 127, 0),
            (0x40000000, 127, 0.3),
            (0x100000, -60, 0.5),
            (0x100000, 0, 0.4),
            (0, 1, 0.04),
            (0, 0, 0.3),
        ],
    ),
    "player_attempt_facing": (
        facing,
        [
            (0x8000, 0, 0, 0, 0, 0),
            (0x200, 1, 0.5, 0.3, 0.1, 1),
            (0, 0, -3.14, 2, 0.2, 0),
            (0, 0, 3.5, -2, 0.0001, 1),
            (0, 1, 1, -0.5, 0.01, 1),
        ],
    ),
    "player_attempt": (
        attempt,
        [
            (0, 0, 0, 0, 0),
            (0x8000, 0, 0, 1, 0),
            (0x200, 0, 0, 0, 1),
            (0x200, 0x80000000, 1, 0, 0),
            (0x08000200, 0xA0000000, 1, 0, 0),
            (0x10000000, 0, 0, 0, -0.4),
            (0x10000000, 0, 0, 0, 0.5),
            (0xF0000000, 0, 0, 0, -0.1),
        ],
    ),
}


class PlayerComparisons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires original GR8E69 and optional Unicorn")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit):
        candidate = COMPARE / ("compare_" + unit)
        if not (candidate / "compiled.elf").exists():
            candidate = UNITS / unit
        if not (candidate / "compiled.elf").exists():
            self.skipTest("Run reconstruct.py and comparisons.py first")
        body, inputs = cases[unit]
        for case in inputs:
            with self.subTest(case=case):
                ppc.compare(candidate, case, body)

    def test_play_sounds(self):
        self.check("player_play_sounds")

    def test_start_crouched(self):
        self.check("player_start_crouched")

    def test_update_height(self):
        self.check("player_update_height")

    def test_peek_side(self):
        self.check("player_peek_side")

    def test_attempt_facing(self):
        self.check("player_attempt_facing")

    def test_attempt(self):
        self.check("player_attempt")

    def test_set_mounted(self):
        self.check("player_set_mounted")


if __name__ == "__main__":
    unittest.main()
