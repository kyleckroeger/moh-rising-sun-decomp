"""AI-assisted GR8E69 behavior checks for future Mac port comparisons.

See docs/research/mac-port-ai.md for fixture limits and proposed changes.
Keep the observed outcomes here even if a port adds alternatives.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from test_sound_controls import addr, native

AI, BODY, MOVE, SCRIPT, VT, PLAYER, TRIGGER, OBJ, NODE, AREA, GOAL = (
    0x10100000 + n * 0x10000 for n in range(11)
)
# Run.call initializes SP to 0x10ff0000. MakeNoise reads this slot in its frame.
IGNORED_LISTENER = 0x10ff0000 - 104 + 12


def record_events(r):
    r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b",
         lambda: r.tracecall("event", r.rr(3), r.rr(4)))


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class TestOriginalAI(unittest.TestCase):
    overlay = False

    @classmethod
    def setUpClass(cls):
        try:
            _, original = ppc.load_target()
        except FileNotFoundError:
            raise unittest.SkipTest("Requires the imported GR8E69 executable")
        cls.addClassCleanup(setattr, ppc, "original", ppc.original)
        cls.addClassCleanup(setattr, ppc, "symbols", ppc.symbols)
        ppc.original = original
        ppc.symbols = {s["name"]: s for s in original.symbols() if s["section"]}

    def fixture(self, unit):
        if not self.overlay:
            return Run()
        directory = native(unit)
        if not (directory / "compiled.elf").is_file():
            self.skipTest("Requires rebuilt " + unit)
        return Run(directory)

    def test_gunner(self):
        """Gun faces +Y, player one unit behind, no target and no hit flag."""
        r = self.fixture("ai_MMGLeave")
        r.wr(OBJ, AI)
        r.wr(OBJ + 0x18, SCRIPT)
        r.wf(OBJ + 0x20, math.pi / 4)
        r.wr(SCRIPT + 8, TRIGGER)
        r.wr(PLAYER, VT)
        r.wr(addr("g_NumPlayers"), 1)
        r.at("CanClaimMMG__FP13TriggerObjectP9CAIObject", lambda: 1)
        r.at("GetMatrix__C13TriggerObjectR7CMatrix", lambda: r.wf(r.rr(4) + 16, 0, 1, 0, 1))
        r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), 0, y + 1, 0))
        r.at("IsValidTargetTeam__9CAIObjectUc", lambda: 1)
        r.at("GetPlayer__C6CScenei", lambda: PLAYER)
        r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, y, 0))
        r.at("sqrtf", r.sqrt)
        r.at("cosf", lambda: r.fw(1, math.cos(r.fr(1))))
        results = []
        for y in (2, 4.99, 5, 102):
            leave = r.call("ShouldILeaveMMG__26CMountedMachineGunBehaviorP9CAIObject", OBJ, AI)
            results.append((y, leave))
        self.assertEqual([v for _, v in results], [1, 1, 0, 0])

    def test_network(self):
        """Two exits with synthetic trigger positions. Real lookup, recursion and XY costs."""
        r = self.fixture("ai_PathNetwork")
        header = AREA
        r.wr(addr("g_networks") + 4, header)
        r.wr(header + 4, AREA + 0x100)
        # Sorted tree with three keys. Each map value holds a circular list.
        for i in (1, 2, 3):
            node = AREA + i * 0x100
            r.wr(node + 4, node - 0x100, 0, node + 0x100 if i < 3 else 0)
            r.u.mem_write(node + 16, bytes([i]))
            r.u.mem_write(node + 20, bytes([i]))
            r.wr(node + 28, node + 48)

        def links(i, entries):
            head = AREA + i * 0x100 + 48
            edges = [head + 32 * (k + 1) for k in range(len(entries))]
            r.wr(head, edges[0], edges[-1])
            for k, (dest, distance) in enumerate(entries):
                edge = edges[k]
                r.wr(edge, (edges + [head])[k + 1], ([head] + edges)[k],
                     dest << 24, TRIGGER + distance + 0x100, 0, TRIGGER + distance)

        links(2, [(4, 1)])
        links(3, [(4, 1)])
        r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), r.rr(3) - TRIGGER, 0, 0))
        r.wf(BODY, 0, 0, 0)
        results = []
        for mode in ("direct", "indirect"):
            pairs = [(4, 2), (4, 20)] if mode == "direct" else [(2, 2), (3, 20)]
            for entries in (pairs, pairs[::-1]):
                links(1, entries)
                r.wr(OBJ, 0, 0)
                ok = r.call("GetNextNetworkLink__FRC8CVector3UcUcPP13TriggerObjectT3",
                            BODY, 1, 4, OBJ, OBJ + 4)
                self.assertEqual(ok, 1)
                results.append((mode, r.rd(OBJ) - TRIGGER))
        self.assertEqual([distance for _, distance in results], [2, 2, 20, 20])

    def test_stall(self):
        """Hold the waypoint fixed. Vary the walk branch and multiplayer flag."""
        for start, multiplayer, counts, pending in (
            (AREA, 0, [1, 1, 2, 2, 3, 3, 0], 1),
            (AREA, 1, [1, 1, 2, 2, 3, 3, 4], 0),
            (GOAL, 0, [0] * 7, 0),
        ):
            with self.subTest(same_node=start == GOAL, multiplayer=multiplayer):
                self.check_progress(start, multiplayer, counts, pending)

    def check_progress(self, start, multiplayer, counts, pending):
        r = self.fixture("ai_AreaPathUpdate")
        path = OBJ
        r.wr(path + 8, start)
        r.wr(path + 24, 0, BODY, MOVE)
        r.wr(path + 40, 1)
        r.wr(path + 128, GOAL, NODE)
        r.wr(path + 180, 1)
        r.wr(NODE + 8, GOAL)
        r.u.mem_write(GOAL + 6, bytes([1]))
        r.wf(NODE + 16, 20, 0, 0)
        r.wf(MOVE + 64, 0.3)
        r.wf(path + 112, 20, 0, 0)
        r.wr(MOVE + 48, 3)
        r.at("GetClosestPathNode__13AIPathFindingRC8CVector3i", lambda: GOAL)
        r.wf(path + 148, 1)
        r.wf(path + 156, 100)
        r.wr(addr("g_bInMultiplayerMode"), multiplayer)
        r.at("GetClosestPosition__C13CAreaPathNodeRC8CVector3R8CVector3",
             lambda: r.wf(r.rr(5), 0, 0, 0))
        r.at("sqrtf", r.sqrt)
        history = []
        for t, remaining in enumerate([10, 9, 9, 8, 8, 7, 7], start=1):
            r.wf(BODY + 16, 20 - remaining, 0, 0)
            r.wf(addr("g_aigAIFilterGlobalObject") + 4, t)
            r.call("UpdateAStarPathWalk__18CAIAreaPathFinding", path)
            history.append((r.rd(path + 160), r.rd(MOVE + 112)))
        self.assertEqual(history, list(zip(counts, [0] * 6 + [pending])))
        if pending:
            self.assertEqual(r.rf(MOVE + 96), (20, 0, 0))

    def test_buddy(self):
        """Nested areas. No scene or script hooks required."""
        r = self.fixture("ai_BuddyFollowBehavior")
        r.call("__20CBuddyFollowBehaviorP15CAIActivityZone", OBJ, AREA)
        states = []
        for action, area in (("Enter", 1), ("Enter", 2), ("Exit", 2), ("Exit", 1)):
            r.call(action + "BuddyTeleportArea__20CBuddyFollowBehaviori", OBJ, area)
            states.append(tuple(r.call("IsBuddyInArea__20CBuddyFollowBehaviori", OBJ, i)
                                for i in (1, 2)))
        self.assertEqual(states, [(1, 0), (0, 1), (0, 1), (0, 0)])

    def test_noise(self):
        """Only the prior contents of the stack word read by MakeNoise vary."""
        r = self.fixture("ai_AIThreatsMakeNoise")
        r.wr(AI, PLAYER)
        r.wr(PLAYER, 0)
        for listener in (AI, PLAYER):
            r.wr(listener + 0x72c, VT)
        r.slot(VT, 16, lambda: r.rr(3))
        r.at("IsPointOnNetwork__13AIPathFindingRC8CVector3", lambda: 1)
        r.at("GetGlobalListStart__9CAIObject", lambda: AI)
        labels = {AI: "A", PLAYER: "B"}
        r.at("PropagateSoundToMe__19CAIThreatEvaluationifRC8CVector3P9CAIObjectb",
             lambda: r.trace.append(labels[r.rr(3) - 0x7b0]))
        results = []
        for seed in (0, AI, PLAYER, 1234):
            r.trace.clear()
            r.wr(IGNORED_LISTENER, seed)
            r.fw(1, 1)
            r.call("MakeNoise__FPvP9CAIObjectRC8CVector3ifbi", SCRIPT, OBJ, BODY, 2, 1, 0)
            results.append("".join(r.trace))
        self.assertEqual(results, ["AB", "B", "A", "AB"])

    def test_hearing_context(self):
        """Two listeners, 30 units apart, each within six units of one noise only.

        Use MakeNoise, propagation, threat storage, ranking, event mapping, timer
        registration, dispatch and removal. Stub the scene list,
        navmesh membership, soldier casts, allocator check and script event sink.
        Observe the stored AI position and the delayed script argument separately.
        """
        for order in ((2, 32), (32, 2)):
            with self.subTest(order=order):
                self.check_hearing(order)

    def check_hearing(self, order):
        r = self.fixture("ai_AIThreatsSound")
        r.wr(addr("g_pTimerHashTable"), AREA)
        r.wr(addr("g_pFreeTimerEventHead"), NODE)
        r.wr(NODE + 20, NODE + 24)
        r.wf(addr("g_CurrentTime"), 0)
        r.wr(addr("g_LastHashIndex"), 0)
        r.at("DoWeOwnThisMemory__35BSUtilObjectInstanceMemoryAllocatorPv", lambda: 0)
        listeners = {AI: "A", PLAYER: "B"}
        r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b",
             lambda: r.tracecall("delayed", listeners[r.rr(3) - 0x4000], r.rr(4), r.rf(r.rr(5))[0]))
        r.at("IsPointOnNetwork__13AIPathFindingRC8CVector3", lambda: 1)
        r.at("GetGlobalListStart__9CAIObject", lambda: AI)
        r.slot(VT, 16, lambda: r.rr(3))
        r.wr(AI, PLAYER)
        for listener, x in ((AI, 0), (PLAYER, 30)):
            body, script = listener + 0x3000, listener + 0x4000
            r.wr(listener + 0x72c, VT)
            r.wr(listener + 0x7b0 + 4, listener, body, script)
            r.wr(script + 0x24, 1)
            r.wf(listener + 0x638, 6)
            r.wf(body + 16, x, 0, 0)
        for x in order:
            r.wf(TRIGGER, x, 0, 0, 1)
            r.wr(IGNORED_LISTENER, 0)
            r.fw(1, 1)
            r.call("MakeNoise__FPvP9CAIObjectRC8CVector3ifbi", 0, 0, TRIGGER, 49, 1, 3)
        for listener in listeners:
            evaluation = listener + 0x7b0
            self.assertEqual(r.rd(evaluation + 0x3d0), 1)
            chosen = r.call("GetPositionOfMostImportantThreat__19CAIThreatEvaluation", evaluation)
            r.tracecall("stored", listeners[listener], r.rf(chosen)[0])
        r.fw(1, 5)
        r.call("BSUpdateTimer__Ff")
        self.assertEqual(r.trace[:2], [("stored", "A", 2), ("stored", "B", 32)])
        self.assertEqual(sorted(r.trace[2:]), [
            ("delayed", "A", 49, order[-1]), ("delayed", "B", 49, order[-1])
        ])

    def test_threat_rank(self):
        """Vary only the distance of two simultaneous, same-kind threats."""
        r = self.fixture("ai_AIThreatsScore")
        r.wr(OBJ + 4, AI, BODY, SCRIPT)
        r.wf(BODY + 16, 0, 0, 0)
        results = []
        for i, x in enumerate((2, 80)):
            slot = OBJ + 16 + i * 64
            r.wr(slot, 1)
            r.wf(slot + 16, x, 0, 0)
            r.wr(slot + 32, 3, 0, 1)
            r.call("ScoreInitialThreat__19CAIThreatEvaluationi", OBJ, i)
            results.append((x, round(r.rf(slot + 60, 1)[0], 5)))
        r.wr(OBJ + 0x3d0, 2)
        r.call("RankThreats__19CAIThreatEvaluation", OBJ)
        chosen = r.call("GetPositionOfMostImportantThreat__19CAIThreatEvaluation", OBJ)
        self.assertEqual(results, [(2, 5.0004), (80, 5.64)])
        self.assertEqual(r.rf(chosen)[0], 80)

    def test_threat_decay(self):
        """One simulated second of threat updates at three different tick rates."""
        r = self.fixture("ai_AIThreatsList")
        results = []
        for hz in (30, 60, 120):
            r.wr(OBJ + 16, 1)
            r.wf(OBJ + 76, 1)
            r.wr(OBJ + 0x3d0, 1, OBJ + 16)
            for tick in range(hz):
                r.fw(1, 1 / hz)
                r.call("Update__19CAIThreatEvaluationf", OBJ)
            results.append((hz, round(r.rf(OBJ + 76, 1)[0], 4), r.rd(OBJ + 16)))
        self.assertEqual(results, [(30, .7, 1), (60, .4, 1), (120, 0, 0)])

    def test_scripted_sight(self):
        """Only the scripted target at x=2 is visible. Check the one at x=32."""
        r = self.fixture("ai_target_identity")
        current, candidate = AI + 0xb0, AI + 0x64c
        r.wr(AI + 0x72c, VT)
        r.wf(AI + 0x69c, 50)
        for target, script, trigger in [(current, SCRIPT, NODE), (candidate, OBJ, GOAL)]:
            r.wr(script + 8, trigger)
            r.call("SetAsNonAITarget__9CAITargetP8BSObject", target, script)
        positions = {NODE: 2, GOAL: 32}
        r.at("GetPosition__C13TriggerObjectR8CVector3",
             lambda: r.wf(r.rr(4), positions[r.rr(3)], 0, 0))

        def visible():
            x = r.rf(r.rr(4))[0]
            r.trace.append(x)
            return int(x == 2)

        r.slot(VT, 128, visible)
        self.assertEqual(r.call("Matches__9CAITargetRC9CAITarget", current, candidate), 1)
        result = r.call("CheckLineOfSightModeObject__9CAIObject", AI)
        remembered = r.rf(AI + 0xc0)[0]
        self.assertEqual((result, r.trace, remembered), (candidate, [2], 32))

    def test_memory_without_target(self):
        """Independent trials, each starting with last-seen set but no target.

        This is a conditional state. SetTarget(0) can clear the flag on its own.
        A later check cannot revive an already cleared flag.
        """
        r = self.fixture("ai_targeting_reaction")
        r.wf(NODE, 7, 8, 9)
        results = []
        for age in (0.1, 2.99, 3, 10):
            r.call("SetLastSeenTargetPosition__12CAITargetingRC8CVector3", OBJ, NODE)
            r.wf(OBJ + 0x30, 10)
            r.wf(addr("g_aigAIFilterGlobalObject") + 4, 10 + age)
            r.call("UpdateReactionTime__12CAITargeting", OBJ)
            available = r.call("GetTargetGuessPosition__12CAITargetingR8CVector3", OBJ, BODY)
            results.append((age, available))
        self.assertEqual([value for _, value in results], [0, 0, 1, 1])

    def test_rear_hit(self):
        """Force the hit notification independently of player proximity."""
        r = self.fixture("ai_MMGBehaviorFlags")
        r.wr(OBJ, AI)
        r.wr(AI + 12, SCRIPT)
        r.wr(OBJ + 0x18, NODE)
        r.wr(NODE + 8, TRIGGER)
        r.wf(addr("g_aigAIFilterGlobalObject") + 4, 10)
        r.at("CanClaimMMG__FP13TriggerObjectP9CAIObject", lambda: 1)
        record_events(r)
        r.call("HitFromBehind__26CMountedMachineGunBehavior", OBJ)
        self.assertEqual(r.rd(OBJ + 0x40), 1)
        self.assertEqual(r.rf(OBJ + 0x38, 1), (15,))
        self.assertEqual(r.trace, [("event", SCRIPT, 268)])
        leave = r.call("ShouldILeaveMMG__26CMountedMachineGunBehaviorP9CAIObject", OBJ, AI)
        self.assertEqual(leave, 1)

    def test_buddy_contact(self):
        """Repeated bumps during a move extend the deadline without a new event."""
        r = self.fixture("ai_BuddyFollowBehavior")
        r.call("__20CBuddyFollowBehaviorP15CAIActivityZone", OBJ, AREA)
        r.wr(OBJ, AI)
        r.wr(OBJ + 8, 1)
        r.wr(AI + 12, SCRIPT)
        record_events(r)
        for time in (10, 11):
            r.wf(addr("g_aigAIFilterGlobalObject") + 4, time)
            r.call("BumpPlayer__20CBuddyFollowBehavior", OBJ)
            self.assertEqual(r.rd(OBJ + 0x40), 1)
            self.assertEqual(r.rf(OBJ + 0x44, 1), (time + 6,))
            self.assertEqual(r.trace, [("event", SCRIPT, 268)])
        r.call("FinishedMovingAway__20CBuddyFollowBehavior", OBJ)
        self.assertEqual(r.rd(OBJ + 0x40), 0)
        self.assertEqual(r.rf(OBJ + 0x44, 1), (0,))
        self.assertEqual(r.trace, [("event", SCRIPT, 268)] * 2)
        r.call("BumpPlayer__20CBuddyFollowBehavior", OBJ)
        self.assertEqual(r.trace, [("event", SCRIPT, 268)] * 3)

    def test_disguise_noise(self):
        """Compare the script query with the type 48 gate using identical flags."""
        r = self.fixture("script_is_player_disguised")
        r.at("GetPlayer__C6CScenei", lambda: PLAYER)
        r.wr(PLAYER, VT)
        r.slot(VT, 248, lambda: SCRIPT)
        r.wr(SCRIPT + 32, OBJ)
        r.wr(OBJ, VT)
        r.slot(VT, 32, lambda: AREA)
        r.at("IsPlayerHoldingWeapon__Fv", lambda: armed)
        r.at("IsPointOnNetwork__13AIPathFindingRC8CVector3", lambda: 1)
        r.at("GetGlobalListStart__9CAIObject", lambda: AI)
        r.wr(AI + 0x72c, VT)
        r.slot(VT, 16, lambda: AI)
        r.at("PropagateSoundToMe__19CAIThreatEvaluationifRC8CVector3P9CAIObjectb",
             lambda: r.trace.append(r.rr(4)))
        for flags in ((0, 0), (0, 1), (1, 0), (1, 1)):
            r.wr(AREA + 16, *flags)
            for armed in (0, 1):
                with self.subTest(flags=flags, armed=armed):
                    stack, slots = r.script([])
                    r.call("BIFunc_IsPlayerDisguised__FPPiPv", stack, 0)
                    self.assertEqual(r.rd(slots), int(all(flags) and not armed))
                    r.trace.clear()
                    for kind in (48, 49):
                        r.wr(IGNORED_LISTENER, 0)
                        r.fw(1, 1)
                        r.call("MakeNoise__FPvP9CAIObjectRC8CVector3ifbi",
                               PLAYER, 0, BODY, kind, 1, 0)
                    self.assertEqual(r.trace, [49] if all(flags) else [48, 49])

    def hit_fixture(self, unit):
        """A projectile with no firer, a synthetic contact and the real type mapper."""
        r = self.fixture(unit)
        bullet, collision, contact = BODY, AREA, NODE
        r.wr(OBJ, VT)
        r.wr(bullet, VT)
        r.wr(collision + 28, contact)
        r.wr(contact + 36, 3)
        r.slot(VT, 768, lambda: bullet)  # AsProjectile
        r.slot(VT, 760, lambda: 0)       # AsThrown
        r.slot(VT, 752, lambda: 0)       # GetFiredBy
        r.wr(VT + 744, 0, addr("GetScriptBulletType__C17CProjectileBullet"))
        r.slot(VT, 736, lambda: r.fw(1, 10))
        r.slot(VT, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
        r.slot(VT, 184, lambda: r.wf(r.rr(4), 1, 0, 0))
        r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
        r.at("BSEventGetEventMemoryBlock__FUi", lambda: GOAL)

        def hit():
            info = r.rr(5)
            r.trace.append((r.rr(3), r.rr(4), r.rd(info + 12), r.rd(info + 16),
                            r.rd(info + 8), r.rf(info + 4, 1)[0]))

        r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b", hit)
        return r

    def test_static_hit_type(self):
        """Scripted static object. Raw projectile IDs differ from event 40 types."""
        r = self.hit_fixture("scene_StaticObjectBullet")
        r.wr(OBJ + 0x140, SCRIPT)
        for raw, kind in ((14, 28), (28, 2)):
            r.trace.clear()
            r.wr(BODY + 0xc4, raw)
            r.call("HandleBulletCollision__13CStaticObjectP7CBulletRC10CCollision",
                   OBJ, BODY, AREA)
            self.assertEqual(r.trace, [(SCRIPT, 40, kind, 3, 1, 10)])

    def soldier_fixture(self):
        r = self.hit_fixture("scene_SoldierBulletHit")
        r.wr(OBJ + 0x120, SCRIPT)
        r.wr(addr("g_bInMultiplayerMode"), 0)
        r.at("PlayImpactSound__FUsUsRC8CVector3b", lambda: 0)
        r.at("GetStringCRC__FPCc", lambda: 0)
        r.at("Create__10CPSManagerUib15eParticleSystem", lambda: 0)
        return r

    def test_soldier_hit_direction(self):
        """One contact, opposite shot directions. Stop at the event sink."""
        r = self.soldier_fixture()
        r.slot(VT, 192, lambda: r.wf(r.rr(4), 0, y if r.rr(3) == BODY else 1, 0))
        for raw, y, expected in (
            (14, 1, []),
            (28, 1, [(SCRIPT, 40, 2, 3, 1, 5)]),
            (28, -1, [(SCRIPT, 40, 2, 3, 0, 5)]),
        ):
            r.trace.clear()
            r.wr(BODY + 0xc4, raw)
            r.call("HandleBulletCollision__14CSoldierObjectP7CBulletRC10CCollision",
                   OBJ, BODY, AREA)
            self.assertEqual(r.trace, expected)

    def test_hit_counter_expiry(self):
        """A type 1 impact starts a timer. Compare ways to advance 20 ticks."""
        for steps, count in (
            ((2, 2, 2, 2, 3, 2, 2, 3, 2), 1),
            ((2, 2, 2, 2, 2, 2, 3, 3, 2), 0),
            ((2,) * 10, 0),
            ((1,) * 20, 0),
        ):
            with self.subTest(steps=steps):
                r = self.soldier_fixture()
                r.wr(BODY + 0xc4, 21)  # Projectile 21 maps to script type 1.
                r.wr(PLAYER, VT)
                r.slot(VT, 752, lambda: PLAYER)
                r.slot(VT, 248, lambda: TRIGGER)
                r.slot(VT, 368, lambda: PLAYER)
                r.slot(VT, 512, lambda: AI)
                r.u.mem_write(AI + 0x598, bytes([2]))
                r.wr(OBJ + 0x15a8, AI)
                r.wr(AI + 0x72c, VT)
                r.slot(VT, 40, lambda: None)
                r.wr(addr("g_bHulkArms"), 0)
                r.at("BeginUpdate__11CAnimObjectf", lambda: None)
                r.at("Update__16CCharacterShadowf", lambda: None)
                r.at("Update__18CObjectFadeManagerf", lambda: None)
                r.at("AreFading__18CObjectFadeManager", lambda: 0)
                r.at("Disable__Q34EALA9Character13ChoreographerPQ44EALA9Character8Skeleton9Partition",
                     lambda: None)
                r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b",
                     lambda: r.tracecall("hit", r.rr(4), r.rd(r.rr(5) + 20)))
                r.at("Set_hits__13CGameSettingsUib", lambda: r.tracecall("credit", r.rr(4)))
                r.at("Set_shotLocation__13CGameSettingsUi14EShotLocationsb", lambda: None)
                collision = "HandleBulletCollision__14CSoldierObjectP7CBulletRC10CCollision"
                r.call(collision, OBJ, BODY, AREA)
                self.assertEqual(r.rf(OBJ + 0x10f8, 1), (0.25,))
                for dt in steps:
                    r.fw(1, dt)
                    r.call("BeginUpdate__14CSoldierObjectf", OBJ)
                self.assertEqual(r.rf(OBJ + 0x10f8, 1), (0,))
                self.assertEqual(r.rd(OBJ + 0x10fc), count)
                r.call(collision, OBJ, BODY, AREA)
                expected = [("hit", 40, 1), ("credit", 1), ("hit", 40, count + 1)]
                if count == 0:
                    expected.append(("credit", 1))
                self.assertEqual(r.trace, expected)

    def test_checkpoint_triggers(self):
        """Save and load notify the same live trigger scripts, skipping a null slot."""
        r = self.fixture("bpd_property_setup")
        base = addr("g_pTriggerObjects")
        r.wr(addr("g_pNumTriggers"), 3)
        for index, script in enumerate((SCRIPT, 0, OBJ)):
            r.wr(base + index * 12 + 4, script)
        r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b",
             lambda: r.trace.append(tuple(r.rr(i) for i in range(3, 8))))
        for action in ("Save", "Load"):
            with self.subTest(action=action):
                r.trace.clear()
                r.call(action + "__13TriggerObject")
                self.assertEqual(r.trace, [(SCRIPT, 422, 0, 0, 1), (OBJ, 422, 0, 0, 1)])

    def test_threat_events(self):
        """Type 2 reaches different script events depending on high-level state."""
        r = self.fixture("ai_AIThreatsReaction")
        r.wr(OBJ + 4, AI, BODY, SCRIPT)
        r.wr(NODE + 0x20, 2)
        record_events(r)
        for state, event in ((1, None), (2, 457), (3, 456), (4, None)):
            with self.subTest(state=state):
                r.trace.clear()
                r.wr(AI + 0x10, state)
                r.wr(NODE + 0x34, 0)
                r.call("ReactToThreat__19CAIThreatEvaluationPQ219CAIThreatEvaluation10ThreatInfo",
                       OBJ, NODE)
                self.assertEqual(r.trace, [] if event is None else [("event", SCRIPT, event)])
                self.assertEqual(r.rd(NODE + 0x34), int(event is not None))


class TestRebuiltAI(TestOriginalAI):
    """Run the same expectations with only the named unit substituted."""
    overlay = True
