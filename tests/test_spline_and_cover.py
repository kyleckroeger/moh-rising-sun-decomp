"""Isolated original/native PowerPC checks for AI paths, cover and bot movement.

The allocation, trigger, environment and high-level path requests are stubs.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, DATA, BUF, POINTS, OUT, OTHER, VTABLE, TARGET = [0x10100000 + n * 0x10000 for n in range(8)]
VISION = 'CheckVisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3'
GEN = 'GenerateTestSplinePath__13CAISplinePathRC20CAISplinePathManagerUiPC8PropVec3b'
CLOSEST = 'GetClosestParameter__20CAISplinePathSegmentfRC8CVector3'


def distances(r):
    r.at('sqrtf', r.sqrt)
    r.at('DistanceXY__C8CVector3RC8CVector3',
         lambda: r.fw(1, math.dist(r.rf(r.rr(3), 2), r.rf(r.rr(4), 2))))
    r.at('DistanceSquaredXY__C8CVector3RC8CVector3',
         lambda: r.fw(1, sum((a - b)**2 for a, b in zip(r.rf(r.rr(3), 2), r.rf(r.rr(4), 2)))))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SplineAndCover(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, execute):
        directory = native(unit)
        if not (directory / 'compiled.elf').is_file():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(execute(Run()), execute(Run(directory)))

    def test_knots_forward_reverse_and_short_segments(self):
        def execute(r):
            def allocate():
                self.assertEqual((r.rr(4), r.rr(5)), (248, 1024))
                return BUF

            def segment():
                r.tracecall('set', r.rr(3), r.fr(1), *(r.rf(r.rr(i)) for i in range(4, 8)))

            r.wr(DATA + 8, DATA + 0x100, DATA + 0x200, DATA + 0x300, DATA + 0x400)
            r.at('DWI_alloc', allocate)
            r.at('__20CAISplinePathSegment', lambda: r.rr(3))
            r.at('Set__20CAISplinePathSegmentfRC8CVector3N32', segment)
            r.at('sqrtf', r.sqrt)
            for step, reverse in [(2, 0), (2, 1), (0.5, 0)]:
                r.wf(POINTS, 0, 0, 0, step, 0, 0, 2 * step, 0, 0)
                r.call(GEN, OBJ, DATA, 3, POINTS, reverse)
                self.assertEqual((r.rd(OBJ), r.rd(OBJ + 4)), (BUF + 8, 2))
                self.assertEqual([r.rd(BUF + 8 + i * 80) for i in range(3)], [BUF + 88, BUF + 168, 0])
                for i, (_, where, dt, a, b, c, d) in enumerate(r.trace[-3:]):
                    self.assertEqual(where, BUF + 8 + i * 80)
                    self.assertAlmostEqual(dt, 0.25 if i == 2 or step < 1 else 0.125, places=5)
                    self.assertAlmostEqual(a[0], 0, places=5)
                    self.assertAlmostEqual(b[0], 0, places=5)
                    self.assertAlmostEqual(c[0], -step if reverse else step, places=5)
                    self.assertEqual(d, (step * (2 - i if reverse else i), 0, 0))
            return r.trace, memory(r, DATA + 0x400, 48)

        self.check('ai_spline_generate', execute)

    def test_closest_parameter_newton_scan_and_lower_limit(self):
        def execute(r):
            def expand():
                r.tracecall('expand', r.fr(1))
                r.wf(r.rr(4), r.fr(1), 0, 0)

            r.at('Expand__20CAISplinePathSegmentfR8CVector3', expand)
            r.at('ExpandSecondDerivative__20CAISplinePathSegmentfR8CVector3',
                 lambda: r.wf(r.rr(4), 0, 0, 0))
            r.wf(OBJ + 4, 0.125)
            for slope, point, expected in [(1, 0.6875, 0.6875), (0, 0.78, 0.75), (1, 0, 0.25)]:
                r.at('ExpandDerivative__20CAISplinePathSegmentfR8CVector3',
                     lambda: r.wf(r.rr(4), slope, 0, 0))
                r.wf(POINTS, point, 0, 0)
                r.fw(1, 0.25)
                r.call(CLOSEST, OBJ, POINTS)
                self.assertEqual(r.fr(1), expected)
            return r.trace

        self.check('ai_spline_closest', execute)

    def test_geometry_and_cover_probe_heights(self):
        def geometry(r):
            r.wr(addr('g_pAreaVertices'), POINTS)
            r.wf(POINTS, 1, 2, 3, 5, 2, 5)
            r.wr(OBJ + 16, 1)
            for name, want in [('GetEdgeVector', (4, 0, 2)), ('GetMidPoint', (3, 2, 4))]:
                r.call(name + '__9CAreaEdgeR8CVector3', OBJ, OUT)
                self.assertEqual(r.rf(OUT), want)
            return memory(r, OUT, 16)

        def setup(r):
            def probe():
                r.tracecall('ray', r.rf(r.rr(3)), r.rf(r.rr(4)))
                return int(len(r.trace) < 3)

            distances(r)
            r.wr(addr('g_pAreaVertices'), POINTS)
            r.wf(POINTS, 1, 2, 3, 5, 2, 5)
            r.at('GetAreaEdge__Fi', lambda: OBJ + 64 * r.rr(3))
            r.at('FindAdjacentEdge__FiiR8CVector3T2', lambda: 2 if r.rr(3) == 0 else -1)
            r.at(VISION, probe)
            r.call('SetupAreaEdge__FP13CAreaPathNodeii', DATA, 0, 1)
            self.assertEqual(r.rd(OBJ + 16), 1)
            self.assertEqual(r.rf(OBJ + 32), (0, -1, 0))
            self.assertEqual((r.rd(OBJ + 48), r.rd(OBJ + 52)), (OBJ + 128, 0))
            self.assertEqual(memory(r, OBJ, 1), b'\x02')
            self.assertEqual(len(r.trace), 3)
            for (_, start, end), z in zip(r.trace, (4.8, 5.4, 6)):
                self.assertEqual((start[:2], end[:2]), ((3, 2), (3, -2)))
                self.assertAlmostEqual(start[2], z, places=5)
                self.assertEqual(end[2], start[2])
            return r.trace, memory(r, OBJ, 64)

        self.check('ai_BotEdgeGeometry', geometry)
        self.check('ai_BotEdgeSetup', setup)

    def test_look_tangent_and_missing_neighbor(self):
        def execute(r):
            r.wr(addr('g_pAreaVertices'), POINTS)
            r.wf(POINTS, 0, 0, 0, 1, 0, 0)
            r.wr(DATA + 4, 0x02000000, DATA + 16)
            r.wr(DATA + 16, 1)
            r.wf(BUF, 1, 0, 0)
            r.wf(OTHER, 2, 1, 0)
            r.wr(OBJ + 16, 1)
            r.wr(OBJ + 4, 1)
            r.at('sqrtf', r.sqrt)
            r.at('GetPathNodeByIndex__13AIPathFindingUs', lambda: DATA)
            r.at('GetCoverEdge__Fi', lambda: OBJ if not r.rr(3) else 0)
            r.at('GetEdgeVector__9CAreaEdgeR8CVector3', lambda: r.wf(r.rr(4), 0, 3, 0))
            r.at('InsideShadow2__FR8CVector3N20', lambda: r.fw(1, r.rf(r.rr(3))[0]))
            name = 'StealthLook2__FsRC8CVector3T1R8CVector3'
            self.assertEqual(r.call(name, 0, BUF, OTHER, OUT), 0)
            r.wr(OBJ + 48, OBJ + 64)
            self.assertEqual(r.call(name, 0, BUF, OTHER, OUT), 1)
            self.assertEqual(r.rf(OUT), (0, -1, 0))
            return memory(r, OUT, 16)

        self.check('ai_BotEdgeLook', execute)

    def test_cover_score_skips_last_and_occupied_endpoints(self):
        def execute(r):
            def ends():
                r.wf(r.rr(4), 0, 0, 0)
                r.wf(r.rr(5), 2, 0, 0)

            distances(r)
            r.wr(OBJ, 0x01000000, 1, 1)
            r.wr(OBJ + 16, 0x00010002)
            r.wf(OBJ + 32, 0, 1, 0)
            r.wf(TARGET, 1, 5, 0)
            r.wf(POINTS, 1, 0, 0)
            r.wf(addr('s_BestScore'), 100)
            r.wr(addr('s_nVisChecks'), 0)
            r.at('GetMidPoint__9CAreaEdgeR8CVector3', lambda: r.wf(r.rr(4), 1, 0, 0))
            r.at('GetEdgePoints__9CAreaEdgeR8CVector3T1', ends)
            r.at('IsPointVisible__FRC8CVector3T0', lambda: 1)
            r.at('DebugMsg__FPCce', lambda: r.tracecall(r.text(r.rr(3))))
            name = 'CalcCoverScore__9CAreaEdgeiRC8CVector3T2P10CBotObjectffi'
            for occupied in [1, 0]:
                r.at('TeammateUsingCoverPoint__FiP10CBotObject', lambda: occupied)
                r.fw(1, 1)
                r.fw(2, 8)
                self.assertEqual(r.call(name, OBJ, 7, TARGET, POINTS, OTHER, 1), 1 - occupied)
            self.assertEqual(r.rd(addr('s_nVisChecks')), 1)
            self.assertLess(r.rf(addr('s_BestScore'), 1)[0], 0)
            return r.trace, memory(r, addr('s_CoverData'), 32)

        self.check('ai_BotEdgeScore', execute)

    def test_jump_trigger_pair_and_out_of_range(self):
        def execute(r):
            def index():
                return (r.rr(3) - addr('g_pTriggerObjects')) // 12

            distances(r)
            r.string_stubs()
            r.wr(addr('g_iNumPathFindingAreas'), 1)
            r.wr(addr('g_pNumTriggers'), 3)
            r.cstring(DATA, 'JumpFrom')
            r.cstring(DATA + 16, 'JumpTo')
            r.at('GetBotArea__Fs', lambda: OBJ)
            r.at('GetClassName__C13TriggerObject', lambda: DATA if index() == 0 else DATA + 16)
            r.at('GetInt__C13TriggerObjectPCc', lambda: 7)
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), index() * 5, 0, index()))
            r.at('SetJumpLinks__FP8JumpData', lambda: r.tracecall('link', r.rr(3)))
            r.at('DebugMsg__FPCce', lambda: r.tracecall('failure', r.rr(4)))
            r.call('InitJumpPoints__Fv')
            jump = addr('s_JumpData')
            self.assertEqual(memory(r, OBJ, 1), b'\xff')
            self.assertEqual(r.rf(jump + 16), (5, 0, 1))
            self.assertEqual(r.trace, [('link', jump), ('failure', 7)])
            return r.trace, memory(r, jump, 48)

        self.check('ai_BotInitJumps', execute)

    def test_strafe_second_side_is_visible(self):
        def execute(r):
            distances(r)
            r.wr(OBJ, VTABLE)
            r.wr(OBJ + 0x15a8, DATA)
            r.wr(OBJ + 0x1a10, TARGET)
            r.wf(DATA + 0x30, 10, 10, 0)
            r.wf(TARGET + 16, 0, 0, 0)
            r.slot(VTABLE, 192, lambda: r.wf(r.rr(4), 1, 0, 0))
            r.slot(VTABLE, 184, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.at('SetMoveState__10CBotObject13eBotMoveState', lambda: r.tracecall('move', r.rr(4)))
            r.at('GetIdealRange__10CBotWeaponP13CBotCharacter', lambda: r.fw(1, 0))
            r.at('MathFunRandomSign__Fv', lambda: 1)
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 2))
            r.at('GetCurrentPathNode__10CBotObject', lambda: OTHER)
            r.at('ClipLineToBorderEdge__FP13CAreaPathNodeR8CVector3T1PP13CAreaPathNode', lambda: 0)
            r.at('IsPointVisible__FRC8CVector3T0', lambda: int(r.rf(r.rr(3))[1] < 10))
            r.at('CalcAStarPath__10CBotObjectRC8CVector3P13CAreaPathNode',
                 lambda: r.tracecall('path', r.rf(r.rr(4))))
            r.call('SetStrafeTarget__10CBotObject', OBJ)
            self.assertEqual(r.trace, [('move', 2), ('path', (12, 8, 0))])
            return r.trace

        self.check('ai_BotStrafeEnemy', execute)
