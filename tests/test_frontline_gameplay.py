"""Compare selected GR8E69 gameplay paths with native PPC reconstructions.

These tests exercise individual functions with controlled external calls.
They need the pinned original, local builds and optional Unicorn.
"""

from pathlib import Path
import struct
import unittest
from unittest.mock import patch

import test_explosion_grenade as ppc

ROOT = Path(__file__).resolve().parents[1]
COMPARE = ROOT / "build/comparisons"
UNITS = ROOT / "build/reconstruction/units"
OBJ, OTHER, VT, TABLE, DATA, EXTRA, ENTRY, TEMP = [
    0x10010000 + i * 0x3000 for i in range(8)
]


def memory(r, start, n):
    return bytes(r.u.mem_read(start, n))


def global_addr(name):
    return ppc.symbols[name]["address"]


def database(r, case):
    r.wf(OBJ + 16, 11, 12, 13, 14, 15, 16, 17, 18)
    if case == "tree":
        # One group and one leaf, with a null back child.
        r.wr(DATA + 20, 1, 1, 1, 0, 0x100, 0x140, 0x180, 0x200, 0)
        r.wr(DATA + 0x100, 0x240, 0x24C, 0x258)
        r.wr(DATA + 0x150, 1, 0x100)
        r.wr(DATA + 0x180 + 64, 1, 0x140)
        r.wr(DATA + 0x200, 1, 0x180, 0)
        r.wf(DATA + 56, 4, 6, 8, 0, -1, 0, 1, 0, 0, 0, 0, 1, 5, 7, -2)
    r.call("Init__10CCDBObjectP3CDB", OBJ, 0 if case == "null" else DATA)
    if case == "tree":
        assert r.rf(OBJ + 16) == (2.0, 5.0, -6.0)
        assert r.rf(OBJ + 32) == (8.0, 9.0, 2.0)
    return memory(r, OBJ, 48), memory(r, DATA, 0x220)


def animated(r, case):
    broad, update, depth, ranks, report, first = case
    r.wr(OBJ + 32, not update, DATA, OTHER, 0, EXTRA)
    r.wr(DATA, len(ranks) << 8)
    r.wr(EXTRA, TABLE)
    r.wr(EXTRA + 188, ENTRY, len(ranks))
    r.wr(ENTRY, TABLE)
    r.wr(TEMP, ENTRY, EXTRA)
    r.wr(global_addr("_7CMatrix.s_ClassInit"), 1)
    r.slot(TABLE, 152, lambda: r.tracecall("matrix", r.rr(3)))
    r.slot(TABLE, 448, lambda: r.rr(3) if (r.rr(3) == ENTRY) == first else 0)
    r.slot(TABLE, 784, lambda: r.tracecall("near", r.rr(3), r.rr(4)))
    r.at("TestCollision__C10CVolSphereRC6CLine3R10CCollisionb", lambda: broad)
    r.at(
        "TransformSubVols__15CAnimatedVolumePC7CMatrixUiRC7CMatrix",
        lambda: r.tracecall("transform", r.rr(3), r.rr(4), r.rr(5)),
    )
    for i, rank in enumerate(ranks):
        r.wr(DATA + 64 + i * 76, rank, 100 + i)
        r.wr(OTHER + i * 80, VT)

    def capsule():
        i = (r.rr(3) - OTHER) // 80
        r.tracecall("capsule", i)
        if depth[i] is None:
            return 1
        r.wf(r.rr(5) + 12, depth[i])
        r.wr(r.rr(5) + 16, 0x80000000)
        r.wr(r.rr(5) + 24, 2, TEMP + 64)
        r.wf(TEMP + 64, 0, 0, 1, 1, 2, 3, 4, 1, -0.05)
        return 2

    r.slot(VT, 104, capsule)
    r.at(
        "AddContact__10CCollisionRC12SClsnContact",
        lambda: r.tracecall("contact", memory(r, r.rr(4), 40)),
    )
    # Stack-owned capsule hits share one fixture contact. Avoid freeing it.
    r.at("_._10CCollision", lambda: None)
    result = r.call(
        "TestCollision__C15CAnimatedVolumeRC6CLine3R10CCollisionb",
        OBJ,
        ENTRY + 256,
        TEMP,
        report,
    )
    return result, r.trace, memory(r, TEMP, 36)


