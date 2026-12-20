"""Isolated GR8E69 bot and grenade checks. Calls to other units are stubbed."""

import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
BOT, SET, TABLE, GUN, PROP, GRENADE, SCRIPT, VT = (0x10100000 + i * 0x10000 for i in range(8))


def address(name):
    return ppc.symbols[name]["address"]


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class BotWeapons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest("Requires GR8E69")
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, cases, run):
        path = UNITS / unit
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        for case in cases:
            with self.subTest(case=case):
                for source in (None, path):
                    run(Run(source), *case)

    def test_grenade_weapon_caches(self):
        def run(r, alternate):
            r.wr(SCRIPT + 32, SET)
            r.wr(SET, VT)
            r.slot(VT, 40, lambda: BOT)
            r.wr(BOT + 0xB84, GUN)
            r.wr(GUN + 0x300, PROP)
            r.u.mem_write(PROP + 0x62, struct.pack(">H", alternate))
            r.at("AddWeapon__14CSoldierObjectiii", lambda: r.tracecall("add", r.rr(3), r.rr(4), r.rr(5), r.rr(6)))
            r.at("SetCurrentWeapon__14CSoldierObjectiib", lambda: r.tracecall("set", r.rr(3), r.rr(4), r.rr(5), r.rr(6)))

            def crc():
                self.assertEqual(r.text(r.rr(3)), "Grenade")
                r.tracecall("hash")
                return 115

            r.at("GetStringCRC__FPCc", crc)
            for prefix in ("", "Soldier_"):
                for first in (True, False):
                    r.trace.clear()
                    stack, slots = r.script([0, SCRIPT])
                    r.call("BIFunc_" + prefix + "GiveEnemyGrenadeWeapon__FPPiPv", stack, BOT)
                    self.assertEqual(r.rd(stack), slots)
                    expected = [("hash",)] if first else []
                    expected.extend([("add", BOT, 3, 115, 999), ("set", BOT, 3, alternate, 0)])
                    self.assertEqual(r.trace, expected)

        self.check("script_enemy_grenade_weapon", [(0,), (1,)], run)

    def test_weapon_set(self):
        def run(r, one_weapon, grenade_crc):
            r.wr(SET + 8, TABLE)
            for index, values in enumerate(([grenade_crc], [11, 12], [1, 0], [9], [17, 4]), 1):
                entry = TABLE + index * 64
                r.wr(TABLE + index * 4, entry)
                r.wr(entry, 0, len(values), *values)
            r.wr(address("g_bBotsStartWithOneWeapon"), one_weapon)
            r.wr(address("g_bBotStartWeapon"), 1)
            r.at("TLT_FindNextResourceByTypeAndVal__F13TLTResourceIDiiP24LevelFileContentsStruct_", lambda: SET)
            r.at("AddWeapon__14CSoldierObjectiii", lambda: r.tracecall("add", r.rr(4), r.rr(5), r.rr(6)))
            r.at("DebugMsg__FPCce", lambda: None)

            def create():
                r.tracecall("create", r.rr(4), r.rr(5), r.rr(6))
                return GRENADE

            r.at("CreateWeaponByCRC__14CWeaponFactoryiP10ISceneNodei", create)
            r.call("AddWeaponSet__10CBotObject", BOT)
            amounts = [0, 4] if one_weapon else [17, 0]
            expected = [("add", i, 11 + i, amount) for i, amount in enumerate(amounts)]
            if grenade_crc:
                expected.append(("create", grenade_crc, BOT, 9))
            self.assertEqual(r.trace, expected)
            self.assertEqual(r.rd(BOT + 0x1B1C), GRENADE if grenade_crc else 0)
            for i, amount in enumerate(amounts):
                self.assertEqual(r.rd(BOT + 0x1A44 + 40 * i), int(amount != 0))

            weapons = [GUN, GUN + 0x1000]
            r.u.mem_write(PROP + 0x12, struct.pack(">H", 7))
            for weapon in weapons + [GRENADE]:
                r.wr(weapon + 0x300, PROP)
                r.wr(weapon + 0x30C, 0xFFFFFFFF)
            r.at("GetWeapon__C14CSoldierObjecti", lambda: weapons[r.rr(4)])
            r.at("GetGrenade__10CBotObject", lambda: r.rd(BOT + 0x1B1C))
            r.at("DoneReloading__7CWeapon", lambda: r.tracecall("reload", r.rr(3)))
            r.trace.clear()
            r.call("ResetWeaponSet__10CBotObject", BOT)
            if grenade_crc:
                weapons.append(GRENADE)
                amounts.append(9)
            self.assertEqual(r.trace, [("reload", weapon) for weapon in weapons])
            for weapon, amount in zip(weapons, amounts):
                self.assertEqual(r.rd(weapon + 0x30C), min(7, amount) << 16)

        self.check("ai_BotWeaponSet", [(0, 0), (1, 71)], run)

    def test_grenade_timing(self):
        def run(r, clock, cooldown):
            r.wr(BOT + 0x15A8, SET)
            r.wf(SET + 0x30, 1, 2, 3)
            r.wf(BOT + 0x1EF8, 30, 9)
            r.wf(GRENADE + 0x310, cooldown)
            r.at("BeginUpdate__14CSoldierObjectf", lambda: None)
            r.at("GetClock__10CBotObject", lambda: r.fw(1, clock))
            r.at("GetGrenade__10CBotObject", lambda: GRENADE)
            r.at("Shoot__7CWeapon16EWeaponShootTypeff", lambda: r.tracecall("shoot", r.rr(4), r.fr(1), r.fr(2)))
            r.at("Update__7CWeaponfb", lambda: r.tracecall("update", r.fr(1), r.rr(4)))
            r.at("DoneReloading__7CWeapon", lambda: r.tracecall("done"))
            r.fw(1, 2)
            r.call("BeginUpdate__10CBotObjectf", BOT)
            expected = []
            if clock > 30:
                self.assertEqual(r.rf(GRENADE + 0x340), (1, 2, 4))
                expected = [("shoot", 0, 9, -1), ("update", 2, 0), ("shoot", 1, 0, -1)]
                if cooldown <= 0:
                    expected.append(("done",))
            self.assertEqual(r.trace, expected)
            self.assertEqual(r.rd(BOT + 0x1C74), int(clock > 30 and cooldown > 0))

        self.check("ai_BotFrame", [(30, 0), (31, 1), (31, 0)], run)
