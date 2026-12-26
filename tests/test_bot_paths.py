"""Original and rebuilt PowerPC checks of bot paths and cover. External calls are stubbed."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

PATH, AREA, GOAL, NODE, NEXT, START, END, OUT, EDGES, VERTICES = [
    0x10100000 + i * 0x10000 for i in range(10)
]
SPLINE = '__11CSplinePath'
CLIP = 'ClipLineToBorderEdge__FP13CAreaPathNodeR8CVector3T1PP13CAreaPathNode'
SAMPLE = 'GetTargetPos' + SPLINE + 'RC8CVector3R8CVector3'
LOOKUP = 'GetPathNodeByIndex__13AIPathFindingUs'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class BotPaths(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, suffix, case):
        path = native('ai_' + suffix)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + suffix + ' first')
        self.assertEqual(case(Run()), case(Run(path)))

    def test_control_points(self):
        def run(r):
            r.wr(NODE, following)
            r.wf(START, 1, 2, 3)
            r.wf(END, 8, 9, 10)
            r.wf(NODE + 16, 4, 5, 6)
            r.wf(NEXT + 16, 6, 7, 8)
            r.wr(PATH + 288, 1, 4)
            r.at('GetNextElement__18CLinkedListElement', lambda: r.rd(r.rr(3)))
            r.call('SplineSetup' + SPLINE + 'R8CVector3T1P15CAreaSearchNode', PATH, START, END, NODE)
            self.assertEqual(r.rf(PATH), r.rf(PATH + 16))
            self.assertEqual(r.rf(PATH + 32), (4, 5, 6))
            self.assertEqual(r.rf(PATH + 48), (6, 7, 8) if following else (8, 9, 10))
            self.assertEqual(r.rf(PATH + 240), (8, 9, 10))
            self.assertEqual((r.rd(PATH + 288), r.rd(PATH + 292)), (0, 0))
            return memory(r, PATH, 296)

        for following in (0, NEXT):
            self.check('SplinePath', run)

    def test_curve(self):
        def run(r):
            def clip():
                r.tracecall('clip', r.rr(3), r.rf(r.rr(4)), r.rf(r.rr(5)))
                r.wr(r.rr(6), GOAL)
                return int(len(r.trace) == blocked)

            for i, x in enumerate([-1, 0, length, length + 1]):
                r.wf(PATH + 16 * i, x, 1, 0)
            r.at('sqrtf', r.sqrt)
            r.at(CLIP, clip)
            r.call('CalcSplinePoints' + SPLINE + 'P13CAreaPathNodeT1', PATH, AREA, GOAL)
            self.assertEqual(r.rd(PATH + 292), count)
            self.assertEqual(len(r.trace), calls)
            self.assertEqual(r.rf(PATH + 224), (1, 0, 0))
            if count:
                samples = [r.rf(PATH + 64 + 16 * i)[0] for i in range(count)]
                self.assertEqual(samples, sorted(samples))
                self.assertAlmostEqual(samples[0] + samples[-1], length, places=4)
            return memory(r, PATH, 296), r.trace

        for length, blocked, count, calls in [(0.5, 0, 0, 3), (3, 0, 3, 7), (20, 0, 10, 14),
                                               (4, 3, 0, 3), (4, 5, 0, 5)]:
            with self.subTest(length=length, blocked=blocked):
                self.check('SplinePath', run)

    def test_target(self):
        def run(r):
            r.wf(PATH + 32, 9, 0, 0)
            r.wf(PATH + 64, 3, 0, 0)
            r.wf(PATH + 224, 1, 0, 0)
            r.wr(PATH + 292, 1)
            for x, result in [(2, 3), (3, 9), (4, 0)]:
                r.wf(START, x, 0, 0)
                r.wf(OUT, 0, 0, 0)
                r.call(SAMPLE, PATH, START, OUT)
                self.assertEqual(r.rf(OUT), (result, 0, 0))
            self.assertEqual(r.rd(PATH + 288), 1)
            return memory(r, PATH, 296)

        self.check('SplinePath', run)

    def test_jump_scan(self):
        def run(r):
            r.wr(addr('g_iNumPathFindingAreas'), 1)
            r.wr(addr('bFindJumpLinks.5582'), enabled)
            r.wr(addr('nLinksAdded'), 7)
            r.u.mem_write(AREA + 4, b'\x02\x01')
            trace(r, 'InitJumpPoints__Fv')
            trace(r, LOOKUP, 1, AREA)
            r.at('IsEdgeConnected__C13CAreaPathNodei', lambda: int(r.rr(4) == 1))
            search = 'FindMatchingXYEdge__FP13CAreaPathNodei'
            trace(r, search, 2)
            r.call('FindJumpConnections2__Fv')
            self.assertEqual(r.trace[0], ('InitJumpPoints__Fv',))
            self.assertEqual([t[2] for t in r.trace if t[0] == search], [0, 2] if enabled else [])
            self.assertEqual(r.rd(addr('nLinksAdded')), 0 if enabled else 7)
            return r.trace

        for enabled in (0, 1):
            self.check('BotJumpScan', run)

    def test_append_links(self):
        def run(r):
            r.wr(EDGES, 0x00050102)
            r.u.mem_write(AREA + 4, b'\x03\x01')
            r.wr(AREA + 12, EDGES)
            trace(r, 'GetIndexByPathNode__13AIPathFindingP13CAreaPathNode', 1, 11)
            for edge, kind in [(3, 2), (2, 3)]:
                r.call('AddLink__FP13CAreaPathNodeiT0i', AREA, edge, GOAL, kind)
            data = r.rd(AREA + 12)
            self.assertEqual(data, addr('LinkData'))
            self.assertEqual(memory(r, AREA + 4, 2), b'\x01\x03')
            self.assertEqual([r.rd(data + i * 4) for i in range(3)], [0x50102, 0x800b0300, 0xc00b0203])
            self.assertEqual((r.rd(addr('nLink')), r.rd(addr('nLinksAdded'))), (3, 2))
            return memory(r, data, 12), r.trace

        self.check('BotAddLink', run)


    def test_selection_order(self):
        def run(r):
            actor, script_filter, script, game, table, data = AREA, GOAL, NODE, NEXT, START, END
            r.wr(PATH, actor)
            r.wr(actor + 4, script_filter)
            r.wr(script_filter + 8, script)
            r.wr(script + 32, game)
            r.wr(game, table)
            r.slot(table, 32, lambda: data)
            r.wr(data + 64, aggression)
            r.wf(data + 96, 48)

            def select():
                r.tracecall(r.rr(4), r.rr(5), r.fr(1), r.fr(2))
                return 0

            r.at('ChooseCoverPoint__19CCoverpointBehavior24ECoverPointSelectionTypePC10ISceneNodeff', select)
            self.assertEqual(r.call('ChooseCoverpoint__19CCoverpointBehavior', PATH), 0)
            self.assertEqual(r.trace, [(choice, 0, 25, 48) for choice in order])
            return r.trace

        for aggression, order in [(0, [5, 4, 6]), (1, [6]), (2, [0, 1, 6])]:
            self.check('CoverpointChoose', run)

    def test_abandon_before_arrival(self):
        def run(r):
            r.wr(PATH + 28, arrived, 0, 0, point)
            r.wf(PATH + 48, 2)
            r.wf(addr('g_aigAIFilterGlobalObject') + 4, 1)
            r.at('GetModifiedPosition__C11CCoverPointR8CVector3', lambda: r.wf(r.rr(4), 1, 2, 3))
            trace(r, 'IsBlocked__11CCoverPointRC8CVector3', 1, blocked)
            trace(r, 'IsValid__C11CCoverPoint', 1, valid)
            r.call('CheckCoverpointUsefulness__19CCoverpointBehavior', PATH)
            self.assertEqual(r.rd(PATH + 36), ended)
            self.assertEqual(len(r.trace), calls)
            return r.trace, memory(r, PATH, 52)

        for point, arrived, blocked, valid, ended, calls in [
            (0, 0, 0, 1, 1, 0), (AREA, 0, 1, 1, 1, 1), (AREA, 0, 0, 1, 0, 2),
            (AREA, 1, 1, 1, 0, 1), (AREA, 1, 0, 0, 1, 1)
        ]:
            self.check('CoverpointUsefulness', run)

    def cover_list(self, r, points):
        # The STLport sentinel follows the first word of the list object.
        nodes = [NODE + i * 16 for i in range(len(points))]
        r.wr(addr('g_Coverpoints') + 4, EDGES)
        r.wr(EDGES, nodes[0], nodes[-1])
        for i, point in enumerate(points):
            r.wr(nodes[i], nodes[i + 1] if i + 1 < len(nodes) else EDGES,
                 nodes[i - 1] if i else EDGES, point)

    def test_nearest_usable(self):
        def run(r):
            self.cover_list(r, [AREA, GOAL])
            r.u.mem_write(PATH + 1432, b'\x02')
            r.wf(START, 0, 0, 0)
            r.at('Team__C11CCoverPoint', lambda: side if r.rr(3) == GOAL else 0)
            r.at('IsAvailable__C11CCoverPoint', lambda: 1)
            r.at('GetModifiedPosition__C11CCoverPointR8CVector3',
                 lambda: r.wf(r.rr(4), 4 if r.rr(3) == AREA else 2, 0, 0))
            r.at('IsPointUsable__15CAIActivityZoneRC8CVector3',
                 lambda: usable if r.rf(r.rr(4))[0] == 2 else 1)
            r.at('WhichNetwork__18CAIAreaPathFindingRC8CVector3',
                 lambda: network if r.rf(r.rr(3))[0] == 2 else 1)
            r.at('DistanceSquaredXY__C8CVector3RC8CVector3', lambda: r.fw(1, r.rf(r.rr(3))[0] ** 2))
            r.at('IsBlocked__11CCoverPointRC8CVector3', lambda: blocked if r.rr(3) == GOAL else 0)
            r.fw(1, limit)
            point = r.call('GetClosestUsableCoverPoint__FRC8CVector3fP9CAIObject', START, PATH)
            self.assertEqual(point, expected)
            return point

        for side, usable, network, blocked, limit, expected in [
            (2, 1, 1, 0, 20, GOAL), (0, 1, 1, 0, 4, 0), (1, 1, 1, 0, 20, AREA),
            (0, 0, 1, 0, 20, AREA), (0, 1, 2, 0, 20, AREA), (0, 1, 1, 1, 20, AREA)
        ]:
            self.check('CoverpointNearest', run)

    def test_rolling_cover_updates(self):
        def run(r):
            self.cover_list(r, [AREA, GOAL])
            r.wr(addr('g_bInMultiplayerMode'), multiplayer)
            r.wr(addr('g_bCoopMultiplayer'), coop)
            r.wr(addr('g_CoverpointsOutOfAreaValid'), 0)
            r.wr(PATH, NEXT)
            r.slot(NEXT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
            r.at('FixHeight__11CCoverPoint', lambda: None)
            r.at('GetPosition__C13TriggerObjectR8CVector3',
                 lambda: r.wf(r.rr(4), 100 if r.rr(3) == AREA else 101, 0, 0))
            r.at('DistanceSquared__C8CVector3RC8CVector3', lambda: r.fw(1, r.rf(r.rr(3))[0] ** 2))
            r.at('SetOutOfArea__11CCoverPointb', lambda: r.tracecall(r.rr(3), r.rr(4)))
            for count in counts:
                r.call('UpdateCoverpointsOutOfArea__19CCoverpointBehaviorPC10ISceneNode', PATH)
                self.assertEqual(len(r.trace), count)
            self.assertEqual(r.trace, ([(AREA, 0), (GOAL, 1)] * 3)[:counts[-1]])
            return r.trace

        for multiplayer, coop, counts in [(0, 0, [3, 6]), (1, 0, [2, 3]), (0, 1, [2, 3])]:
            self.check('CoverpointRange', run)

    def test_bot_cover_record(self):
        def run(r):
            areas = iter([1, 0])

            def next_area():
                r.u.mem_write(r.rr(4), b'\x00\x09')
                return next(areas)

            def score():
                r.tracecall('score', r.rr(4), r.rr(5), r.rf(r.rr(6)), r.rr(7), r.rr(8), r.fr(1), r.fr(2))
                data = addr('s_CoverData')
                r.wr(data + 80, 9 << 16, 2, 1, 0, 0x01000007, EDGES, 0x1234, 0x5678)
                return success

            def endpoints():
                r.wf(r.rr(4), 2, 0, 1)
                r.wf(r.rr(5), 6, 0, 1)

            r.wr(PATH, NEXT)
            r.slot(NEXT, 168, lambda: r.wf(r.rr(4), 0, 4, 1))
            r.u.mem_write(PATH + 7122, b'\x00\x05')
            r.u.mem_write(AREA + 4, b'\x02\x00')
            r.wr(AREA + 8, VERTICES)
            r.wr(VERTICES, 0x00030004)
            r.at('GetMinWeaponRange__10CBotObject', lambda: r.fw(1, 2))
            r.at('GetMaxWeaponRange__10CBotObject', lambda: r.fw(1, 10))
            r.at('BeginSearch__12CFloodSearchsf', lambda: r.tracecall('begin', r.rr(4), r.fr(1)))
            r.at('GetNextArea__12CFloodSearchRs', next_area)
            r.at(LOOKUP, lambda: AREA)
            r.at('GetCoverEdge__Fii', lambda: EDGES if r.rr(3) == 3 else 0)
            r.at('CalcCoverScore__9CAreaEdgeiRC8CVector3T2P10CBotObjectffi', score)
            r.at('GetEdgePoints__9CAreaEdgeR8CVector3T1', endpoints)
            r.at('GetMidPoint__9CAreaEdgeR8CVector3', lambda: r.wf(r.rr(4), 4, 0, 1))
            r.at('DistanceSquared__C8CVector3RC8CVector3', lambda: r.fw(1, 16))
            name = 'FindCover2__FiRC8CVector3P10CBotObjectR10sCoverData'
            self.assertEqual(r.call(name, 8, GOAL, PATH, OUT), success)
            self.assertEqual(r.trace, [('begin', 8, 30), ('score', 9, GOAL, (0, 4, 1), PATH, 5, 2, 10)])
            if success:
                self.assertEqual([r.rf(OUT + i * 16) for i in range(5)], [(x, 0, 1) for x in (1, 2, 4, 6, 7)])
                self.assertEqual(r.rf(OUT + 92, 1), (16,))
                self.assertEqual(memory(r, OUT + 96, 16), memory(r, addr('s_CoverData') + 96, 16))
            else:
                self.assertEqual(memory(r, OUT, 112), bytes(112))
            return memory(r, OUT, 112), r.trace

        for success in (0, 1):
            self.check('BotFindCover', run)

    def test_threat_endpoints(self):
        def run(r):
            def endpoints():
                r.wf(r.rr(4), -4, 0, 0)
                r.wf(r.rr(5), 4, 0, 0)

            r.wr(PATH, NEXT)
            r.slot(NEXT, 168, lambda: r.wf(r.rr(4), 0, 2, 0))
            r.wr(EDGES + 4, 1, 1)
            r.wf(EDGES + 32, 0, sign)
            r.wr(PATH + 7216, count)
            r.at('GetMidPoint__9CAreaEdgeR8CVector3', lambda: r.wf(r.rr(4), 0, 0, 0))
            r.at('GetEdgePoints__9CAreaEdgeR8CVector3T1', endpoints)
            r.at('DistanceSquaredXY__C8CVector3RC8CVector3', lambda: r.fw(1, 20))
            r.at('IsPointVisible__FRC8CVector3T0', lambda: visible)
            result = r.call('GetThreatPositions__9CAreaEdgeP10CBotObject', EDGES, PATH)
            self.assertEqual(result, int(added > 0))
            self.assertEqual(r.rd(PATH + 7216), count + added)
            self.assertEqual([r.rf(PATH + 7136 + (count + i) * 16)[0] for i in range(added)], [-4, 4][:added])
            return memory(r, PATH + 7136, 84)

        for count, sign, visible, added in [(0, 1, 1, 2), (4, 1, 1, 1), (5, 1, 1, 0), (0, -1, 1, 0), (0, 1, 0, 0)]:
            self.check('BotThreatPositions', run)

    def test_protection(self):
        def run(r):
            def distance():
                a, b = r.rf(r.rr(3)), r.rf(r.rr(4))
                r.fw(1, sum((x - y) ** 2 for x, y in zip(a, b)))

            r.wf(addr('cosCoverPointEffectiveAngle'), 0.86)
            r.wf(START, 0, 0, 0)
            r.wf(END, *target, 0)
            r.wf(PATH + 48, 0, 1, 0)
            r.wf(NODE + 48, enemy_x, 0, 0)
            r.u.mem_write(PATH + 1432, b'\x01')
            r.u.mem_write(NODE + 1432, bytes([team]))
            r.at('GetDirectionVector__C11CCoverPointR8CVector3', lambda: r.wf(r.rr(4), 1, 0, 0))
            r.at('GetGlobalListStart__9CAIObject', lambda: NODE)
            r.at('DistanceSquaredXY__C8CVector3RC8CVector3', distance)
            r.at('DistanceSquared__C8CVector3RC8CVector3', distance)
            r.at('sqrtf', r.sqrt)
            name = 'ProvidesCover__C11CCoverPointRC8CVector3PC8CVector3PC9CAIObject'
            result = r.call(name, AREA, START, END, PATH)
            self.assertEqual(result, expected)
            return result

        for target, enemy_x, team, expected in [
            ((4, 0), 8, 2, 0), ((0, 8), 8, 2, 0), ((5, 0), 8, 2, 1), ((8, 0), -6, 2, 0),
            ((8, 0), -10, 2, 1), ((8, 0), 1, 1, 1), ((8, 0), 1, 0, 0)
        ]:
            self.check('CoverPointProtection', run)

    def test_selection_types(self):
        def run(r):
            def distance():
                a, b = r.rf(r.rr(3)), r.rf(r.rr(4))
                r.fw(1, sum((x - y) ** 2 for x, y in zip(a, b)))

            self.cover_list(r, [AREA])
            r.wf(START, 0, 0, 0)
            r.wf(END, 10, 0, 0)
            r.at('GetModifiedPosition__C11CCoverPointR8CVector3', lambda: r.wf(r.rr(4), x, y, 0))
            r.at('Team__C11CCoverPoint', lambda: 0)
            r.at('IsAvailable__C11CCoverPoint', lambda: 1)
            r.at('IsPointUsable__15CAIActivityZoneRC8CVector3', lambda: 1)
            r.at('IsBlocked__11CCoverPointRC8CVector3', lambda: 0)
            r.at('ProvidesCover__C11CCoverPointRC8CVector3PC8CVector3PC9CAIObject', lambda: 1)
            r.at('DistanceSquared__C8CVector3RC8CVector3', distance)
            r.at('sqrtf', r.sqrt)
            name = 'ChooseCoverPointByType__FRC8CVector3PC8CVector324ECoverPointSelectionTypeffP9CAIObject'
            selected = []
            for kind in range(7):
                r.fw(1, 400)
                r.fw(2, 900)
                if r.call(name, START, END, kind, PATH) == AREA:
                    selected.append(kind)
            self.assertEqual(selected, expected)
            return selected

        for x, y, expected in [(3, 0, [1, 6]), (0, 15, [2, 6]), (0, 5, [3, 6]),
                               (-12, 0, [4, 6]), (-2, 0, [5, 6]), (5, 0, [])]:
            self.check('CoverpointByType', run)

    def test_capability_gate(self):
        def run(r):
            r.wr(PATH + 28, arrived)
            r.wr(PATH + 40, AREA)
            r.at('GetStyle__C11CCoverPoint', lambda: style)
            name = 'GetCapabilities__19CCoverpointBehavior11ECapability'
            capabilities = [i for i in range(12) if r.call(name, PATH, i)]
            self.assertEqual(capabilities, expected)
            return capabilities

        for arrived, style, expected in [(0, 1, [1, 6, 10]), (1, 2, [1, 2, 3, 6, 7, 10]),
                                         (1, 4, [1, 6, 7, 10]), (1, 5, [1, 6, 7, 10])]:
            self.check('CoverpointCapabilities', run)

    def test_walk_events(self):
        def run(r):
            def collision():
                r.tracecall('segment', r.rf(r.rr(3)), r.rf(r.rr(4)))
                return blocked

            def event():
                r.tracecall('event', r.rr(4))

            r.wr(PATH, AREA)
            r.wr(PATH + 36, ended, GOAL)
            r.wf(PATH + 64, distance, 0, 0)
            r.wf(AREA + 48, 0, 0, 0)
            r.wf(AREA + 96, 1, 0, 0)
            r.wr(AREA + 1836, NEXT)
            r.slot(NEXT, 136, lambda: NODE)
            r.wf(addr('g_aigAIFilterGlobalObject') + 4, 3)
            trace(r, 'CheckCoverpointUsefulness__19CCoverpointBehavior')
            trace(r, 'UpdateAStarPathWalk__18CAIAreaPathFinding')
            trace(r, 'FinishPath__18CAIAreaPathFinding')
            trace(r, 'ForceMoveTargetUpdate__19CCoverpointBehavior')
            r.at('BSObjectTriggerEvent__FP8BSObjectUsPvT0b', event)
            r.at('Distance__C8CVector3RC8CVector3', lambda: r.fw(1, distance))
            r.at('GetDirectionVector__C11CCoverPointR8CVector3', lambda: r.wf(r.rr(4), 1, 0, 0))
            r.at('MathFunCloseToZero__Fff', lambda: int(abs(r.fr(1)) < r.fr(2)))
            r.at('PathDistance__C18CAIAreaPathFinding', lambda: r.fw(1, distance))
            r.at('CheckCollisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3', collision)
            r.at('sqrtf', r.sqrt)
            r.call('WalkToCoverPoint__19CCoverpointBehavior', PATH)
            self.assertEqual([x[1] for x in r.trace if x[0] == 'event'], expected)
            self.assertEqual(r.rd(PATH + 28), int(bool(expected) and not ended))
            return memory(r, PATH, 92), r.trace

        for distance, blocked, ended, expected in [
            (1.5, 0, 0, [55]), (1.5, 1, 0, []), (0.8, 0, 0, [57]),
            (0.2, 0, 0, [54]), (1, 0, 1, [60]), (4, 0, 0, [])
        ]:
            self.check('CoverpointWalk', run)

    def test_edge_pairing(self):
        def run(r):
            def height():
                r.tracecall('height', *(r.rf(r.rr(i)) for i in range(3, 7)))
                r.fw(1, -2)

            r.wr(addr('g_iNumPathFindingAreas'), 2)
            r.wr(addr('g_pAreaVertices'), VERTICES)
            for i, point in enumerate([(0, 0, 0), (4, 0, 0), (offset, 0, 2), (4, 0, 2), (2, 3, 2)]):
                r.wf(VERTICES + i * 12, *point)
            for area, points in [(AREA, [0, 1, 4]), (GOAL, [a, b, 4])]:
                r.u.mem_write(area + 4, b'\x03\x00')
                r.wr(area + 8, area + 16)
                r.u.mem_write(area + 16, b''.join(i.to_bytes(2, 'big') for i in points))
            r.at(LOOKUP, lambda: GOAL if r.rr(3) else AREA)
            r.at('GetHeightDiff__FR8CVector3N30', height)
            r.at('SetJumpConnections2__FfP13CAreaPathNodeT1i',
                 lambda: r.tracecall('link', r.fr(1), r.rr(3), r.rr(4), r.rr(5)))
            r.call('FindMatchingXYEdge__FP13CAreaPathNodei', AREA, 0)
            self.assertEqual(len(r.trace), 2 if match else 0)
            if match:
                self.assertEqual(r.trace[1], ('link', -2, AREA, GOAL, 0))
            return r.trace

        for a, b, offset, match in [(2, 3, 0, True), (3, 2, 0.00005, True),
                                     (2, 3, 0.001, False), (0, 3, 0, False)]:
            self.check('BotMatchEdges', run)

    def test_team_reservation(self):
        def run(r):
            r.wr(addr('g_bTeamDM'), teams)
            r.wr(addr('g_NumBotsCreated'), 2)
            r.wr(addr('g_BotMan') + 64, PATH, AREA)
            r.wr(PATH, NODE)
            r.wr(AREA, NEXT)
            r.slot(NODE, 696, lambda: 1)
            r.slot(NEXT, 696, lambda: team)
            r.wr(AREA + 7400, mode)
            r.u.mem_write(AREA + 7122, b'\x00\x07')
            result = r.call('TeammateUsingCoverPoint__FiP10CBotObject', index, PATH)
            self.assertEqual(result, expected)
            return result

        for teams, team, mode, index, expected in [
            (0, 1, 1, 7, 0), (1, 1, 1, 7, 1), (1, 1, 2, 7, 1), (1, 1, 3, 7, 0),
            (1, 2, 1, 7, 0), (1, 1, 1, 8, 0)
        ]:
            self.check('BotCoverTeammate', run)

    def test_jump_areas(self):
        def run(r):
            jump = addr('s_JumpData') + 3 * 48
            r.wf(jump, 1, 2, 3, -7)
            r.wf(jump + 16, 4, 5, 6, 8)
            endpoints = []

            def closest():
                endpoints.append(r.rf(r.rr(3), 4))
                return AREA if len(endpoints) == 1 else GOAL

            r.at('GetClosestPathNode__13AIPathFindingRC8CVector3i', closest)
            r.at('ContainsPoint__C13CAreaPathNodeRC8CVector3', lambda: int(r.rr(3) != fallback))
            r.at('FindContainingArea__FR8CVector3', lambda: 7)
            r.at(LOOKUP, lambda: NEXT)
            r.at('GetIndexByPathNode__13AIPathFindingP13CAreaPathNode',
                 lambda: {AREA: 2, GOAL: 5, NEXT: 7}[r.rr(3)])
            r.at('GetBotArea__Fs', lambda: OUT)
            r.call('SetJumpLinks__FP8JumpData', jump)
            self.assertEqual(endpoints, [(1, 2, 3, 1), (4, 5, 6, 1)])
            self.assertEqual(r.rf(jump, 8), (1, 2, 3, -7, 4, 5, 6, 8))
            self.assertEqual(memory(r, OUT, 1), b'\x03')
            self.assertEqual(r.rd(jump + 32), indices)
            return memory(r, jump, 48)

        for fallback, indices in [(0, 0x20005), (AREA, 0x70005), (GOAL, 0x20007)]:
            self.check('BotJumpLinks', run)

    def test_open_ratio(self):
        def run(r):
            def length():
                a, b = r.rf(r.rr(3), 2), r.rf(r.rr(4), 2)
                r.fw(1, sum((x - y) ** 2 for x, y in zip(a, b)) ** 0.5)

            r.wr(addr('g_pAreaVertices'), VERTICES)
            r.wf(VERTICES, 0, 0, 2, 3, 0, 3, 3, 4, 0)
            r.wr(AREA + 4, 0x02010000, NODE)
            r.u.mem_write(NODE, b'\x00\x00\x00\x01\x00\x02')
            r.at('DistanceXY__C8CVector3RC8CVector3', length)
            r.at('IsEdgeConnected__C13CAreaPathNodei', lambda: int(r.rr(4) == edge))
            r.at('GetBotArea__FP13CAreaPathNode', lambda: OUT)
            r.call('CalculateOpenRatio__FP13CAreaPathNode', AREA)
            self.assertAlmostEqual(r.rf(OUT + 4, 1)[0], expected)
            return memory(r, OUT, 16)

        for edge, expected in enumerate([3 / 12, 4 / 12, 5 / 12]):
            self.check('BotOpenRatio', run)

    def test_visibility_height(self):
        def run(r):
            def check_line():
                for reg, height in [(3, 4.4), (4, 7.4)]:
                    self.assertAlmostEqual(r.rf(r.rr(reg))[2], height, places=5)
                r.tracecall('line', r.rf(r.rr(3)), r.rf(r.rr(4)), r.rr(5), r.rr(6))
                return blocked

            r.wf(START, 1, 2, 3)
            r.wf(END, 4, 5, 6)
            r.at('CheckVisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3', check_line)
            self.assertEqual(r.call('IsPointVisible__FRC8CVector3T0', START, END), blocked ^ 1)
            return r.trace

        # Environment queries return an integer. The original toggles only bit zero.
        for blocked in (0, 1, 2, 3):
            self.check('BotPointVisible', run)

    def test_cover_direction(self):
        def run(r):
            r.wr(addr('_7CMatrix.s_ClassInit'), ready)
            trace(r, 'InitClass__7CMatrix')
            r.at('GetMatrix__C13TriggerObjectR7CMatrix', lambda: r.wf(r.rr(4) + 16, 3, 4, 5, 6))
            r.call('GetDirectionVector__C11CCoverPointR8CVector3', AREA, OUT)
            self.assertEqual(r.rf(OUT), (3, 4, 5))
            self.assertEqual(len(r.trace), 1 - ready)
            return memory(r, OUT, 16), r.trace

        for ready in (0, 1):
            self.check('CoverPointDirection', run)

    def test_peek_positions(self):
        def run(r):
            r.at('GetDirectionVector__C11CCoverPointR8CVector3', lambda: r.wf(r.rr(4), 1, 0, 0))
            r.at('GetModifiedPosition__C11CCoverPointR8CVector3', lambda: r.wf(r.rr(4), 0, 0, 0))
            r.at('GetStyle__C11CCoverPoint', lambda: style)
            r.call('GetPeekLocation__11CCoverPoint', OUT, AREA)
            for component, value in zip(r.rf(OUT), expected):
                self.assertAlmostEqual(component, value)
            return memory(r, OUT, 16)

        for style, expected in enumerate([(0.8, 0, 1), (0, 0.8, 1), (0, -0.8, 1)] + [(0, 0, 1.8)] * 3):
            self.check('CoverPointPeek', run)