def player(r, case):
    kind, z, first, crouch = case
    r.wr(OTHER, VT)
    r.wr(DATA, *((OBJ, OTHER) if first else (OTHER, OBJ)))
    r.wr(DATA + 28, ENTRY)
    r.wf(ENTRY, 0, 0, z)
    r.wf(ENTRY + 32, -0.03)
    r.wr(ENTRY + 36, EXTRA)
    r.wr(EXTRA + 12, 12)
    r.wr(global_addr("g_bInMultiplayerMode"), 1)
    r.wr(OBJ + 0x1144, TEMP)
    r.wr(OBJ + 0xD44, 0x200000 if crouch else 0)
    r.wr(OBJ + 0xD4C, 0x4000000)
    r.wf(OBJ + 0x28C, 0.7)
    r.wf(OBJ + 0x10C8, 1.1)
    r.slot(VT, 232, lambda: 14 if kind == "pickup" else 1)
    for off, typ in [
        (480, "bot"),
        (448, "bullet"),
        (352, "soldier"),
        (368, "player"),
        (320, "world"),
    ]:
        r.slot(VT, off, lambda typ=typ: OTHER if kind == typ else 0)
    r.at(
        "HitPickup__13CPlayerObjectP13CStaticObject",
        lambda: r.tracecall("pickup", r.rr(4)),
    )
    r.at(
        "AddConstraints__20CClsnConstraintsBaseRC10CCollisionb",
        lambda: r.tracecall("constraints", r.rr(5)),
    )
    r.at("IsClimbable__12CSurfaceTypeUsb", lambda: 1)
    r.at("GetSoundIndex__12CSurfaceTypeUsb", lambda: 33)
    r.at("BeginCrouch__13CPlayerObject", lambda: r.tracecall("crouch"))
    r.at(
        "UpdateHeight__13CPlayerObjectf",
        lambda: r.tracecall("height", r.fr(1), r.rf(OBJ + 0x28C, 1)),
    )
    r.call("OnCollision__13CPlayerObjectRC10CCollision", OBJ, DATA)
    return (
        r.trace,
        r.rd(OBJ + 0xD44),
        r.rd(OBJ + 0x28C),
        r.rd(OBJ + 0x10C0),
        r.rd(TEMP + 0x2C0),
    )


def thrown(r, case):
    axes, recycled = case
    r.wr(OBJ + 76, DATA)
    r.wr(OBJ + 848, TABLE)
    r.wr(OBJ + 916, 0xFFFFFFFF)
    r.wr(TABLE + 8, ENTRY)
    r.wr(ENTRY + 72, EXTRA, 0, EXTRA + 16)
    r.wr(EXTRA + 8, recycled)
    r.wr(EXTRA + 24, 25)
    r.wr(OTHER, VT)
    r.wr(OTHER + 64, VT)
    spheres = iter((OTHER, OTHER + 64))

    def get_basis():
        for i, x in enumerate(axes):
            r.wf(r.rr(4 + i), x, 0, 0)

    r.at("Init__13CStaticObject", lambda: r.tracecall("base"))
    r.at("GetBasis__C11CStaticMeshR8CVector3N21", get_basis)
    r.at("GetCenter__C11CStaticMeshR8CVector3", lambda: r.wf(r.rr(4), 5, 4, 3))
    r.at("sqrtf", r.sqrt)
    r.at("AllocateSphereVolume__Fv", lambda: next(spheres))
    r.slot(VT, 152, lambda: r.wf(r.rr(3) + 12, r.fr(1)))
    for label in ("Local", "World"):
        r.at(
            "Set"
            + label
            + "BoundingVolume__13CStaticObjectQ210ISceneNode11EVolumeTypeP7IVolume",
            lambda label=label: r.tracecall(label, r.rr(4), r.rr(5)),
        )
    r.at(
        "AddObserver__8ISubjectP9IObserver",
        lambda: r.tracecall("observe", r.rr(3), r.rr(4)),
    )
    r.call("Init__13CThrownObject", OBJ)
    assert r.rf(OTHER + 12, 4) == (max(axes), 5, 4, 3)
    return r.trace, memory(r, OBJ + 768, 164), memory(r, OTHER, 96)


def combat(r, case):
    kind, level = case
    r.wr(OBJ, OTHER, DATA, EXTRA)
    r.wr(OTHER + 4, VT, ENTRY)
    r.wr(ENTRY, TABLE)
    r.wr(DATA + 0x72C, TABLE)
    r.wr(EXTRA + 8, EXTRA + 128)
    r.wr(EXTRA + 32, TEMP)
    r.slot(VT, 16, lambda: ENTRY)
    r.slot(TABLE, 248, lambda: EXTRA)
    r.slot(TABLE, 56, lambda: r.tracecall("update", r.rr(3), r.rr(4)))

    def field():
        name = r.text(r.rr(4))
        r.tracecall(name)
        return dict(
            Team=3,
            ID=22,
            HitPoints=125,
            Accuracy=level,
            TrackingDelay=level,
            ReactionDelay=level * 2,
        )[name]

    r.at("GetInt__C13TriggerObjectPCc", field)
    if kind == "manual":
        r.wr(ENTRY + 0xB84, TEMP if level else 0)
        r.wr(TEMP + 0x320, 14)
        r.at("GetCurrentWeapon__C14CSoldierObject", lambda: TEMP if level == 1 else 0)
        r.at("GetBulletSpeed__C7CWeapon", lambda: r.fw(1, 12.0))
        r.call("UpdateManualUpdateVars__22CAIFilterSoldierObject", OBJ)
    else:
        name = (
            "22CAIFilterSoldierObject" if kind == "soldier" else "19CAIFilterTankObject"
        )
        r.call("SetOneTimeVars__" + name, OBJ)
    return r.trace, r.rd(OBJ + 12), memory(r, DATA, 0x740)


