"""Isolated AI checks against GR8E69 and the native reconstruction.

Scene queries, scripted positions, random draws and target scoring are stubs.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

AI, AIM, OTHER, PHYSICS, PARAMS, SCENE, TABLE, POINT, TREE, SCRIPT = [
    0x10100000 + i * 0x10000 for i in range(10)
]
VISIBLE = 'CouldVisionSeeTarget__12CAITargeting'
LAST = 'GetLastSeenTargetPosition__12CAITargetingR8CVector3'
TIME = 'g_aigAIFilterGlobalObject'
UPDATE = 'Update__15CAILaggedVectorRC8CVector3T1f'
ADJUST = 'AdjustAimPosition__12CAITargetingP8CVector3iP24AIFILTER_WEAPON_AIM_MODE'
LOS = 'CheckVisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3'


def aim_setup(r):
    r.wr(AIM + 4, PHYSICS, PARAMS)
    r.wr(AIM + 0x14, OTHER)
    r.wf(PARAMS + 8, 2, 1)
    r.wf(PHYSICS + 16, 0, 0, 0)
    r.wf(PHYSICS + 0x70, 0, 1, 0)
    r.wf(OTHER + 0x30, 10, 0, 0)
    r.wf(OTHER + 0x90, 5, 3, 0)
    r.wf(addr(TIME) + 4, 12)
    r.wr(AIM + 0x100, 7, 8)
    r.at('Distance__C8CVector3RC8CVector3',
         lambda: r.fw(1, math.dist(r.rf(r.rr(3)), r.rf(r.rr(4)))))
    r.at('sqrtf', r.sqrt)
    r.at(ADJUST, lambda: r.tracecall('adjust', r.rf(r.rr(4)), r.rr(5)))
    r.at('UpdatePostionOffsetMin__12CAITargeting', lambda: r.tracecall('offset'))
    r.at(LAST, lambda: r.wf(r.rr(4), 0, -2, 0))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class AimAndSelection(unittest.TestCase):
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

    def test_snap_once_preserves_height_and_applies_relative_yaw(self):
        def execute(r):
            r.wr(AIM + 4, SCENE, PHYSICS)
            r.wr(SCENE, TABLE)
            r.wf(AIM + 16, 5, -2, 14)
            r.wf(AIM + 32, 0.5)
            r.wr(AIM + 36, 1, 1)
            r.call('Init__7CAISnap', AIM)
            self.assertEqual(memory(r, AIM + 36, 8), bytes(8))
            r.slot(TABLE, 168, lambda: r.wf(r.rr(4), 1, 0, 3))
            r.at('GetYaw__C11CAnimObject', lambda: r.fw(1, 1.25))
            r.at('SetYaw__11CAnimObjectf', lambda: r.tracecall('yaw', r.rr(3), r.fr(1)))
            r.wr(AIM + 36, 1, 1)
            for _ in range(2):
                r.fw(1, 2)
                r.call('Update__7CAISnapf', AIM)
            self.assertEqual(r.rd(AIM + 40), 0)
            self.assertEqual(r.rf(PHYSICS + 16), (5, -2, 3))
            self.assertEqual(r.rf(SCENE + 0x1a0), (2, -1, 0))
            self.assertEqual(r.trace, [('yaw', SCENE, 1.75)])
            return r.trace, memory(r, AIM, 44), memory(r, PHYSICS, 32)

        self.check('ai_AISnap', execute)

    def test_initial_aim_and_filter_resets(self):
        def execute(r):
            aim_setup(r)

            def reset():
                base = r.rr(3)
                r.wf(base, *r.rf(r.rr(4)))
                r.wf(base + 16, *r.rf(r.rr(5)))
                r.tracecall('reset', base - AIM, r.rf(base))

            draws = iter((1, -1, 2))
            r.at('MathFunRandomRealSigned__Fff', lambda: r.fw(1, next(draws)))
            r.at('Init__15CAILaggedVectorff', lambda: r.wf(r.rr(3) + 32, r.fr(1), r.fr(2)))
            r.at('Reset__15CAILaggedVectorRC8CVector3T1', reset)
            r.at('GetPosition__C9CAITarget', lambda: r.wf(r.rr(3), 10, 0, 0, 1))
            r.call('CalculateTargetPosition__12CAITargeting', AIM)
            self.assertEqual(r.rd(AIM + 0x104), 0)
            self.assertEqual(r.rf(AIM + 0xc0), (5, 3, 0))
            self.assertEqual(r.rf(AIM + 0x70), (10.5, -0.5, 1))
            self.assertEqual(r.rf(AIM + 0xf8, 1), (12,))
            self.assertEqual([x[0] for x in r.trace], ['reset', 'offset', 'reset', 'reset', 'adjust'])
            return r.trace, memory(r, AIM, 0x108)

        self.check('ai_targeting_calculate', execute)

    def test_tracking_removes_forward_motion_and_updates_alert(self):
        def execute(r):
            aim_setup(r)

            def lag():
                current = r.rf(r.rr(4))
                r.tracecall('lag', r.rr(3) - AIM, current, r.fr(1))
                r.wf(r.rr(3), *current)

            r.at(UPDATE, lag)
            r.at(VISIBLE, lambda: 1)
            r.wr(AIM + 0x38, 1)
            r.wr(AIM + 0xf0, 1, 1)
            r.wf(AIM + 0xf8, 10)
            r.call('UpdateTargetPosition__12CAITargeting', AIM)
            self.assertEqual(r.trace[0], ('lag', 0xc0, (5, 2, 0), 2))
            self.assertEqual(r.trace[-2:], [('offset',), ('adjust', (10, 0, 0), 7)])
            self.assertEqual(r.rf(AIM + 0x70), (10, 2, 0))
            self.assertEqual(memory(r, AIM + 0xf0, 8), bytes(8))
            r.wr(AIM + 0x38, 0)
            r.call('UpdateTargetPosition__12CAITargeting', AIM)
            self.assertEqual(r.trace[-1], ('adjust', (0, -2, 0), 7))
            self.assertAlmostEqual(r.rf(AIM + 0x70)[1], -1.6, places=5)
            return r.trace, memory(r, AIM, 0x108)

        self.check('ai_targeting_track', execute)

    def test_arbitrary_point_modes_and_fallback(self):
        def execute(r):
            aim_setup(r)
            r.wr(AI + 8, AIM)
            r.wr(AI + 0x38, POINT)
            r.wf(AIM + 0x40, 1, 2, 3)
            r.at(VISIBLE, lambda: 1)
            name = 'UpdateArbitraryPoint__13CAILocomotion'
            for mode in range(13):
                r.wf(POINT, 4, 5, 6)
                r.wr(AI + 0x30, mode)
                r.call(name, AI)
                expect = (1, 2, 3) if mode in (0, 1, 2, 8, 12) else (4, 5, 6)
                self.assertEqual(r.rf(POINT), expect)
            r.at(VISIBLE, lambda: 0)
            r.wr(AIM + 0x34, 1)
            r.call(name, AI)
            self.assertEqual(r.rf(POINT), (0, -2, 0))
            r.wr(AIM + 0x34, 0)
            r.call(name, AI)
            self.assertEqual(r.rd(AI + 0x30), 3)
            return memory(r, AI, 64), memory(r, POINT, 12)

        self.check('ai_locomotion_arbitrary', execute)

    def test_two_sight_heights_and_script_target_exclusion(self):
        def execute(r):
            def look():
                r.wf(r.rr(4), 1, 0, 0)
                r.wf(r.rr(5), 0, 0, 0)

            def probe():
                r.tracecall('probe', round(r.rf(r.rr(4))[2], 3), r.rr(5), r.rr(6))
                return len(r.trace) % 2

            r.wr(AI + 8, SCENE)
            r.wr(AI + 0x72c, TABLE)
            r.slot(TABLE, 112, look)
            r.wf(POINT, 1, 0, 1)
            r.at('IsObjectInVisionDistance__C9CAIObjectRC8CVector3f', lambda: 1)
            r.at(LOS, probe)
            explicit = 'IsObjectInLineOfSight__C9CAIObjectRC8CVector3T1fb'
            implicit = 'IsObjectInLineOfSight__9CAIObjectRC8CVector3fbPC9CAITarget'
            self.assertEqual(r.call(explicit, AI, PHYSICS, POINT, 1), 1)
            self.assertEqual(r.call(implicit, AI, POINT, 0, AIM), 1)
            r.wr(AIM, 1, 0, SCRIPT)
            r.wr(SCRIPT + 32, OTHER)
            r.wr(OTHER, TABLE)
            r.slot(TABLE, 40, lambda: OTHER)
            self.assertEqual(r.call(implicit, AI, POINT, 0, AIM), 1)
            self.assertEqual([x[1] for x in r.trace], [1.8, 1.1, 1.8, 2.2, 1, 1])
            self.assertEqual(r.trace[-1], ('probe', 1, SCENE, OTHER))
            r.wr(AI + 1512, 8)
            self.assertEqual(r.call(explicit, AI, PHYSICS, POINT, 1), 0)
            self.assertEqual(len(r.trace), 6)
            return r.trace

        self.check('ai_AIObjectSightProbes', execute)

    def test_soldier_retention_and_script_priority(self):
        def execute(r):
            def setup_target():
                r.wr(r.rr(3), 0, r.rr(4), 0)
                return r.rr(3)

            r.wr(AI + 0x72c, TABLE)
            r.wr(AI + 0xb4, OTHER)
            r.wr(OTHER + 0x72c, TABLE)
            r.wr(SCENE, TABLE)
            r.slot(TABLE, 136, lambda: SCENE)
            r.slot(TABLE, 248, lambda: 123)
            r.slot(TABLE, 128, lambda: 1)
            r.at('GetGlobalListStart__9CAIObject', lambda: OTHER)
            r.at('GetAIStatusVar__C9CAIObject12aistatus_var', lambda: 1 if not r.rr(4) else 0)
            r.at('ScoreTarget__FP9CAIObjectT0', lambda: r.fw(1, 4))
            r.at('IsNonAITarget__C12CAITargeting', lambda: 0)
            r.at('IsValidTargetTeam__9CAIObjectUc', lambda: 1)
            r.at('__9CAITarget', lambda: r.rr(3))
            r.at('__9CAITargetP9CAIObject', setup_target)
            r.at('SetTarget__12CAITargetingP9CAIObject', lambda: r.tracecall('ai', r.rr(4)))
            r.at('SetNonAITarget__12CAITargetingP8BSObject', lambda: r.tracecall('script', r.rr(4)))
            r.at('SetAsNonAITarget__9CAITargetP8BSObject', lambda: r.wr(r.rr(3), 1, 0, r.rr(4)))
            r.at('GetLocation__9CAIObjectP8CVector3', lambda: r.wf(r.rr(4), 0, 0, 0))
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 4, 0, 0))
            r.at('ScoreTargetByDistance__FRC8CVector3T0', lambda: r.fw(1, 4))
            r.at('_M_increment__Q24_STLt10_Rb_global1ZbPQ24_STL18_Rb_tree_node_base', lambda: TREE)
            r.wr(addr('g_registered_targets') + 4, TREE)
            r.wr(TREE + 8, TREE)
            name = 'ChooseTarget__16CAISoldierObjectf'
            self.assertEqual(r.call(name, AI), 123)
            r.wr(TREE + 8, TREE + 64)
            r.wr(TREE + 64 + 20, 1, 3, SCRIPT)
            r.wr(SCRIPT + 8, PARAMS)
            self.assertEqual(r.call(name, AI), 123)
            r.wr(TREE + 64 + 20, 0)
            self.assertEqual(r.call(name, AI), SCRIPT)
            self.assertEqual(r.trace, [('ai', OTHER), ('ai', OTHER), ('script', SCRIPT)])
            return r.trace

        self.check('ai_AISoldierChooseTarget', execute)
