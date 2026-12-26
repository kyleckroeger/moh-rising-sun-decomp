"""Original and source-built PowerPC checks of route setup with stubbed callees."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

PATH, BODY, MOVE, AREA, GOAL, NODE, POINT, SPLINE, TARGET = [
    0x10100000 + i * 0x10000 for i in range(9)
]
TYPE = '__18CAIAreaPathFinding'
SETUP = 'SetupBotAStarPathWalk' + TYPE + 'RC8CVector3'
START = 'StartAStarPathWalk' + TYPE
CLOSEST = 'GetClosestPathNode__13AIPathFindingRC8CVector3i'
FIND = 'FindDestinationOnNetwork' + TYPE + 'RC8CVector3P8CVector3P13CAreaPathNodeRP13CAreaPathNode'
SEARCH = 'GetSearchNode' + TYPE + 'P13CAreaPathNodeT1RC8CVector3T3'
CANT = 'CantReachTarget__13CAILocomotion'
COMMIT = 'SetupAStarPathWalkCommit' + TYPE
MULTI = 'g_bInMultiplayerMode'
RETRY = 'RetryPath' + TYPE + 'RC8CVector3T1'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class AreaPathWalk(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case):
        path = native('ai_' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')

        def run(r):
            r.wr(PATH + 24, SPLINE, BODY, MOVE)
            r.wr(PATH + 40, 1)
            r.wf(BODY + 16, 1, 2, 3)
            r.wf(PATH + 64, 4, 5, 6)
            r.wf(MOVE + 32, 7, 8, 9)
            r.wf(TARGET + 48, 10, 11, 12)
            r.wr(NODE + 8, AREA)
            r.wf(NODE + 16, 2, 3, 4)
            r.wf(addr('g_aigAIFilterGlobalObject') + 4, 10)
            r.wr(addr(MULTI), 0)
            trace(r, 'StopAStarPathWalk' + TYPE, 1)
            trace(r, 'StopWalkByType__13CAILocomotion23AIOBJECT_PATH_WALK_TYPE', 2)
            trace(r, COMMIT, 1)
            trace(r, CANT, 1)
            trace(r, CLOSEST, 0, AREA)
            r.at('DebugMsg__FPCce', lambda: None)
            r.at('ContainsPoint__C13CAreaPathNodeRC8CVector3', lambda: 1)
            r.at('GetIndexByPathNode__13AIPathFindingP13CAreaPathNode', lambda: 1)
            r.at('DistanceSquared__C8CVector3RC8CVector3', lambda: r.fw(1, 3))
            r.at('sqrtf', r.sqrt)
            case(r)
            return memory(r, PATH, 188), memory(r, MOVE, 68), r.trace

        self.assertEqual(run(Run()), run(Run(path)))

    def route(self, r, code, node):
        def find():
            r.tracecall('find', r.rf(r.rr(4)))
            r.wf(r.rr(5), 15, 16, 17)
            r.wr(r.rr(7), GOAL)
            return code

        def search():
            r.tracecall('search', r.rr(4), r.rr(5), r.rf(r.rr(6)), r.rf(r.rr(7)))
            return node

        def spline():
            r.tracecall('spline', r.rr(3), r.rf(r.rr(4)), r.rf(r.rr(5)), r.rr(6))

        r.at(FIND, find)
        r.at(SEARCH, search)
        r.at('SplineSetup__11CSplinePathR8CVector3T1P15CAreaSearchNode', spline)

    def test_object(self):
        def case(r):
            self.route(r, code, node)
            result = r.call(START + 'P9CAIObject21EAStarDestinationInfo', PATH, TARGET, mode)
            self.assertEqual(result, success)
            self.assertIn(('find', (10, 11, 12)), r.trace)
            self.assertEqual(r.rd(PATH + 80), TARGET if success else 0)
            if success:
                self.assertEqual(r.rf(PATH + 96), (10, 11, 12))
                self.assertEqual(r.rd(MOVE + 60), 2)

        for code, node, mode, success in [(1, NODE, 0, 1), (2, NODE, 0, 0), (2, NODE, 1, 1), (1, 0, 1, 0)]:
            with self.subTest(code=code, node=node, mode=mode):
                self.check('AIAreaPathFinding', case)

    def test_bot(self):
        def case(r):
            self.route(r, 1, NODE)
            r.wr(PATH + 20, AREA)
            self.assertEqual(r.call(SETUP + 'T1b', PATH, POINT, POINT, commit), 1)
            self.assertEqual(r.rf(MOVE + 16), (2, 3, 4))
            self.assertAlmostEqual(r.rf(PATH + 96)[2], 9.4, places=5)
            self.assertEqual(r.trace[0], ('find', (7, 8, 9)))
            self.assertEqual(r.trace[2][0:2], ('spline', SPLINE))
            self.assertAlmostEqual(r.trace[2][2][2], 3.4, places=5)
            self.assertEqual((COMMIT, PATH) in r.trace, bool(commit))

        for commit in (0, 1):
            self.check('AIAreaPathFinding', case)

    def test_explicit_destination(self):
        def case(r):
            self.route(r, -1, NODE)
            r.wf(POINT, 7, 9, 11)
            result = r.call(SETUP + 'P13CAreaPathNode', PATH, POINT, supplied)
            self.assertEqual(result, int(bool(supplied)))
            if supplied:
                self.assertEqual(r.rf(PATH + 112), (7, 9, 11))
                self.assertEqual(r.trace[-1], (COMMIT, PATH))
                self.assertNotIn('find', [t[0] for t in r.trace])
            else:
                self.assertEqual(r.rf(PATH + 112), (1, 2, 3))
                self.assertEqual(r.rf(MOVE + 16), (1, 2, 3))
                self.assertEqual(r.rd(PATH + 152), 1)

        for supplied in (GOAL, 0):
            self.check('AIAreaPathFinding', case)

    def test_retry(self):
        def case(r):
            self.route(r, code, node)
            r.wr(PATH + 164, 1)
            r.wr(addr(MULTI), 1)
            r.wf(POINT, 3, 2, 1)
            r.call(RETRY, PATH, POINT, POINT)
            self.assertEqual(r.rd(PATH + 164), 0)
            self.assertEqual((CANT, MOVE) in r.trace, not node)
            self.assertEqual(r.rf(PATH + 148, 1), (0 if code < 0 else 11,))
            if node:
                self.assertEqual(r.trace[-1], ('spline', SPLINE, (3, 2, 1), (15, 16, 17), NODE))
            elif code >= 0:
                self.assertEqual(r.rf(MOVE + 16), (15, 16, 17))
                self.assertEqual(r.rd(PATH + 8), 0)

        for code, node in [(-1, 0), (1, 0), (1, NODE)]:
            with self.subTest(code=code, node=node):
                self.check('AIAreaPathFinding', case)


    def test_script_point(self):
        def case(r):
            def setup():
                self.assertEqual((r.rr(3), r.rr(6)), (PATH, 1))
                self.assertEqual(r.rf(r.rr(4)), (0, 0, 0))
                self.assertEqual(r.rf(r.rr(5)), (0, -1, 0))
                if not multiplayer:
                    self.assertEqual(r.rr(7), 1)
                r.tracecall('setup')
                return success

            r.wr(addr(MULTI), multiplayer)
            r.wr(MOVE + 56, POINT)
            r.wf(POINT, 1, 6, 3)
            trace(r, 'UpdateArbitraryPoint__13CAILocomotion', 1)
            symbol = SETUP + 'T1b' if multiplayer else 'SetupAStarPathWalk' + TYPE + 'RC8CVector3T1b21EAStarDestinationInfo'
            r.at(symbol, setup)
            result = r.call(START + '21EAStarDestinationInfo', PATH, 1)
            self.assertEqual(result, success)
            self.assertEqual(r.rf(MOVE + 32), (1, 6, 3))
            self.assertEqual(r.rd(MOVE + 60), success * 2)
            self.assertEqual(r.trace[-1], ('setup',))

        for multiplayer, success in [(0, 1), (1, 0)]:
            self.check('AIAreaPathFinding', case)

    def test_greedy_search(self):
        def case(r):
            def score():
                r.tracecall('score', r.rr(3))
                r.fw(1, 1 if r.rr(3) == AREA else 4)

            r.u.mem_write(AREA + 5, b'\x01')
            r.wr(AREA + 12, TARGET)
            r.wr(TARGET, 0xc00a0000)
            r.at('GetFurthestVertex__C13CAreaPathNodeRC8CVector3T1P8CVector3b', score)
            trace(r, 'GetPathNodeByIndex__13AIPathFindingUs', 1, GOAL)
            r.fw(1, distance)
            result = r.call('GreedySearchAwayFromPoint' + TYPE + 'RC8CVector3fb', PATH, POINT, 1)
            self.assertEqual(result, expected)
            self.assertEqual(len(r.trace), 2 if distance == 1 else 4)
            if distance > 1:
                self.assertEqual(r.trace[2][1], 10)

        for distance, expected in [(1, AREA), (2, GOAL), (3, 0)]:
            with self.subTest(distance=distance):
                self.check('AIAreaPathFinding', case)

    def test_update_stall(self):
        def case(r):
            r.wr(addr(MULTI), multiplayer)
            r.wr(PATH + 8, AREA)
            r.wr(PATH + 128, GOAL)
            r.wr(PATH + 180, 1)
            r.wf(PATH + 156, previous)
            r.wr(PATH + 160, 3)
            r.wf(MOVE + 64, 12)
            r.at('GetCurrentObjectivePosition__13CAILocomotion', lambda: MOVE + 16)
            teleport = 'TeleportToNextPositionOnPath' + TYPE
            trace(r, teleport, 1)
            r.call('UpdateAStarPathWalk' + TYPE, PATH)
            self.assertEqual((teleport, PATH) in r.trace, moved)
            self.assertEqual(r.rf(PATH + 148, 1), (11,))
            self.assertEqual(r.rd(PATH + 160), count)
            self.assertEqual(r.rf(PATH + 156, 1), (best,))

        for multiplayer, previous, moved, count, best in [
            (0, 3, True, 0, 1000), (1, 3, False, 4, 3), (0, 4, False, 3, 3)
        ]:
            with self.subTest(multiplayer=multiplayer, previous=previous):
                self.check('AIAreaPathFinding', case)

    def test_update_phase(self):
        def case(r):
            def retry():
                r.tracecall('retry', r.rf(r.rr(4)), r.rf(r.rr(5)))

            r.wr(PATH + 180, phase)
            r.wr(PATH + 172, TARGET)
            r.wf(PATH + 112, 1, 2, 0)
            r.wf(MOVE + 64, 12)
            r.at(RETRY, retry)
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 10, 11, 12))
            r.at('DistanceXY__C8CVector3RC8CVector3', lambda: r.fw(1, distance))
            r.call('UpdateAStarPathWalk' + TYPE, PATH)
            self.assertEqual(r.rf(MOVE + 16), (4, 5, 6) if phase == 0 else (10, 11, 12))
            self.assertEqual(r.rd(PATH + 180), 1 if retrying else phase)
            self.assertEqual(r.trace, [('retry', (1, 2, 3), (0, 0, 1))] if retrying else [])

        for phase, distance, retrying in [(0, 0, True), (2, 0.5, False), (2, 0.49, True)]:
            with self.subTest(phase=phase, distance=distance):
                self.check('AIAreaPathFinding', case)

    def test_update_crossing(self):
        def case(r):
            self.route(r, 1, 0)
            r.wr(PATH + 8, AREA)
            r.wr(PATH + 128, GOAL, NODE)
            r.wr(PATH + 180, 1)
            r.wr(NODE + 8, GOAL)
            r.u.mem_write(GOAL + 6, b'\x01')
            r.wf(NODE + 16, 2, 2, 3)
            r.wf(BODY + 16, x, 2, 3)
            r.wf(MOVE + 64, 12)
            r.wf(PATH + 148, 12)
            r.at('GetClosestPosition__C13CAreaPathNodeRC8CVector3R8CVector3',
                 lambda: r.wf(r.rr(5), 0, 2, 3))
            r.at('GetCurrentObjectivePosition__13CAILocomotion', lambda: MOVE + 16)
            r.at('DistanceSquaredXY__C8CVector3RC8CVector3', lambda: r.fw(1, (x - 2) ** 2))
            r.call('UpdateAStarPathWalk' + TYPE, PATH)
            self.assertEqual(r.rd(PATH + 152), advance)
            self.assertEqual(r.rd(PATH + 8), GOAL if advance else AREA)
            self.assertEqual([t[0] for t in r.trace], ['search'] if advance else [])

        for x, advance in [(1, 0), (1.5, 1), (3, 1), (4, 0)]:
            with self.subTest(x=x):
                self.check('AIAreaPathFinding', case)

    def test_path_cost(self):
        def case(r):
            def cost():
                r.tracecall('cost', r.rr(3), r.rr(4))
                r.fw(1, 2 if r.rr(3) == AREA else 5)

            symbol = 'PathDistance__C18CAIAreaPathFinding'
            r.at('GetNextElement__18CLinkedListElement', lambda: r.rd(r.rr(3)))
            r.at('GetCostValue__15CAreaSearchNodePC15CAreaSearchNode', cost)
            r.call(symbol, PATH)
            self.assertEqual(r.fr(1), 0)
            r.wr(PATH + 136, NODE)
            r.wr(NODE, AREA)
            r.wr(AREA, GOAL)
            r.call(symbol, PATH)
            self.assertEqual(r.fr(1), 7)
            self.assertEqual(r.trace, [('cost', AREA, NODE), ('cost', GOAL, AREA)])

        self.check('AIAreaPathFinding', case)

    def test_edge_queries(self):
        def case(r):
            r.u.mem_write(AREA + 5, b'\x01')
            r.wr(AREA + 8, TARGET, NODE)
            r.wr(addr('g_pAreaVertices'), BODY)
            r.wr(NODE, 0xc0050001)
            r.wr(TARGET, 0x00000001)
            r.wf(BODY, 3, 4, 0, 6, 8, 0)
            if query == 'LineEndsAtLinkEdge':
                trace(r, 'GetPathNodeByIndex__13AIPathFindingUs', 1, GOAL)
                symbol = 'LineEndsAtLinkEdge__C13CAreaPathNodeRC6CLine2P13CAreaPathNode'
                for x, y, result in [(3, 4, 1), (6, 8, 1), (4, 5, 0)]:
                    r.wf(POINT + 8, x, y)
                    self.assertEqual(r.call(symbol, AREA, POINT, GOAL), result)
            else:
                symbol = 'GetNextNode__C13CAreaPathNodeR6CLine2i'
                trace(r, 'Intersect__C6CLine2RC6CLine2fP8CVector2', 0, 1)
                self.assertEqual(r.call(symbol, AREA, POINT, 5), 0xffffffff)
                self.assertEqual(r.call(symbol, AREA, POINT, -1), 5)
                self.assertEqual(len(r.trace), 1)

        for query in ('LineEndsAtLinkEdge', 'GetNextNode'):
            self.check('AreaPathNode', case)
