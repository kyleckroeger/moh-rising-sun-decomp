"""Isolated GR8E69 PowerPC comparisons with stubbed script, audio and scene services."""
import math
import unittest
from itertools import product

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

SOLDIER, SCRIPT, GAME, DATA, AI, VT, OTHER_VT, AI_VT, TEXT = [
    0x10100000 + i * 0x10000 for i in range(9)
]
SCENE, LEFT, RIGHT, HITS, BULLET, A, B, C = [0x10200000 + i * 0x10000 for i in range(8)]
CLIENT_VT, WEAPON, PROP, TRIGGER = [0x10300000 + i * 0x10000 for i in range(4)]
FILTER, INPUT, BUFFER = 0x10400000, 0x10410000, 0x10420000
TIMER = 'BSRegisterTimerEvent__FiUsP8BSObjectPv19ETimerReplaceMethod'
COLLIDE = 'PerformCollisionTest__9CAIObject23ECollisionTestDirectionfQ29CAIObject19ECollisionTestStyle'
MESH = 'IsNearbyPositionOnAStarMesh__9CAIObject23ECollisionTestDirectionf'
SERIALIZE = 'SerializeValue__13CGameSettings'


def setup_script(r):
    r.wr(SOLDIER, VT)
    r.slot(VT, 248, lambda: SCRIPT)
    r.wr(SCRIPT + 32, GAME)
    r.wr(GAME, OTHER_VT)
    r.slot(OTHER_VT, 32, lambda: DATA)
    r.wr(SOLDIER + 0x15A8, AI)
    r.wr(AI + 0x72C, AI_VT)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SoldierState(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, run, *args):
        path = native('scene_' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        original = run(Run(), *args)
        self.assertEqual(original, run(Run(path), *args))
        return original

    def test_values(self):
        def run(r):
            setup_script(r)
            r.string_stubs()
            r.slot(AI_VT, 120, lambda: r.fw(1, 3.5))
            r.wr(DATA + 0x64, 2)
            r.wr(DATA + 0xB4, 3)
            r.wf(DATA + 0xB8, -0.75)
            r.wr(SOLDIER + 0x15E8, 1)
            r.wr(SOLDIER + 0x188, 7)
            r.wr(SOLDIER + 0x157C, 1)
            r.wf(SOLDIER + 0x1580, 1.25)
            r.at('fmodf', lambda: r.fw(1, math.fmod(r.fr(1), r.fr(2))))
            r.at('GetTargetGuessPosition__12CAITargetingR8CVector3', lambda: 0)
            values = []
            for name in ('BoltAction', 'Japanese', 'NeedToReload', 'MoveType', 'TurnAngleStored',
                         'TurnAngle', 'TurnAngle', 'Unknown'):
                r.cstring(TEXT, name)
                r.call('GetValue__14CSoldierObjectPCc', SOLDIER, TEXT)
                values.append(r.fr(1))
            return values, r.rd(SOLDIER + 0x157C)

        self.assertEqual(self.check('SoldierValues', run), ([1, 1, 3, 7, -0.75, 1.25, 0, 3.5], 0))

    def test_evasion(self):
        def run(r, name, level, roll, blocked, on_mesh):
            setup_script(r)
            r.string_stubs()
            r.cstring(TEXT, name)
            r.wr(DATA + 0x1C, 1)
            r.wr(DATA + 0x44, level)
            trace(r, 'GetBehaviorCapability__9CAIObject11ECapability', 2, blocked)
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, roll))

            def collide():
                r.tracecall('collision', r.rr(4), r.fr(1), r.rr(5))
                r.fw(1, -1.0)

            r.at(COLLIDE, collide)
            trace(r, MESH, 2, on_mesh)
            r.call('GetValue__14CSoldierObjectPCc', SOLDIER, TEXT)
            return r.fr(1), r.trace

        for name, direction in [('DoDodgeLeft', 6), ('DoDodgeRight', 2)]:
            for level, roll, blocked, on_mesh in [(0, 33, 0, 1), (1, 33, 0, 1), (2, 98, 0, 0),
                                                  (2, 98, 0, 1), (2, 0, 1, 1)]:
                value, calls = self.check('SoldierValues', run, name, level, roll, blocked, on_mesh)
                attempt = not blocked and roll < (33, 66, 99)[level]
                self.assertEqual(value, int(attempt and on_mesh))
                self.assertEqual(('collision', direction, 1.0, 3) in calls, attempt)

    def test_near_miss(self):
        def run(r, kind, team, other):
            r.wr(SOLDIER + 0x120, SCRIPT)
            r.wr(SOLDIER + 0x15A8, AI)
            r.u.mem_write(AI + 0x598, bytes([team]))
            r.wr(BULLET, VT)
            r.slot(VT, 752, lambda: A if kind else 0)
            r.wr(A, OTHER_VT)
            r.wr(A + 0x15A8, B)
            r.u.mem_write(B + 0x598, bytes([other]))
            r.slot(OTHER_VT, 352, lambda: A if kind == 'soldier' else 0)
            r.slot(OTHER_VT, 368, lambda: A if kind == 'player' else 0)
            trace(r, TIMER, 5)
            r.call('LineAlmostCollided__C14CSoldierObjectP7CBullet', SOLDIER, 0 if kind is None else BULLET)
            return r.trace

        for kind, team, other, friendly in [(None, 1, 1, 0), ('', 1, 1, 0), ('soldier', 1, 1, 1),
                                             ('soldier', 1, 2, 0), ('soldier', 0, 2, 0),
                                             ('soldier', 2, 0, 1), ('player', 1, 0, 1), ('player', 2, 0, 0)]:
            calls = self.check('SoldierNearMiss', run, kind, team, other)
            self.assertEqual(calls, [(TIMER, 5, 50, SCRIPT, friendly, 1)])

    def test_save_state(self):
        def run(r, reading, saved, equipped):
            setup_script(r)
            r.wr(SCRIPT + 8, TRIGGER)
            r.wr(SOLDIER + 0x38, CLIENT_VT)
            r.wr(SOLDIER + 0x124, 42)
            r.wf(SOLDIER + 0x1584, 4, 5, 6, 0.75)
            r.wr(SOLDIER + 0xB84, WEAPON if equipped else 0)
            r.wf(DATA, 100)
            r.wr(DATA + 0x28, 17, saved, 41, 2, 0, 6)
            r.u.mem_write(AI + 0x598, b'\x01')
            r.slot(VT, 512, lambda: AI)
            r.slot(VT, 256, lambda: r.tracecall('event', r.rr(4), r.rr(5), r.rr(6)))
            r.slot(CLIENT_VT, 24, lambda: r.wf(r.rr(3), 1, 2, 3))
            r.slot(CLIENT_VT, 32, lambda: r.fw(1, 0.25))
            r.slot(CLIENT_VT, 40, lambda: r.tracecall('position', *r.rf(r.rr(4))))
            r.slot(CLIENT_VT, 48, lambda: r.tracecall('rotation', *r.rf(r.rr(4), 1)))
            r.wr(PROP, AI_VT)
            r.wr(WEAPON, AI_VT)
            r.slot(AI_VT, 216, lambda: int(r.rr(3) == WEAPON))
            r.slot(AI_VT, 224, lambda: r.tracecall('draw', r.rr(3), r.rr(4)))
            r.at('GetAttachedObjectAt__14CSoldierObjectPc', lambda: PROP if equipped else 0)
            r.at('SerializingIn__C13CGameSettings', lambda: reading)
            r.at('GetInt__C13TriggerObjectPCc', lambda: 1)
            r.at('IsBehaviorEnabled__9CAIObject13EBehaviorType', lambda: r.rr(4) % 2)
            for verb in ('Enable', 'Disable'):
                r.at(verb + 'Behavior__9CAIObject13EBehaviorType',
                     lambda verb=verb: r.tracecall(verb, r.rr(4)))

            def integer():
                word, width = r.rr(4), r.rr(5)
                r.tracecall('int', r.rd(word), width)
                if reading and width == 3:
                    r.wr(word, 2)

            def scalar():
                word = r.rr(4)
                value, = r.rf(word, 1)
                r.tracecall('float', value)
                if reading:
                    r.wf(word, value + 1)

            r.at(SERIALIZE + 'RiUi', integer)
            r.at(SERIALIZE + 'RUiUi', integer)
            r.at(SERIALIZE + 'Rb', lambda: r.tracecall('bool', r.rd(r.rr(4))))
            r.at(SERIALIZE + 'Rf', scalar)
            r.call('SerializeSaveData__14CSoldierObject', SOLDIER)
            return (r.trace, r.rd(DATA + 0x38), memory(r, AI + 0x598, 1),
                    r.rf(SOLDIER + 0x1584, 4), memory(r, DATA, 64))

        for reading, saved, equipped in product((0, 1), repeat=3):
            calls, restored, team, pose, _ = self.check('SoldierSave', run, reading, saved, equipped)
            self.assertEqual(restored, reading)
            self.assertEqual(team, bytes([1 + reading]))
            self.assertEqual(('event', 377, 2, 0) in calls, bool(reading))
            self.assertEqual(('draw', WEAPON, 1) in calls, reading and equipped)
            self.assertEqual(('draw', PROP, 0) in calls, reading and equipped)
            self.assertEqual([c for c in calls if c[0] in ('Enable', 'Disable')],
                             [('Enable' if i % 2 else 'Disable', i) for i in range(1, 11)])
            if saved:
                self.assertEqual(pose, tuple(v + reading for v in (4, 5, 6, 0.75)))
                self.assertEqual(('position', *pose[:3]) in calls, reading)
            else:
                self.assertIn(('position', 1 + reading, 2 + reading, 3 + reading), calls)

    def test_lip_sync(self):
        def run(r, slot, present, returned, samples):
            r.wr(FILTER + 0x1C, slot)
            if present:
                r.wr(addr('g_lipSyncSoldier') + 24 * slot + 20, SOLDIER)
            r.wf(SOLDIER + 0x159C, 2048 * samples, samples)
            r.wf(BUFFER, -1024, 3072)

            def update():
                r.tracecall('input', *(r.rr(i) for i in range(3, 8)))
                return returned

            if returned is not None:
                r.wr(FILTER + 8, INPUT)
                r.u.mem_write(FILTER + 0x1A, b'\x03')
                r.wr(INPUT, r.callback(0x80008000, update))
            r.at('SetLipsynchBlendWeight__14CSoldierObjectf', lambda: r.tracecall('blend', r.fr(1)))
            result = r.call('LipSyncFilterUpdate__14CSoldierObjectPviT1T1i', FILTER, 2, DATA, BUFFER, 9)
            return (result, r.trace, r.rf(SOLDIER + 0x159C, 2), r.rf(addr('g_MaxLipSyncSample'), 1),
                    r.rf(addr('g_MaxLipSyncAvg'), 1))

        for slot, present, returned, samples in [(32, False, 2, 0), (1, False, 2, 0), (0, True, None, 1),
                                                 (31, True, 0, 2), (31, True, 1, 2938)]:
            result, calls, state, peak, avg = self.check('SoldierLipSyncFilter', run, slot, present, returned, samples)
            self.assertEqual(result, 0 if returned == 0 else 2)
            if present and returned is not None:
                self.assertEqual(calls[0], ('input', INPUT, 2, DATA, BUFFER, 3))
            if not present:
                self.assertEqual(calls, [])
            elif returned == 0:
                self.assertEqual(calls[-1], ('blend', 0))
                self.assertEqual(state, (4096, 2))
            elif samples == 2938:
                self.assertEqual(calls[-1], ('blend', 0.09375))
                self.assertEqual((state, peak, avg), ((0, 0), (3072,), (2048,)))
            else:
                self.assertEqual(state, (6144, 3))

    @staticmethod
    def collision_pass(r, fast, pairs, statuses):
        def node(ptr):
            table = ptr + 0x1000
            r.wr(ptr, table)
            r.slot(table, 448, lambda: ptr if ptr == BULLET else 0)
            r.slot(table, 368, lambda: ptr if ptr == B else 0)
            r.slot(table, 336, lambda: ptr if ptr == C else 0)

        for ptr in (BULLET, A, B, C):
            node(ptr)
        r.wf(BULLET + 0xB4, 1)
        for offset, base, rows in [(256, LEFT, pairs[0]), (280, RIGHT, pairs[1])]:
            r.wr(SCENE + offset, base, 0, len(rows))
            for i, (first, second, order) in enumerate(rows):
                r.wr(base + i * 16, first, second, order << 24, 0)
        r.wr(SCENE + 304, 1, 8, HITS)
        trace(r, 'SweepAllExtents__6CScene')
        trace(r, '_._10CCollision')

        def copy():
            r.u.mem_write(r.rr(3), memory(r, r.rr(4), 36))
            return r.rr(3)

        def test():
            ptr = r.rr(3)
            i, j = r.rd(ptr), r.rd(ptr + 4)
            r.tracecall('test', i, j, r.rf(ptr + 8, 1)[0], (r.rd(ptr + 16) >> 28) & 3)
            status, depth = statuses[i, j]
            r.wf(ptr + 12, depth)
            return status

        r.at('__10CCollision', lambda: r.u.mem_write(r.rr(3), bytes(36)))
        r.at('__10CCollisionRC10CCollision', copy)
        r.at('__as__10CCollisionRC10CCollision', copy)
        r.at('Test__10CCollision', test)
        trace(r, 'DisablePassThru__10CCDBObjectb', 1)
        r.fw(1, 0.125)
        name = 'DetectFastCollisions' if fast else 'DetectSlowCollisions'
        result = r.call(name + '__6CScenef', SCENE)
        count = r.rd(SCENE + 304)
        hits = [(r.rd(p), r.rd(p + 4), r.rf(p + 12, 1)[0]) for p in range(HITS, HITS + 36 * count, 36)]
        return result, hits, r.rf(BULLET + 0xB4, 1)[0], r.trace

    def test_fast_collisions(self):
        rows = [(BULLET, A, -1), (BULLET, B, 2), (BULLET, C, 3), (A, B, 1)]
        statuses = {(BULLET, A): (2, 0.5), (BULLET, B): (2, 0.25), (BULLET, C): (2, 0.75)}
        result, hits, depth, calls = self.check('SceneDetectCollisions', self.collision_pass, True,
                                                 (rows, rows), statuses)
        self.assertEqual((result, hits, depth), (1, [(BULLET, B, 0.25)], 0.25))
        self.assertEqual([c[-1] for c in calls if c[0] == 'test'], [0, 1, 2])
        rows = [(A, BULLET, 0)]
        for status in (1, 2):
            result, hits, depth, _ = self.check('SceneDetectCollisions', self.collision_pass, True,
                                                 (rows, rows), {(A, BULLET): (status, 1.0)})
            self.assertEqual((result, hits, depth), (0, [], 1.0))

    def test_slow_collisions(self):
        left = [(BULLET, A, 0), (A, BULLET, 1), (A, B, 1), (A, C, 4)]
        right = [left[0], left[2], left[3]]
        statuses = {(A, B): (1, 0.5), (A, C): (2, 0.25)}
        result, hits, depth, calls = self.check('SceneDetectCollisions', self.collision_pass, False,
                                                 (left, right), statuses)
        self.assertEqual((result, hits, depth), (1, [(A, C, 0.25)], 1))
        self.assertEqual([c for c in calls if c[0] == 'test'],
                         [('test', A, B, 0.125, 0), ('test', A, C, 0.125, 3)])
        self.assertEqual([c[1] for c in calls if c[0].startswith('DisablePassThru')], [1, 0, 1, 0])
        for pairs in (([], right), (left, [])):
            result, hits, _, _ = self.check('SceneDetectCollisions', self.collision_pass, False, pairs, {})
            self.assertEqual((result, hits), (0, []))


if __name__ == '__main__':
    unittest.main()
