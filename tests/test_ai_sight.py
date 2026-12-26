"""Isolated GR8E69 AI visibility and aim checks. Calls to other units are stubbed."""

import math
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
AI, NODE, POINT, VT, TARGET, PHYSICS, PARAMS, STATE = (0x10100000 + i * 0x10000 for i in range(8))


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class AISight(unittest.TestCase):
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

    def test_soldier_override(self):
        def run(r, enabled, visible):
            r.wr(AI + 0xDB8, enabled)

            def override():
                r.tracecall("override", r.rr(4), r.rr(5), r.rr(6), r.fr(1))
                return visible

            def direct():
                r.tracecall("direct", r.rr(4), r.rr(5), r.rr(6), r.fr(1))
                return 0

            r.at("IsObjectInLineOfSight__C9CAIObjectRC8CVector3T1fb", override)
            r.at("IsObjectInLineOfSight__9CAIObjectRC8CVector3fbPC9CAITarget", direct)
            r.fw(1, 37.5)
            result = r.call("IsObjectInLineOfSight__16CAISoldierObjectRC8CVector3fbPC9CAITarget", AI, POINT, 1, TARGET)
            expected = [("override", AI + 0xDC0, POINT, 1, 37.5)] if enabled else []
            if not enabled or not visible:
                expected.append(("direct", POINT, 1, TARGET, 37.5))
            self.assertEqual(r.trace, expected)
            self.assertEqual(result, enabled and visible)

        self.check("ai_AISoldierObject", [(0, 1), (1, 0), (1, 1)], run)

    def test_tank_status(self):
        def run(r, health, expected):
            r.wf(AI + 0x730, health, 100)
            r.u.mem_write(AI + 0x598, bytes([3, 7]))
            r.at("SetAIStatusVar__9CAIObject12aistatus_vari", lambda: r.tracecall(r.rr(4), r.rr(5)))
            r.call("SetInitialStatus__13CAITankObject", AI)
            self.assertEqual(r.trace, [(0, expected), (1, 7), (2, 4), (3, 1), (4, 3), (6, 0)])
            r.trace.clear()
            r.call("UpdateStatus__13CAITankObject", AI)
            self.assertEqual(r.trace, [(0, expected), (2, 4), (3, 1)])

        self.check("ai_AITankObject", [(0, 0), (50, 8), (100, 15)], run)

    def test_aim_modes(self):
        def run(r, mode, crouched, offset):
            r.wf(POINT, 1, 2, 3, 17)
            r.wr(TARGET + 0x14, AI if crouched is not None else 0)
            r.wr(AI + 0x72C, VT)
            r.slot(VT, 96, lambda: crouched)
            r.call("AdjustFor" + kind + "AimMode__12CAITargetingP8CVector324AIFILTER_WEAPON_AIM_MODE",
                   TARGET, POINT, mode)
            x, y, z, w = r.rf(POINT, 4)
            self.assertEqual((x, y, w), (2.25, 3.25, 17) if kind == "Bazooka" and mode == 8 else (1, 2, 17))
            self.assertAlmostEqual(z, 3 + offset, places=5)

        for kind, cases in [
            ("Sniper", [(1, None, 1.2), (1, 1, 0.4), (2, 0, 1), (2, 1, 0.2)]),
            ("Bazooka", [(6, 0, 0.5), (6, 1, -0.3), (7, 1, -0.5), (8, 1, 0.5)]),
        ]:
            self.check("ai_AITargeting" + kind, cases, run)

    def test_grenade_segments(self):
        def run(r, distance, elevation, blocked, segments):
            r.wr(TARGET + 4, PHYSICS, PARAMS, NODE)
            r.wf(PHYSICS + 16, 0, 0, 0, 1)
            r.wf(PARAMS + 12, 3)
            r.wf(TARGET + 0x70, 0, distance, elevation, 1)
            r.at("DistanceXY__C8CVector3RC8CVector3", lambda: r.fw(1, distance))
            r.at("sqrtf", r.sqrt)
            r.at("RotateAboutZ__8CVector3f", lambda: self.assertEqual(r.fr(1), 0))

            def line():
                self.assertEqual((r.rr(5), r.rr(6)), (NODE, 0))
                r.tracecall(r.rf(r.rr(3)), r.rf(r.rr(4)))
                return int(len(r.trace) == blocked)

            def random():
                self.assertEqual(r.fr(1), 0)
                speed = math.sqrt(distance * 0.95 / 0.5773671865 * 0.001363837742)
                self.assertAlmostEqual(r.fr(2), speed * 0.5773671865 * 0.2, places=5)
                r.fw(1, 0)

            r.at("CheckCollisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3", line)
            r.at("MathFunRandomRealSigned__Fff", random)
            r.call("TestGrenadeShot__12CAITargetingf", TARGET)
            self.assertEqual(len(r.trace), segments)
            if segments:
                self.assertEqual(r.trace[0][0], (0, 0, 0.5))
                self.assertAlmostEqual(r.trace[0][1][1], distance * 0.475)
            if segments == 2:
                self.assertEqual(r.trace[1], (r.trace[0][1], (0, distance, elevation)))
            if blocked or segments < 2:
                self.assertEqual(r.fr(1), -1)
            else:
                speed = math.sqrt(distance * 0.95 / 0.5773671865 * 0.001363837742)
                self.assertAlmostEqual(r.fr(1), speed * 0.5773671865 * 1200, places=4)

        self.check("ai_AITargetingGrenade", [
            (9, 0.5, 0, 0), (10, 20, 0, 0), (20, 0.5, 1, 1), (20, 0.5, 2, 2), (20, 0.5, 0, 2),
        ], run)

    def test_lua_aim(self):
        def run(r, weapon):
            r.at("lua_gettop", lambda: 0)
            r.at("LUAGetCurrentObject__Fv", lambda: NODE)
            r.wr(NODE, VT)
            r.wr(AI + 0x5E8, 0x80)
            r.slot(VT, 512, lambda: AI)
            r.slot(VT, 904, lambda: r.tracecall("aim", r.rr(4)))
            r.at("GetCurrentWeaponType__C14CSoldierObject", lambda: weapon)
            r.at("EnablePropAimModifier__14CSoldierObjectb", lambda: r.tracecall("prop", r.rr(4)))
            self.assertEqual(r.call("LUAAIBeginAim__FP9lua_State", STATE), 0)
            self.assertEqual(r.rd(AI + 0x5E8), 0x82)
            r.wr(AI + 0x5E8, 0x80)
            self.assertEqual(r.call("LUAAIActivateAim__FP9lua_State", STATE), 0)
            self.assertEqual(r.call("LUAAIStopAim__FP9lua_State", STATE), 0)
            self.assertEqual(r.rd(AI + 0x5E8), 0x82)
            self.assertEqual(r.trace, [("prop" if weapon == 1 else "aim", 1), ("prop", 0), ("aim", 0)])

        self.check("ai_AILuaInterface", [(1,), (5,)], run)
