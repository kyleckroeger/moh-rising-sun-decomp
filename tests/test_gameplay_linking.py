"""Isolated GR8E69 PowerPC checks for enemy selection and controller handling."""

from pathlib import Path
import struct
import unittest

import test_explosion_grenade as ppc

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
BOT, SELF, TARGET, VT, NODE = (0x10100000 + i * 0x10000 for i in range(5))


def address(name):
    return ppc.symbols[name]["address"]


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class GameplayLinking(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest("Requires GR8E69")
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, cases, run):
        path = UNITS / unit
        if not (path / "compiled.elf").is_file():
            self.skipTest("Build " + unit + " first")
        for case in cases:
            with self.subTest(case=case):
                for code in (None, path):
                    run(ppc.Run(code), *case)

    def test_enemy_selection(self):
        def run(r, visible, previous, last_seen, selected):
            info = BOT + 0x1790
            earlier = info if previous else 0
            r.wr(BOT + 0x15A8, SELF)
            r.wr(BOT + 0x1A10, earlier)
            r.wr(address("g_bTeamDM"), 0)
            r.wr(TARGET + 0x72C, VT)
            r.wr(NODE, VT + 0x100)
            r.wf(TARGET + 0x30, 3, 4, 0)
            r.wf(info + 48, last_seen)
            r.wf(info + 60, 9)
            r.wf(info + 72, 3)
            r.wf(info + 80 + 72, 5)
            r.wf(info + 160 + 72, 4)
            r.at("GetClock__10CBotObject", lambda: r.fw(1, 42))
            r.at("GetpEnemyInfo__10CBotObjectUi", lambda: info + r.rr(4) * 80)
            r.at("GetEnemyAI__10CBotObjectUi", lambda: [TARGET, SELF, TARGET + 0x1000, 0, 0, 0, 0, 0][r.rr(4)])
            r.at("GetAIStatusVar__C9CAIObject12aistatus_var", lambda: int(r.rr(3) != TARGET))
            r.slot(VT, 96, lambda: 1)
            r.slot(VT, 104, lambda: 0)
            r.slot(VT, 136, lambda: NODE)
            r.slot(VT + 0x100, 480, lambda: 0)
            r.at("IsObjectInBotFieldOfView__10CBotObjectRC8CVector3ffbT4", lambda: visible)
            r.at("Distance__C8CVector3RC8CVector3", lambda: r.fw(1, 5))
            r.fw(1, 60)
            r.call("UpdateEnemyInfo__10CBotObjectf", BOT)
            self.assertEqual(r.rd(BOT + 0x1A14), earlier)
            self.assertEqual(r.rd(BOT + 0x1A10), info if selected else earlier)
            self.assertEqual(r.rd(info + 56), TARGET if selected else 0)
            self.assertEqual(r.rf(info + 64, 1), ((5 if visible else 9) - 20 - 5 * previous,))
            self.assertEqual(r.rf(info + 48, 1), (42 if visible else last_seen,))
            self.assertEqual(r.rf(info + 80 + 72, 1), (4,))
            self.assertEqual(r.rf(info + 160 + 72, 1), (0,))

        self.check("ai_BotEnemyInfo", [(1, 0, -1, 1), (0, 0, -1, 0), (0, 1, 2, 1)], run)

    def test_stick_clamps(self):
        def run(r, name, limit):
            r.u.mem_write(BOT, struct.pack(">Hbbbb", 0, -128, 27, 77, -12))
            r.fw(1, limit)
            r.call(name + "__FP11GCPADStatusRfT1f", BOT, SELF, SELF + 4)
            self.assertEqual(r.rf(SELF, 2), (-limit, 27) if name == "ClampStickSquare" else (limit, -12))

        self.check("device_clamp", [("ClampStickSquare", 44), ("ClampSubstickSquare", 34)], run)

    def test_device_reset(self):
        def run(r):
            def clear():
                r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5))

            r.at("memset", clear)
            expected = bytearray(b"\xa5" * (0x8EC + 4))
            r.u.mem_write(BOT, bytes(expected))
            expected[2:30] = bytes(28)
            expected[96:0x8DC] = r.u.mem_read(address("masterEventTable"), 2172)
            expected[0x8DC:0x8EC] = bytes(16)
            self.assertEqual(r.call("Reset__9CGcDevice", BOT), 1)
            self.assertEqual(r.u.mem_read(BOT, len(expected)), expected)

        self.check("device_reset", [()], run)

    def test_actuator(self):
        def run(r, effect, channel, expected):
            r.fw(1, 0.5)
            r.fw(2, 2)
            self.assertEqual(r.call("SetActuatorFX__9CGcDeviceUcUcff", BOT, effect, channel), 0)
            data = bytes(64) if expected is None else struct.pack(">I5fII", expected[0], 2, expected[1], 2, 0, 0, 1, 0) + bytes(32)
            self.assertEqual(r.u.mem_read(BOT + 32, 64), data)

        self.check("device_set_actuator", [(3, 1, (10, 177)), (13, 0, (13, 127)), (13, 1, None), (99, 0, None)], run)
