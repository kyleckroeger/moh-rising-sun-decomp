"""Compare GR8E69 and native AI lifetimes on isolated PowerPC storage.

The harness records constructor arguments and destruction order, using
stubs for subordinate objects, script access, registration and deletion.
"""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, FILTER, SCRIPT, BSGO, TABLE, NODE, ACTIVE = [0x10100000 + i * 0x10000 for i in range(7)]
BASE = '__9CAIObjectP8BSObject'
LOG = 'Log__2AIP9CAIObjectPce'
WALK = '__13CAILocomotionP10CAIPhysicsP12CAITargetingP8BSObject'
SPLINE = '__19CAISplinePathModuleP10CAIPhysicsP18CAIAreaPathFindingP13CAILocomotionP8BSObject'
BEHAVIORS = ['26CMountedMachineGunBehavior', '14CSwordBehavior', '15CPistolBehavior',
             '14CRifleBehavior', '19CNullWeaponBehavior', '18CBuddyLeadBehavior',
             '20CBuddyFollowBehavior', '17CScriptedBehavior', '19CCoverpointBehavior',
             '24CGrenadeResponseBehavior', '17CPolemineBehavior']


def initialize(r):
    r.u.mem_write(OBJ, b'\xa5' * 3536)
    r.wr(FILTER + 8, SCRIPT)
    r.wr(SCRIPT + 32, BSGO)
    r.wr(BSGO, TABLE)
    r.slot(TABLE, 40, lambda: NODE)
    trace(r, '__builtin_delete', 1)


def base(r, charge):
    initialize(r)
    for name, count in [
            ('__10CAIPhysics', 1), ('__12CAITargetingP10CAIPhysicsP19CAIObjectParametersP10ISceneNode', 4),
            (WALK, 4), ('__18CAIAreaPathFindingP10CAIPhysicsP13CAILocomotionP8BSObject', 4), (SPLINE, 5),
            ('__15CAIActivityZone', 1), ('__9CAIStatus', 1), ('__19CAIObjectParameters', 1),
            ('__9CAITarget', 1), ('SetTarget__12CAITargetingP9CAIObject', 2),
            ('RemoveFromGlobalList__9CAIObject', 1), ('CleanupAStarPathWalk__18CAIAreaPathFinding', 1)]:
        trace(r, name, count)
    for cls in ('19CAIObjectParameters', '9CAIStatus', '15CAIActivityZone', '22CAISplinePathTraversal',
                '19CAreaSearchNodeList', '10CAIPhysics'):
        trace(r, '_._' + cls, 2)
    r.at(LOG, lambda: r.tracecall('log', r.text(r.rr(4))))
    result = r.call(BASE, OBJ, SCRIPT)
    state = memory(r, OBJ, 1840)
    fields = [r.rd(OBJ + i) for i in (8, 12, 1024, 1156, 1288, 1420, 1772, 1776, 1780, 1784)]
    view = r.rf(OBJ + 1688, 6)
    r.call('_._9CAIObject', OBJ, charge)
    return result, fields, view, state, r.trace, memory(r, OBJ, 1840)


def soldier(r, active):
    initialize(r)
    r.wr(OBJ + 12, SCRIPT)
    trace(r, BASE, 2)
    trace(r, '__7CAISnap', 1)
    trace(r, '__10CAITacticsP10CAIPhysicsP12CAITargetingP9CAIObject', 4)
    trace(r, '__19CAIThreatEvaluationP16CAISoldierObjectP10CAIPhysicsP8BSObject', 4)
    for cls in BEHAVIORS:
        follow = 'Follow' in cls
        trace(r, '__' + cls + ('P15CAIActivityZone' if follow else ''), 2 if follow else 1)
        trace(r, '_._' + cls, 2)
    for name in ('_._7CAISnap', '_._9CAIObject', '__dl__16CAISoldierObjectPv'):
        trace(r, name, 1)
    r.call('__16CAISoldierObjectPv', OBJ, FILTER)
    offsets = (2960, 3032, 3060, 3088, 3116, 3144, 3176, 3248, 3344, 3440, 3488)
    owners = [r.rd(OBJ + offset) for offset in offsets]
    counts = [r.rd(OBJ + offset) for offset in (1024, 1156, 1288, 1420)]
    first = [r.rd(OBJ + 896 + 4 * i) - OBJ for i in range(5)]
    state = memory(r, OBJ, 3536)
    r.wr(OBJ + 888, ACTIVE if active else 0)
    r.wr(ACTIVE + 12, TABLE)
    r.slot(TABLE, 48, lambda: r.tracecall('stop', r.rr(3), r.rr(4)))
    r.slot(TABLE, 56, lambda: r.tracecall('release', r.rr(3)))
    r.call('_._16CAISoldierObject', OBJ, 1)
    return state, owners, counts, first, r.trace, r.rd(OBJ + 888)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC comparisons')
