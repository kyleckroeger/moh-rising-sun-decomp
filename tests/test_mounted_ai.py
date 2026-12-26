"""Isolated GR8E69 mounted machine gun checks. Calls to other units are stubbed."""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
AI, NODE, TRIGGER, VT, GUN, SCRIPT, ACTOR, BEHAVIOR = (0x10100000 + i * 0x10000 for i in range(8))


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class MountedAI(unittest.TestCase):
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

    def test_distance_and_network(self):
        def run(r, distance, present, contained, score):
            r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.tracecall("position", r.rr(3)))
            r.at("Distance__C8CVector3RC8CVector3", lambda: r.fw(1, distance))

            def nearest():
                self.assertEqual(r.rr(4), 0xFFFFFFFF)
                r.tracecall("node")
                return NODE if present else 0

            def inside():
                r.tracecall("contains", r.rr(3))
                return contained

            r.at("GetClosestPathNode__13AIPathFindingRC8CVector3i", nearest)
            r.at("ContainsPoint__C13CAreaPathNodeRC8CVector3", inside)
            r.call("CalculateHeuristicForMMG__FP13TriggerObjectP9CAIObject", TRIGGER, AI)
            expected = [("position", TRIGGER)]
            if 4 < distance <= 25:
                expected += [("position", TRIGGER), ("node",)]
                if present:
                    expected.append(("contains", NODE))
            self.assertEqual(r.trace, expected)
            self.assertAlmostEqual(r.fr(1), score, places=4)

        self.check("ai_MountedMachineGunBehavior", [
            (4, False, 0, 75), (5, False, 0, 0), (5, True, 0, 0),
            (5, True, 1, 66.2), (25, True, 1, 31), (26, True, 1, 0),
        ], run)

    def test_score_and_bid(self):
        def run(r, forced, retry, old, score):
            r.wr(BEHAVIOR, AI)
            r.wr(BEHAVIOR + 0x24, GUN)
            r.wf(BEHAVIOR + 0x14, old)
            r.wr(BEHAVIOR + 0x30, forced, 1)
            r.wf(BEHAVIOR + 0x38, 10)
            r.wf(ppc.symbols["g_aigAIFilterGlobalObject"]["address"] + 4, retry)
            r.at("ChooseMMGPoint__26CMountedMachineGunBehavior", lambda: TRIGGER)
            r.at("DoIOwnMMG__26CMountedMachineGunBehaviorP13TriggerObject", lambda: 0)
            r.at("IsMGUsed__FP13TriggerObject", lambda: 0)
            r.at("CalculateHeuristicForMMG__FP13TriggerObjectP9CAIObject", lambda: r.fw(1, 62))
            r.at("FindBestBehavior__9CAIObject", lambda: BEHAVIOR)
            r.at("BidOnMMG__FP13TriggerObjectP9CAIObjectf", lambda: r.tracecall(r.rr(3), r.rr(4), r.fr(1)))
            changed = r.call("UpdateHeuristicScore__26CMountedMachineGunBehavior", BEHAVIOR)
            self.assertEqual(changed, (old == 0) != (score == 0))
            self.assertEqual(r.rf(BEHAVIOR + 0x14, 1)[0], score)
            self.assertEqual(r.rd(BEHAVIOR + 0x24), TRIGGER if score else GUN)
            self.assertEqual(r.trace, [(GUN, AI, 0), (TRIGGER, AI, score)] if score else [])

        self.check("ai_MountedMachineGunBehavior", [(1, 10, 10, 0), (1, 11, 0, 100), (0, 11, 18, 62)], run)

    def test_claim_and_events(self):
        def run(r, used, claimable, degrees):
            r.wr(BEHAVIOR, AI)
            r.wr(BEHAVIOR + 0x30, 1)
            r.wr(BEHAVIOR + 0x40, 1, 1)
            r.wr(AI + 0x10, 4)
            r.wr(TRIGGER + 4, SCRIPT)
            r.wr(SCRIPT + 8, TRIGGER)
            r.wr(GUN, VT)
            r.slot(VT, 248, lambda: SCRIPT)
            r.at("GetScriptObject__C15CAIFilterObject", lambda: ACTOR)
            r.at("SetBehaviorStyle__26CMountedMachineGunBehavior17EAIHighLevelState",
                 lambda: r.wr(r.rr(3) + 0x10, r.rr(4)))
            r.at("ChooseMMGPoint__26CMountedMachineGunBehavior", lambda: TRIGGER)
            r.at("IsMGUsed__FP13TriggerObject", lambda: used)
            r.at("CanClaimMMG__FP13TriggerObjectP9CAIObject", lambda: claimable)
            r.at("GetInt__C13TriggerObjectPCc", lambda: 17)
            r.at("GetGunByLinkCode__26CMountedMachineGunBehaviori", lambda: GUN)
            r.at("GetFloat__C13TriggerObjectPCc", lambda: r.fw(1, degrees))
            r.at("MarkMGAsUsed__FP13TriggerObjectb", lambda: r.tracecall("claim", r.rr(3), r.rr(4)))
            r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b",
                 lambda: r.tracecall("event", r.rr(3), r.rr(4), r.rr(5), r.rr(6), r.rr(7)))
            result = r.call("StartBehavior__26CMountedMachineGunBehavior", BEHAVIOR)
            if used or not claimable:
                self.assertEqual((result, r.trace), (0, []))
                return
            self.assertEqual(result, 1)
            self.assertEqual(r.trace, [
                ("claim", TRIGGER, 1), ("event", SCRIPT, 269, 4, ACTOR, 1), ("event", ACTOR, 336, 0, SCRIPT, 1)
            ])
            self.assertEqual(r.rd(BEHAVIOR + 0x1C), 17)
            self.assertAlmostEqual(r.rf(BEHAVIOR + 0x20, 1)[0], min(degrees, 45) * 0.01745329425)
            for offset in (0x30, 0x40, 0x44):
                self.assertEqual(r.rd(BEHAVIOR + offset), 0)

        self.check("ai_MountedMachineGunBehavior", [(1, 1, 30), (0, 0, 20), (0, 1, 30), (0, 1, 90)], run)

    def test_forced_path_gate(self):
        def run(r, distance, on_network, expected):
            r.wr(BEHAVIOR, AI)
            r.wr(BEHAVIOR + 0x30, 1)
            table = ppc.symbols["g_MMGBidInfoMap"]["address"]
            r.wr(table + 4, VT)
            r.wr(VT + 8, NODE)
            r.wr(NODE + 16, TRIGGER)
            r.at("_M_increment__Q24_STLt10_Rb_global1ZbPQ24_STL18_Rb_tree_node_base", lambda: VT)
            r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), distance, 0, 0))
            r.at("Distance__C8CVector3RC8CVector3", lambda: r.fw(1, distance))
            r.at("IsPointOnNetwork__13AIPathFindingRC8CVector3", lambda: on_network)
            result = r.call("ChooseMMGPoint__26CMountedMachineGunBehavior", BEHAVIOR)
            self.assertEqual(result, expected)

        self.check("ai_MountedMachineGunBehavior", [(2, 0, TRIGGER), (3, 0, 0), (3, 1, TRIGGER), (25, 1, 0)], run)

    def test_leave_nearby_player(self):
        def run(r, player_y, expected):
            r.wr(BEHAVIOR, AI)
            r.wr(BEHAVIOR + 0x18, SCRIPT)
            r.wr(SCRIPT + 8, TRIGGER)
            r.wr(ACTOR, VT)
            r.wr(ppc.symbols["g_NumPlayers"]["address"], 1)
            r.wr(ppc.symbols["_7CMatrix.s_ClassInit"]["address"], 1)
            r.at("CanClaimMMG__FP13TriggerObjectP9CAIObject", lambda: 1)
            r.at("GetMatrix__C13TriggerObjectR7CMatrix", lambda: r.wf(r.rr(4) + 16, 0, 1, 0, 1))
            r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), 0, 8, 0))
            r.at("IsValidTargetTeam__9CAIObjectUc", lambda: 1)
            r.at("GetPlayer__C6CScenei", lambda: ACTOR)
            r.at("sqrtf", r.sqrt)
            r.at("cosf", lambda: r.fw(1, 1))
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, player_y, 0))
            result = r.call("ShouldILeaveMMG__26CMountedMachineGunBehaviorP9CAIObject", BEHAVIOR, AI)
            self.assertEqual(result, expected)

        self.check("ai_MountedMachineGunBehavior", [(2, 1), (5, 0), (7, 0)], run)

    def test_threat_score(self):
        def run(r, directed, distance_squared, expected):
            r.wr(BEHAVIOR + 8, NODE)
            r.wr(BEHAVIOR + 0x38, directed)
            r.at("GetScoreStartByType__FQ29CAIThreat10ThreatType", lambda: r.fw(1, 5))
            r.at("DistanceSquared__C8CVector3RC8CVector3", lambda: r.fw(1, distance_squared))
            r.call("ScoreInitialThreat__19CAIThreatEvaluationi", BEHAVIOR, 0)
            self.assertAlmostEqual(r.rf(BEHAVIOR + 0x4C, 1)[0], expected)

        self.check("ai_AIThreats", [(0, 5000, 2.5), (1, 5000, 5.5), (1, 15000, 6)], run)

    def test_hearing_and_reuse(self):
        def run(r, distance, team):
            r.wr(BEHAVIOR + 4, AI, NODE, SCRIPT)
            r.wf(TRIGGER, distance, 0, 0, 1)
            r.wr(ACTOR + 12, GUN)
            r.at("GetHearingDistance__9CAIObject", lambda: r.fw(1, 5))
            r.at("IsValidTargetTeam__9CAIObjectUc", lambda: team)
            r.at("__9CAIThreat", lambda: r.tracecall("init", r.rr(3)))

            def make():
                r.tracecall("new", r.rr(4), r.rr(6))
                r.wr(r.rr(3) + 16, r.rr(4), r.rr(6), r.rr(7))

            r.at("__9CAIThreatQ29CAIThreat10ThreatTypeRC8CVector3P8BSObjectb", make)
            r.at("NoiseTypeToEvent__Fi", lambda: 49)
            r.at("BSRegisterTimerEvent__FiUsP8BSObjectPv19ETimerReplaceMethod",
                 lambda: r.tracecall("timer", r.rr(3), r.rr(4), r.rr(5), r.rr(6), r.rr(7)))
            r.at("AddThreat__19CAIThreatEvaluationRC9CAIThreat", lambda: r.tracecall("add", r.rr(3), r.rr(4)))
            for _ in range(2):
                r.fw(1, 2)
                r.call("PropagateSoundToMe__19CAIThreatEvaluationifRC8CVector3P9CAIObjectb",
                       BEHAVIOR, 1, TRIGGER, ACTOR, 1)
            threat = 0x8031D040
            expected = [("init", threat)] + [
                ("new", 6 if team else 5, GUN), ("timer", 5, 49, SCRIPT, threat, 1), ("add", AI + 0x7B0, threat)
            ] * 2
            self.assertEqual(r.trace, expected if distance < 10 else [])

        self.check("ai_AIThreats", [(10, 0), (9, 0), (9, 1)], run)

    def test_tactical_search(self):
        def run(r, best, expected):
            r.wr(BEHAVIOR + 4, NODE)
            r.wf(NODE + 16, 10, 20, 30)
            r.wf(GUN, 11, 12, 13)
            values = iter([1, 0, 0, best, 1, 1, 0, 0, 0])

            def score():
                r.tracecall(*r.rf(r.rr(4)))
                r.fw(1, next(values))

            r.at("GetTacticalPositionScore__10CAITacticsRC8CVector3f", score)
            r.fw(1, 5)
            result = r.call("FindTacticalPoint__10CAITacticsP8CVector3f", BEHAVIOR, GUN)
            self.assertEqual(result, expected)
            self.assertEqual(len(r.trace), 9)
            self.assertEqual(r.trace[0], (10, 20, 30))
            self.assertEqual(r.rf(GUN), r.trace[3] if expected else (11, 12, 13))
            self.assertEqual(r.trace[3][:2], (10, 25))
            self.assertAlmostEqual(r.trace[3][2], 30.8, places=5)

        self.check("ai_AITactics", [(1, 0), (4, 1)], run)
