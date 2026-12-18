"""Original and source-built PowerPC checks of area search with stubbed callees."""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

PATH, BODY, AREA, GOAL, FIRST, SECOND, THIRD, FOURTH, START, TARGET, OUT, QUEUE, LIST = [
    0x10100000 + i * 0x10000 for i in range(13)
]
QUEUE_TYPE = '__20CAreaSearchNodeQueue'
INSERT = 'Insert' + QUEUE_TYPE + 'P15CAreaSearchNode'
DELETE = 'DeleteNode__15CAreaSearchNodeP15CAreaSearchNode'
SETUP = ('Setup__15CAreaSearchNodeP15CAreaSearchNodeP13CAreaPathNode'
         'PC13CAreaPathNodeRC8CVector3T4i')
PATH_TYPE = '__18CAIAreaPathFinding'
COMPUTE = ('ComputeAStarPath' + PATH_TYPE + 'P13CAreaPathNodePC13CAreaPathNodef'
           'R20CAreaSearchNodeQueueR19CAreaSearchNodeListRC8CVector3T6')
CLOSEST = 'GetClosestPathNode__13AIPathFindingRC8CVector3i'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class AreaPathSearch(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, suffix, run):
        path = native('ai_' + suffix)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + suffix + ' first')
        self.assertEqual(run(Run()), run(Run(path)))

    def test_queue(self):
        def run(r):
            r.wr(QUEUE, 1)
            trace(r, DELETE, 1)
            pop = 'PopFirst' + QUEUE_TYPE
            self.assertEqual(r.call(pop, QUEUE), 0)
            for node, cost in [(FIRST, 9), (SECOND, 3), (THIRD, 5)]:
                r.wf(node + 40, cost)
                r.call(INSERT, QUEUE, node)
            self.assertEqual((r.rd(FIRST), r.rd(SECOND), r.rd(THIRD)), (2, 1, 3))
            r.wf(FOURTH + 40, 1)
            r.call('ReplaceElement' + QUEUE_TYPE + 'P15CAreaSearchNodeT1', QUEUE, FIRST, FOURTH)
            self.assertEqual((r.rd(FIRST), r.rd(FOURTH)), (0, 1))
            for expected in (FOURTH, SECOND):
                self.assertEqual(r.call(pop, QUEUE), expected)
                self.assertEqual(r.rd(expected), 0)
            r.call('Clear' + QUEUE_TYPE, QUEUE)
            self.assertEqual(r.trace, [(DELETE, THIRD)])
            self.assertEqual((r.rd(QUEUE), r.rd(THIRD)), (1, 0))
            return memory(r, QUEUE, 16), r.trace

        self.check('AreaSearchQueue', run)

    def test_edge_choice(self):
        def run(r):
            def vertices():
                r.wf(r.rr(5), 2, 0, 1)
                r.wf(r.rr(6), 8, 4, 5)
                return 1

            def distance():
                a, b = r.rf(r.rr(3), 2), r.rf(r.rr(4), 2)
                r.fw(1, math.dist(a, b))

            r.wr(addr('g_bInMultiplayerMode'), multiplayer)
            r.wr(FIRST + 8, AREA)
            r.wf(FIRST + 32, 5)
            r.wf(TARGET, 2, 0, 0)
            r.at('GetEdgeVertices__C13CAreaPathNodeP13CAreaPathNodeR8CVector3T2', vertices)
            r.at('DistanceXY__C8CVector3RC8CVector3', distance)
            r.at('GetCostValue__15CAreaSearchNodePC15CAreaSearchNode', lambda: r.fw(1, 2))
            r.at('GetHeuristicValue__15CAreaSearchNodeRC8CVector3', lambda: r.fw(1, 3))
            self.assertEqual(r.call(SETUP, SECOND, FIRST, GOAL, GOAL, START, TARGET, link_type), 0)
            self.assertEqual(r.rd(GOAL), SECOND)
            self.assertEqual(r.rf(SECOND + 16), expected)
            self.assertEqual(r.rf(SECOND + 32), (7, 3, 10))
            return memory(r, SECOND, 56)

        for multiplayer, link_type, expected in [(0, 2, (2, 0, 1)), (1, 1, (2, 0, 1)), (1, 2, (5, 2, 3))]:
            with self.subTest(multiplayer=multiplayer, link_type=link_type):
                self.check('SearchNodeSetup', run)

    def test_endpoint(self):
        def run(r):
            def link():
                r.wr(r.rr(6), FIRST)
                r.wr(r.rr(7), SECOND)
                return 1

            r.wr(PATH + 28, BODY)
            r.wf(TARGET, 2, 3, 17)
            r.u.mem_write(AREA + 7, b'\x07')
            r.at('WhichNetwork' + PATH_TYPE + 'RC8CVector3', lambda: network)
            r.at('DebugMsg__FPCce', lambda: None)
            r.at('NetworksAreLinked__FUcUc', lambda: connected)
            r.at('GetNextNetworkLink__FRC8CVector3UcUcPP13TriggerObjectT3', link)
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 10, 11, 12))
            trace(r, CLOSEST, 0, goal)
            r.at('GetClosestPointOnBorder__C13CAreaPathNodeRC8CVector3R8CVector3', lambda: border)
            r.at('DistanceSquaredXY__C8CVector3RC8CVector3', lambda: r.fw(1, distance))
            symbol = 'FindDestinationOnNetwork' + PATH_TYPE + 'RC8CVector3P8CVector3P13CAreaPathNodeRP13CAreaPathNode'
            result = r.call(symbol, PATH, TARGET, OUT, AREA, OUT + 16)
            self.assertEqual(result, code & 0xFFFFFFFF)
            if code == 3:
                self.assertEqual((r.rd(PATH + 164), r.rd(PATH + 168), r.rd(PATH + 172)), (1, FIRST, SECOND))
                self.assertEqual(r.rf(OUT), (10, 11, 12))
            if code in (-3, 1, 2):
                self.assertEqual(r.rf(OUT)[2], 17)
            return result, memory(r, OUT, 20), r.trace

        for network, connected, goal, border, distance, code in [
            (8, 0, GOAL, 0, 0, -1), (8, 1, GOAL, 0, 0, 3), (7, 0, 0, 0, 1, -2),
            (7, 0, GOAL, 1, 0.24, -3), (7, 0, GOAL, 1, 0.25, 2), (7, 0, GOAL, 0, 1, 1)
        ]:
            with self.subTest(code=code):
                self.check('AreaPathDestination', run)

    def test_search(self):
        def run(r):
            def remove():
                self.assertEqual((r.rr(3), r.rr(4)), (PATH + 136, FIRST))
                r.wr(PATH + 136, second)

            def compute():
                self.assertEqual((r.rr(3), r.rr(4), r.rr(5), r.rr(7)), (PATH, AREA, GOAL, PATH + 136))
                self.assertEqual(r.fr(1), 500)
                r.wr(PATH + 136, SECOND)
                r.tracecall('search')
                return success

            r.wr(PATH + 128, GOAL if reuse else 0, 0, FIRST)
            r.at('RemoveElement__11CLinkedListP18CLinkedListElement', remove)
            trace(r, DELETE, 1)
            r.at(COMPUTE, compute)
            result = r.call('GetSearchNode' + PATH_TYPE + 'P13CAreaPathNodeT1RC8CVector3T3',
                            PATH, AREA, GOAL, START, TARGET)
            self.assertEqual(result, second if reuse else SECOND if success else 0)
            self.assertEqual(r.trace, [(DELETE, FIRST)] if reuse else [('search',)])
            self.assertEqual(r.rd(PATH + 132), second if reuse else SECOND)
            return result, memory(r, PATH + 128, 16), r.trace

        for reuse, second, success in [(1, SECOND, 0), (1, 0, 0), (0, 0, 1), (0, 0, 0)]:
            with self.subTest(reuse=reuse, second=second, success=success):
                self.check('AreaPathSearch', run)

    def test_fallback(self):
        def run(r):
            def insert():
                r.wr(QUEUE, 2)

            def pop():
                r.wr(QUEUE, 1)
                return FIRST

            def append():
                r.wr(LIST, r.rr(4))

            r.at('ClearSearchNodeList' + PATH_TYPE + 'R19CAreaSearchNodeList', lambda: None)
            r.at('GetFreeNode__15CAreaSearchNode', lambda: FIRST)
            r.at(SETUP, lambda: 0)
            r.at(INSERT, insert)
            r.at('PopFirst' + QUEUE_TYPE, pop)
            r.at('AddElementAtEnd__11CLinkedListP18CLinkedListElement', append)
            r.at('AddChildrenToSearchNodeQueue' + PATH_TYPE + 'P15CAreaSearchNodePC13CAreaPathNode'
                 'R20CAreaSearchNodeQueueR19CAreaSearchNodeListRC8CVector3T5', lambda: solution)
            r.at('ClearSearchNodeQueue' + PATH_TYPE + 'R20CAreaSearchNodeQueue', lambda: None)
            trace(r, 'GetBestPath__FR19CAreaSearchNodeList', 1, FIRST)
            trim = 'TrimSolutionNodeQueue' + PATH_TYPE + 'P15CAreaSearchNodeR19CAreaSearchNodeList'
            trace(r, trim, 3)
            trace(r, 'OptimizePath' + PATH_TYPE + 'P15CAreaSearchNodeR19CAreaSearchNodeList', 3)
            r.fw(1, 500)
            result = r.call(COMPUTE, PATH, AREA, GOAL, QUEUE, LIST, START, TARGET)
            self.assertEqual(result, int(bool(solution)))
            self.assertEqual(r.trace[-2], (trim, PATH, solution or FIRST, LIST))
            self.assertEqual(len(r.trace), 2 if solution else 3)
            return result, r.trace

        for solution in (0, SECOND):
            with self.subTest(solution=solution):
                self.check('AreaSearchCompute', run)

    def test_link_existing_networks(self):
        def run(r):
            # Two existing map entries. Both callbacks must see the same link.
            r.wr(addr('g_networks') + 4, LIST)
            r.wr(LIST + 4, FIRST)
            r.wr(FIRST + 4, LIST, 0, SECOND)
            r.wr(SECOND + 4, FIRST, 0, 0)
            r.u.mem_write(FIRST + 16, bytes([3]))
            r.u.mem_write(SECOND + 16, bytes([8]))
            source = 'RegisterLinkFrom__18PathFindingNetworkP13TriggerObjectiii'
            dest = 'RegisterLinkTo__18PathFindingNetworkP13TriggerObjectiii'
            trace(r, source, 5)
            trace(r, dest, 5)
            r.call('RegisterAStarLinkPoint' + PATH_TYPE + 'P13TriggerObjectiii', BODY, 3, 8, 16)
            self.assertEqual(r.trace, [(source, FIRST + 20, BODY, 3, 8, 16),
                                       (dest, SECOND + 20, BODY, 3, 8, 16)])
            return r.trace

        self.check('AStarLinkPoint', run)