def weapons(r, case):
    difficulty, multiplayer, duplicate = case
    r.wr(global_addr("g_bInMultiplayerMode"), multiplayer)
    r.wr(OTHER + 8, TABLE)
    for i in range(3, 7):
        r.wr(TABLE + 4 * i, DATA + 32 * i)
        r.wr(DATA + 32 * i + 8, 1000 + i)
    r.wr(OBJ, 0, VT)
    r.wr(VT + 4, VT + 64 if duplicate else 0)
    r.wr(VT + 80, 42)
    r.wr(ENTRY, 1, 1, 1)
    r.u.mem_write(
        ENTRY + 12,
        struct.pack(">hh", 2, 0)
        + bytes(96)
        + struct.pack(">hh", 3, 0)
        + bytes(104)
        + struct.pack(">hhI", 1, 0, 42)
        + bytes(range(104)),
    )
    r.at(
        "TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_",
        lambda: OTHER,
    )
    r.at("Get_currentDifficulty__C13CGameSettings", lambda: difficulty)

    def load():
        r.tracecall("load", r.rr(3))
        return ENTRY

    def allocate():
        r.tracecall("alloc", r.rr(4))
        return TEMP

    r.at("TLT_LoadFileFromLevelBigFile__FPCcPi", load)
    r.at("TLT_CloseFile__FPv", lambda: r.tracecall("close", r.rr(3)))
    r.at("DebugMsg__FPCce", lambda: r.tracecall("debug", r.text(r.rr(3))))
    r.at("DWI_alloc", allocate)
    insert = next(
        s
        for s in ppc.symbols
        if s.startswith(
            "insert_unique__Q24_STLt8_Rb_tree5ZiZQ24_STLt4pair2ZCiZP23WeaponProperties_struct"
        )
        and "RCQ24_STLt4pair" in s
        and "iterator" not in s
    )
    r.at(insert, lambda: r.tracecall("insert", r.rd(r.rr(5)), r.rd(r.rr(5) + 4)))
    r.call("LoadWeaponParameters__14CWeaponFactory", OBJ)
    return r.trace, r.rd(OBJ + 68), memory(r, TEMP, 108)


class GameplayComparisons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires GR8E69 and optional Unicorn")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, body, cases):
        # A promoted unit can still have a stale comparison object on disk.
        exact = ROOT / "config/GR8E69" / (unit + ".json")
        candidate = UNITS / unit if exact.exists() else COMPARE / ("compare_" + unit)
        if not (candidate / "compiled.elf").exists():
            self.skipTest("Run reconstruct.py and comparisons.py first")
        # The first two AI functions have different lengths. Read the native
        # entry points from the built ELF for calls into the comparison unit.
        elf = ppc.Elf32((candidate / "compiled.elf").read_bytes())
        entries = {
            s["name"]: s for s in elf.symbols() if s["type"] == 2 and s["section"]
        }
        for case in cases:
            with self.subTest(case=case):
                original = ppc.normalized(body(ppc.Run(), case))
                with patch.dict(ppc.symbols, entries):
                    native = ppc.normalized(body(ppc.Run(candidate), case))
                self.assertEqual(original, native)

    def test_database(self):
        self.check("cdbobject_init", database, ["null", "empty", "tree"])

    def test_animated(self):
        self.check(
            "animated_volume_line",
            animated,
            [
                (1, False, [], [], True, True),
                (2, True, [], [], True, True),
                (2, False, [None], [1], False, False),
                (2, True, [0.2, 0.4], [1, 2], True, True),
                (2, False, [0.7, 0.1], [1, 1], True, False),
                (2, True, [-0.4, 0.1], [1, 1], False, True),
            ],
        )

    def test_player(self):
        self.check(
            "player_on_collision",
            player,
            [
                (kind, 1, False, False)
                for kind in ("bot", "pickup", "bullet", "soldier", "player", "world")
            ]
            + [
                ("world", 0.2, True, False),
                ("world", -1, True, False),
                ("world", -1, True, True),
            ],
        )

    def test_combat(self):
        self.check(
            "ai_filter_combat",
            combat,
            [
                (kind, level)
                for kind in ("soldier", "tank", "manual")
                for level in (0, 1, 2, 3)
            ],
        )

    def test_thrown(self):
        self.check(
            "thrown_init", thrown, [((3, 1, 2), 1), ((1, 3, 2), 0), ((1, 2, 3), 1)]
        )

    def test_weapons(self):
        self.check(
            "weapon_factory_load",
            weapons,
            [(1, 0, False), (2, 0, False), (3, 0, True), (4, 0, False), (1, 1, False)],
        )


if __name__ == "__main__":
    unittest.main()