class AILifetimes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, body, *args):
        path = native('ai_' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        expected = body(Run(), *args)
        self.assertEqual(expected, body(Run(path), *args))
        return expected

    def test_base(self):
        for charge in (0, 1):
            result, fields, view, _, calls, _ = self.check('ObjectLifetime', base, charge)
            self.assertEqual(result, OBJ)
            self.assertEqual(fields, [NODE, SCRIPT, 0, 0, 0, 0] + [OBJ + i for i in (1788, 1800, 1812, 1824)])
            self.assertEqual(view, (70, 70, 70, 45, 45, 45))
            self.assertEqual(calls[1][1:], (OBJ + 160, OBJ + 32, OBJ + 1568, NODE))
            self.assertIn((SPLINE, OBJ + 752, OBJ + 32, OBJ + 560, OBJ + 432, SCRIPT), calls)
            self.assertEqual([p[1] for p in calls if p[0] == 'log'], ['Created\n', 'Destroyed\n'])
            self.assertEqual([p[1] - OBJ for p in calls if p[0].startswith('_._')], [1568, 1516, 832, 784, 696, 32])
            self.assertEqual(('__builtin_delete', OBJ) in calls, bool(charge))

    def test_soldier(self):
        for active in (True, False):
            _, owners, counts, first, calls, current = self.check('SoldierLifetime', soldier, active)
            self.assertEqual(owners, [OBJ] * 11)
            self.assertEqual(counts, [4, 5, 7, 10])
            self.assertEqual(first, [3144, 3176, 3248, 3440, 3488])
            self.assertEqual(calls[0], (BASE, OBJ, SCRIPT))
            self.assertEqual(calls[3][1:], (OBJ + 1968, OBJ, OBJ + 32, SCRIPT))
            self.assertEqual([p for p in calls if p[0] in ('stop', 'release')],
                             [('stop', ACTIVE, 1), ('release', ACTIVE)] if active else [])
            order = [p[0][3:] for p in calls if p[0].startswith('_._')]
            self.assertEqual(order, BEHAVIORS[::-1] + ['7CAISnap', '9CAIObject'])
            self.assertEqual(current, 0)

    def test_player_and_tank(self):
        def run(r, cls):
            initialize(r)
            trace(r, BASE, 2)
            trace(r, '_._9CAIObject', 2)
            trace(r, '__dl__13CAITankObjectPv', 1)
            r.call('__' + cls + 'Pv', OBJ, FILTER)
            state = memory(r, OBJ, 1968)
            r.call('_._' + cls, OBJ, 1)
            return state, r.rd(OBJ + 4), r.trace

        for unit, cls in [('Player', '15CAIPlayerObject'), ('Tank', '13CAITankObject')]:
            state, owner, calls = self.check(unit + 'Lifetime', run, cls)
            self.assertEqual(owner, FILTER)
            self.assertEqual(calls[0], (BASE, OBJ, SCRIPT))
            self.assertEqual(calls[1], ('_._9CAIObject', OBJ, int(unit == 'Player')))
            offset = 1852 if unit == 'Player' else 1896
            self.assertEqual(state[offset:offset + 4], bytes(4))

    def test_module_deletion(self):
        def run(r, cls, charge):
            initialize(r)
            trace(r, '_._22CAISplinePathTraversal', 2)
            trace(r, '_._19CAreaSearchNodeList', 2)
            if cls in ('10CAIPhysics', '7CAISnap', '15CAIActivityZone'):
                r.call('__' + cls, OBJ)
            if cls == '15CAIActivityZone':
                r.wr(OBJ + 32, NODE)
            before = memory(r, OBJ, 192)
            r.call('_._' + cls, OBJ, charge)
            return before, r.rd(OBJ), r.trace, memory(r, OBJ, 192)

        for unit, cls in [('ModuleLifetime', '9CAIModule'), ('PhysicsLifetime', '10CAIPhysics'),
                          ('SnapLifetime', '7CAISnap'), ('ActivityZoneLifetime', '15CAIActivityZone'),
                          ('SplineModuleDtor', '19CAISplinePathModule'), ('AreaPathDtor', '18CAIAreaPathFinding'),
                          ('CombatDtors', '10CAITactics'), ('CombatDtors', '19CAIThreatEvaluation'),
                          ('MovementDtors', '12CAITargeting'), ('MovementDtors', '13CAILocomotion')]:
            for charge in (2, 3):
                with self.subTest(cls=cls, charge=charge):
                    before, table, calls, after = self.check(unit, run, cls, charge)
                    self.assertEqual(table, addr('_vt.9CAIModule'))
                    self.assertEqual(('__builtin_delete', OBJ) in calls, charge == 3)
                    if unit == 'SplineModuleDtor':
                        self.assertEqual(calls[0], ('_._22CAISplinePathTraversal', OBJ + 32, 2))
                    if unit == 'AreaPathDtor':
                        self.assertEqual(calls[0], ('_._19CAreaSearchNodeList', OBJ + 136, 2))
                    if unit == 'ActivityZoneLifetime':
                        self.assertEqual(after[32:36], bytes(4))
                    if unit == 'PhysicsLifetime':
                        self.assertEqual(before[16:28], bytes(12))
                        self.assertEqual(before[112:124], bytes(12))

    def test_locomotion(self):
        def run(r, spline):
            initialize(r)
            if spline:
                trace(r, '__22CAISplinePathTraversal', 1)
                trace(r, 'RegisterWalkType__13CAILocomotionP19IAILocomotionMethod', 2)
                r.call(SPLINE, OBJ, FILTER, ACTIVE, NODE, SCRIPT)
            else:
                r.call(WALK, OBJ, FILTER, ACTIVE, SCRIPT)
            return memory(r, OBJ, 128), r.trace

        state, _ = self.check('LocomotionCtor', run, False)
        self.assertEqual(state[72:92], bytes(20))
        _, calls = self.check('SplineModuleCtor', run, True)
        self.assertEqual([p[1:] for p in calls], [(OBJ + 32,), (NODE, OBJ)])

    def test_status(self):
        def run(r, slot, value):
            r.wr(OBJ, 99)
            r.call('SetVarValue__9CAIStatus12aistatus_vari', OBJ, slot, value)
            return r.rd(OBJ), r.rd(OBJ + 4 * slot)

        for slot, value in [(4, 15), (11, 14), (11, 15)]:
            self.assertEqual(self.check('StatusSet', run, slot, value), (0 if (slot, value) == (11, 15) else 99, value))
