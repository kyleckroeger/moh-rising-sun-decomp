"""Original and native PowerPC checks for bot combat, AI probes and soldier tracking.

Virtual scene queries, path requests, random values and script dispatch are stubbed.
These checks exercise the game code in isolation with the optional Unicorn fixture.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

BOT, AI, OTHER, FOE, VT, INFO, DATA, GUN, BULLET, PROFILE = [0x10100000 + i * 0x10000 for i in range(10)]
BOT_VT, OTHER_VT, AI_VT = VT, VT + 0x1000, VT + 0x2000
CLOCK = 'GetClock__10CBotObject'
EVENT = 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b'
MOVE = 'SetMoveState__10CBotObject13eBotMoveState'
PATH = 'CalcAStarPath__10CBotObjectRC8CVector3P13CAreaPathNode'
DIRECT = 'DirectPath__FP13CAreaPathNodeR6CLine2'
NETWORK = 'IsPointOnNetwork__13AIPathFindingRC8CVector3'
LOOK = 'SetLookTarget__10CBotObjectRC8CVector3'
LOF = 'TeammateInLOF__10CBotObjectb'
GUN_QUERY = 'GetCurrentWeapon__C14CSoldierObject'
SHOOT = 'Shoot__7CWeapon16EWeaponShootTypeff'
FIRE = 'BotFireWeapon__10CBotObjectiR8CVector3T2'
EMITTER = 'GetBulletEmitterMatrix__14CSoldierObjectR7CMatrix'


def scene(r):
    r.wr(BOT, BOT_VT)
    r.wr(OTHER, OTHER_VT)
    r.wr(FOE + 0x72c, AI_VT)
    r.wr(BOT + 0x15a8, AI)
    r.wr(BOT + 0x1a10, INFO)
    r.wr(INFO + 0x38, FOE)
    r.slot(BOT_VT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
    r.slot(OTHER_VT, 168, lambda: r.wf(r.rr(4), 3, 4, 0))
    r.at(CLOCK, lambda: r.fw(1, 10))
    r.at('sqrtf', r.sqrt)
    r.at(MOVE, lambda: r.tracecall('move', r.rr(4)))
    r.at(PATH, lambda: r.tracecall('path', r.rf(r.rr(4)), r.rr(5)))
    r.at(EVENT, lambda: r.tracecall('event', r.rr(4)))
    r.at('Distance__C8CVector3RC8CVector3',
         lambda: r.fw(1, math.dist(r.rf(r.rr(3)), r.rf(r.rr(4)))))
    r.at('DistanceSquared__C8CVector3RC8CVector3',
         lambda: r.fw(1, sum((x - y) ** 2 for x, y in zip(r.rf(r.rr(3)), r.rf(r.rr(4))))))
    r.at('DistanceSquaredXY__C8CVector3RC8CVector3',
         lambda: r.fw(1, sum((x - y) ** 2 for x, y in zip(r.rf(r.rr(3), 2), r.rf(r.rr(4), 2)))))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class BotCombat(unittest.TestCase):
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

    def test_mounted_gun_tracking(self):
        def execute(r):
            scene(r)
            mmg = addr('g_BotMan') + 96
            visible = case in ('aim', 'friend', 'outside', 'grenade')
            r.wr(mmg, GUN)
            r.wf(mmg + 12, 0, 0, 0.5, 0.5)
            r.wf(mmg + 64, 1, 2, 3)
            r.wr(GUN, OTHER_VT)
            r.wr(DATA + 8, PROFILE)
            r.slot(OTHER_VT, 248, lambda: DATA)
            r.slot(OTHER_VT, 568, lambda: r.tracecall('gun', r.rf(r.rr(4), 16)))
            r.slot(BOT_VT, 184, lambda: r.wf(r.rr(4), 1, 0, 0))
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 2, 3, 5))
            r.wf(BOT + 0x190, 0, 0, 9)
            r.wf(BOT + 0x1cd8, 11 if case == 'wait' else 0)
            r.wf(BOT + 0x1e84, 0.5)
            r.wr(BOT + 0x16d0, int(case == 'shot'))
            r.wf(INFO + 16, 14 if case in ('outside', 'grenade') else 1, 12, 3)
            r.wf(INFO + 32, 0, 0, 0.25)
            r.wf(INFO + 48, 9 if case == 'track' else -1)
            r.wf(INFO + 60, 10)
            r.wf(BOT + 0x16f0, 20, 2, 3)
            r.wf(BOT + 0x1700, 10 if case == 'sound' else 0)
            r.wf(addr('LookToSoundTime'), 1)
            r.wf(addr('g_ftMinAimDist'), 1)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.at('EnemyInView__10CBotObject', lambda: int(visible))
            r.at('SetLastSeenTargetPosition__12CAITargetingRC8CVector3',
                 lambda: r.tracecall('aim', r.rf(r.rr(4))))
            r.at('atan2f', lambda: r.fw(1, math.atan2(r.fr(1), r.fr(2))))
            r.at(LOF, lambda: int(case == 'friend'))
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 1.5))
            r.at('MathFunRandomRealSigned__Fff', lambda: r.fw(1, 0.25))
            for axis in ('X', 'Z'):
                r.at('RotateAbout' + axis + '__8CVector3f',
                     lambda a=axis: r.tracecall(a, r.fr(1)))
                r.at('BuildRot' + axis + '__7CMatrixf',
                     lambda: r.wf(r.rr(3), 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1))
            r.at(LOOK, lambda: r.tracecall('look', r.rf(r.rr(4))))
            r.at('SetPos__7CMatrixRC8CVector3', lambda: r.wf(r.rr(3) + 48, *r.rf(r.rr(4))))
            r.at('WithinGrenadeBlastRadius__10CBotObject', lambda: int(case == 'grenade'))
            r.at('BoredOfWaiting__10CBotObject', lambda: int(case == 'bored'))
            r.at('GetHealthPercent__10CBotObject', lambda: r.fw(1, 10 if case == 'hurt' else 90))
            r.at('ChangeState__10CBotObject9eBotStatePc',
                 lambda: r.tracecall('state', r.rr(4), r.text(r.rr(5)).strip()))
            result = r.call('BS_UseMMG__10CBotObject', BOT)
            self.assertEqual(result, int(reason is None))
            self.assertEqual(r.rd(BOT + 0x1ef0), int(visible and case != 'friend'))
            self.assertEqual(r.rf(BOT + 0x190), (1, 2, 9))
            self.assertEqual(any(event[0] == 'look' for event in r.trace), case != 'wait')
            if reason:
                self.assertIn(('state', 1 if case == 'bored' else 2, reason), r.trace)
            return result, r.trace, memory(r, BOT + 0x1cd8, 4)

        for case, reason in [('aim', None), ('friend', None), ('wait', None), ('track', None),
                             ('outside', 'Enemy outside firecone'), ('sound', 'Enemy outside firecone'),
                             ('grenade', 'Grenade in range!'), ('bored', 'Bored of waiting'),
                             ('shot', 'Shot by out-of-view enemy'), ('hurt', 'Low Health!')]:
            with self.subTest(case=case):
                self.check('ai_BotMountedGun', execute)

    def test_combat_dispatch(self):
        def execute(r):
            scene(r)
            r.wr(BOT + 0x1ce8, mode)
            r.wr(BOT + 0x1cec, peek)
            r.wf(INFO + 16, 8, 0, 0)
            r.wr(INFO, visible)
            r.wf(BOT + 0x1af0, 2.0)
            if case == 'lost':
                r.wr(BOT + 0x1a10, 0)
            if case == 'chase':
                r.wf(BOT + 0x1c5c, 5)
            if case == 'close':
                r.wf(INFO + 16, 1, 0, 0)
            if case == 'crouch':
                r.u.mem_write(BOT + 0x1bd0, b'\x01')
            r.at('WantToRetreat__10CBotObject', lambda: int(case == 'retreat'))
            r.at('WantToStrafe__10CBotObject', lambda: int(case == 'strafe'))
            r.at('ChangeState__10CBotObject9eBotStatePc',
                 lambda: r.tracecall('state', r.rr(4), r.text(r.rr(5))))
            r.at('EnemyInView__10CBotObject', lambda: visible)
            r.at('WithinGrenadeBlastRadius__10CBotObject', lambda: 0)
            r.at('CheckForNearbyPowerups__10CBotObject', lambda: r.tracecall('pickups'))
            r.at('ChaseDecision__10CBotObjectb', lambda: r.tracecall('chase', r.rr(4)) or 1)
            r.at('GetCurrentPathNode__10CBotObject', lambda: DATA)
            r.at('GetIndexByPathNode__13AIPathFindingP13CAreaPathNode', lambda: 3)
            r.at('FindCover2__FiRC8CVector3P10CBotObjectR10sCoverData',
                 lambda: r.tracecall('cover', r.rr(3)) or 1)
            r.at('GetPathNodeByIndex__13AIPathFindingUs', lambda: DATA)
            r.at('StopAStarPathWalk__18CAIAreaPathFinding', lambda: r.tracecall('stop'))
            r.at('IsInUse__8MMG_Info', lambda: int(case == 'busy'))
            r.at('MathFunRandomReal__Fff', lambda: r.tracecall('roll') or r.fw(1, 0.5))
            r.at(LOOK, lambda: r.tracecall('look', r.rf(r.rr(4))))
            for name in ('StrafeEnemy', 'SetStrafeTarget', 'UpdateLookDir', 'UpdateCoverMovement',
                         'FireAtEnemy', 'UpdateThreatDirections', 'ThrowGrenade', 'MoveToPeekPosition'):
                r.at(name + '__10CBotObject', lambda n=name: r.tracecall(n) or 1)
            r.at('CanThrowGrenade__10CBotObject', lambda: int(case == 'close'))
            result = r.call('BS_Combat__10CBotObject', BOT)
            self.assertIn(expected, r.trace)
            self.assertEqual(result, int(case not in ('lost', 'retreat', 'chase', 'busy')))
            if case == 'crouch':
                self.assertNotIn(('roll',), r.trace)
                self.assertEqual(r.rd(BOT + 0x1ce4), 1)
            return result, r.trace, memory(r, BOT + 0x1b70, 0x300)

        for case, mode, peek, visible, expected in [
                ('lost', 0, 0, 0, ('state', 1, 'EnemyDead')),
                ('retreat', 0, 0, 0, ('state', 3, 'Combat Retreat')),
                ('cover', 0, 0, 1, ('cover', 3)),
                ('chase', 1, 0, 0, ('chase', 1)),
                ('crouch', 1, 0, 1, ('UpdateThreatDirections',)),
                ('watch', 2, 0, 1, ('UpdateLookDir',)),
                ('reset', 2, 1, 0, ('stop',)),
                ('move', 2, 2, 0, ('UpdateCoverMovement',)),
                ('peek', 2, 3, 1, ('MoveToPeekPosition',)),
                ('close', 2, 0, 1, ('ThrowGrenade',)),
                ('busy', 6, 0, 1, ('state', 2, 'Target MMG in use')),
                ('free', 6, 0, 1, ('state', 5, 'Using MMG')),
                ('strafe', 8, 0, 1, ('StrafeEnemy',))]:
            with self.subTest(case=case):
                self.check('ai_BotStateCombat', execute)

    def test_cover_samples_and_cooldown(self):
        def execute(r):
            scene(r)
            r.wr(BOT + 0x1bc4, 1)
            r.wf(BOT + 0x1b80, 4, 0, 0)
            r.wf(BOT + 0x1b90, 0, 0, 0)
            r.at('EnemyInView__10CBotObject', lambda: 1)
            r.at('IsPointVisible__10CBotObjectP8CVector3T1', lambda: int(r.rf(r.rr(4))[0] >= 3))
            r.at(NETWORK, lambda: r.tracecall('probe', r.rf(r.rr(3))) or 1)
            for _ in range(2):
                self.assertEqual(r.call('MoveToPeekPosition__10CBotObject', BOT), 1)
            self.assertEqual(r.trace, [('probe', (4, 0, 1)), ('probe', (3, 0, 1)),
                                       ('move', 1), ('path', (3, 0, 0), 0)])
            return r.trace, memory(r, 0x803054f0, 20)

        self.check('ai_BotPeek', execute)

    def test_strafe_switches_to_health_pack(self):
        def execute(r):
            scene(r)
            r.at('WithinGrenadeBlastRadius__10CBotObject', lambda: 0)
            r.at('GetHealthPercent__10CBotObject', lambda: r.fw(1, 40))
            r.at('FindClosestHealthPack__7CBotManP10CBotObjectR8CVector3',
                 lambda: r.wf(r.rr(5), 3, 5, 7) or r.fw(1, 34))
            r.at('IsPointVisible__FRC8CVector3T0', lambda: 1)
            r.call('StrafeEnemy__10CBotObject', BOT)
            self.assertEqual(r.rd(BOT + 0x1ce8), 7)
            self.assertEqual(r.trace, [('path', (3, 5, 7), 0), ('move', 2)])
            return r.trace, memory(r, BOT, 0x2000)

        self.check('ai_BotStrafeEnemy', execute)

    def test_actor_collision_and_pickup(self):
        def execute(r):
            scene(r)
            r.wr(BOT + 0x1b24, 2)
            r.wr(OTHER + 0x44, FOE)
            r.wr(DATA, BOT, OTHER)
            r.wr(addr('g_bTeamDM'), 0)
            r.slot(OTHER_VT, 232, lambda: r.rd(DATA + 8))
            r.slot(OTHER_VT, 480, lambda: 0)
            r.slot(OTHER_VT, 368, lambda: OTHER)
            r.at('HitPickup__10CBotObjectP13CStaticObject', lambda: r.tracecall('pickup', r.rr(4)))
            r.at('OnCollision__14CSoldierObjectRC10CCollision', lambda: r.tracecall('soldier', r.rr(4)))
            r.at('GetEnemyAI__10CBotObjectUi', lambda: FOE if r.rr(4) == 2 else 0)
            r.at('GetpEnemyInfo__10CBotObjectUi', lambda: INFO)
            for kind in (14, 1):
                r.wr(DATA + 8, kind)
                r.call('OnCollision__10CBotObjectRC10CCollision', BOT, DATA)
            self.assertEqual(r.trace, [('pickup', OTHER), ('soldier', DATA)])
            self.assertEqual((r.rd(BOT + 0x1ec4), r.rd(BOT + 0x1ec8)), (3, FOE))
            self.assertEqual(r.rf(INFO + 0x10), (3, 4, 0))
            self.assertEqual(r.rf(INFO + 0x3c, 1), (5,))
            self.assertEqual(r.rf(INFO + 0x48, 1), (2.5,))
            return r.trace, memory(r, BOT, 0x2000), memory(r, INFO, 80)

        self.check('ai_BotCollision', execute)

    def test_bullet_damage_caps_and_shooter_credit(self):
        def execute(r):
            scene(r)
            r.wr(BOT + 0x1a10, 0)
            r.wr(OTHER + 0x15a8, FOE)
            r.wr(BULLET, VT + 0x3000)
            r.slot(VT + 0x3000, 752, lambda: OTHER)
            r.slot(OTHER_VT, 368, lambda: 0)
            r.slot(OTHER_VT, 480, lambda: OTHER)
            r.wr(addr('g_GameSettings'), PROFILE)
            r.u.mem_write(PROFILE + 0x32022, b'\x01')
            r.wr(addr('g_BotMan') + 64, OTHER)
            r.wr(addr('g_bTeamDM'), 0)
            r.wf(addr('s_Damage'), 144)
            r.wf(BOT + 0x1b04, 0.5)
            r.at('HandleBulletCollision__14CSoldierObjectP7CBulletRC10CCollision',
                 lambda: r.tracecall('soldier', r.rr(4), r.rr(5)))
            r.at('GetEnemyAI__10CBotObjectUi', lambda: FOE)
            r.at('GetpEnemyInfo__10CBotObjectUi', lambda: INFO)
            r.at(LOOK, lambda: r.tracecall('look', r.rf(r.rr(4))))
            r.call('HandleBulletCollision__10CBotObjectP7CBulletRC10CCollision', BOT, BULLET, DATA)
            self.assertEqual(r.trace, [('soldier', BULLET, DATA), ('look', (3, 4, 0))])
            self.assertEqual(r.rf(BOT + 0x1e70, 2), (10, 26))
            self.assertEqual(r.rf(INFO + 0x48, 1), (4,))
            self.assertEqual(r.rf(OTHER + 0x1eb0, 1), (1,))
            return r.trace, memory(r, BOT, 0x2000), memory(r, INFO, 80)

        self.check('ai_BotBulletCollision', execute)

    def test_teammate_between_shooter_and_enemy(self):
        def execute(r):
            scene(r)
            r.wr(addr('g_bTeamDM'), 1)
            r.wr(addr('g_BotMan'), AI, FOE)
            r.wr(addr('g_BotMan') + 0x18f4, 2)
            r.slot(BOT_VT, 696, lambda: 1)
            r.u.mem_write(FOE + 0x598, b'\x01')
            r.wf(INFO + 0x10, 20, 0, 0)
            results = []
            for x, y in ((12, 0.25), (21, 0), (12, 1)):
                r.wf(FOE + 0x30, x, y, 0)
                results.append((r.call(LOF, BOT, 0), r.rd(BOT + 0x1e78)))
            self.assertEqual(results, [(1, 1), (0, 0), (0, 0)])
            return results

        self.check('ai_BotTeammateInLOF', execute)

    def test_grenade_throw_gate_and_delay(self):
        def execute(r):
            scene(r)
            r.wf(DATA, 3, 4, 6)
            r.at('TestGrenadeShot__12CAITargetingf', lambda: r.fw(1, 200))
            r.at(LOF, lambda: blocked)
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 1.5))
            r.at('GetGrenade__10CBotObject', lambda: BULLET)
            r.at(GUN_QUERY, lambda: GUN)
            r.at(SHOOT, lambda: r.tracecall('shoot', r.rr(3), r.rr(4), r.fr(1), r.fr(2)))
            r.call('ThrowGrenade__10CBotObjectRC8CVector3', BOT, DATA)
            if blocked:
                self.assertEqual(r.trace, [])
            else:
                self.assertEqual(r.trace, [('shoot', GUN, 1, 0, -1), ('event', 363)])
                self.assertEqual(r.rf(BULLET + 0x330), (3, 4, 6))
                self.assertEqual(r.rd(BOT + 0x1ef4), 1)
                self.assertAlmostEqual(r.rf(BOT + 0x1ef8, 1)[0], 10.4, places=5)
                self.assertEqual(r.rf(BOT + 0x1efc, 1), (255,))
            return r.trace, memory(r, BOT, 0x2000), memory(r, BULLET, 0x350)

        for blocked in (0, 1):
            self.check('ai_BotThrowGrenade', execute)

    def test_emitter_shot_direction_and_burst_pause(self):
        def execute(r):
            scene(r)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.wr(BOT + 0xf24, 1)
            r.wf(DATA, 0, 0, 3)
            r.at(EMITTER, lambda: r.wf(r.rr(4) + 48, 3, 4, 5))
            r.at(SHOOT, lambda: r.tracecall('shoot', r.rr(3), r.rr(4), r.fr(1), r.fr(2)))
            self.assertEqual(r.call(FIRE, BOT, 0, DATA, DATA), 0)
            r.wr(BOT + 0xb84, GUN)
            for deadline in (15, 0):
                r.wf(BOT + 0x1e90, deadline)
                self.assertEqual(r.call(FIRE, BOT, 0, DATA, DATA), 1)
            self.assertEqual(r.trace, [('shoot', GUN, 1, 255, -1)])
            self.assertEqual(r.rf(GUN + 0x330), (0, 0, 1))
            self.assertEqual(r.rf(GUN + 0x340), (3, 4, 5))
            return r.trace, memory(r, GUN, 0x350)

        self.check('ai_BotFireWeapon', execute)

    def test_target_lead_and_crouch(self):
        def execute(r):
            scene(r)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.wr(GUN + 0x300, DATA)
            r.wf(DATA + 8, 5)
            r.wf(INFO + 0x10, 3, 4, 0)
            r.wf(INFO + 0x20, 1, 0, 0)
            r.slot(AI_VT, 136, lambda: OTHER)
            r.slot(AI_VT, 96, lambda: 1)
            r.slot(OTHER_VT, 368, lambda: 0)
            r.at(GUN_QUERY, lambda: GUN)
            r.at('GetWeaponPropertiesByCRC__14CWeaponFactoryiPi', lambda: DATA)
            r.at(EMITTER, lambda: r.wf(r.rr(4) + 48, 2, 1, 0))
            r.at(FIRE, lambda: r.tracecall('aim', r.rf(r.rr(5)), r.rf(r.rr(6))))
            r.call('BotFireCurrentWeapon__10CBotObject', BOT)
            self.assertEqual(r.trace, [('aim', (2, 1, 0), (3, 3, 0.5))])
            return r.trace, memory(r, BOT, 0x2000)

        self.check('ai_BotFireCurrentWeapon', execute)

    def test_grenade_scan_and_avoidance(self):
        def execute(r):
            scene(r)
            r.wr(addr('g_pBulletFactory'), DATA)
            r.wr(DATA + 0xc0, GUN)
            r.wr(GUN + 0xc4, 8)
            r.wr(GUN + 0x1c, BULLET)
            r.wr(BULLET, OTHER_VT)
            r.wr(BULLET + 0xc4, 1)
            r.call('GrenadeCheck__10CBotObject', BOT)
            self.assertEqual(r.rf(BOT + 0x1ca0), (3, 4, 0))
            self.assertEqual(r.rf(BOT + 0x1cb0, 1), (25,))
            self.assertEqual(r.rd(BOT + 0x1cd0), 1)
            r.at('FollowingAStar__10CBotObject', lambda: 0)
            r.at('GetCurrentPathNode__10CBotObject', lambda: AI)
            r.at('ClipLineToBorderEdge__FP13CAreaPathNodeR8CVector3T1PP13CAreaPathNode', lambda: 0)
            r.wf(DATA, 1, 0, 0)
            self.assertEqual(r.call('AvoidGrenade__10CBotObjectR8CVector3', BOT, DATA), 1)
            self.assertLess(r.rf(DATA)[1], 0)
            self.assertAlmostEqual(sum(t * t for t in r.rf(DATA)), 1, places=5)
            self.assertEqual(r.trace, [('move', 2)])
            return r.trace, memory(r, BOT, 0x2000), r.rf(DATA)

        self.check('ai_BotGrenadeAvoidance', execute)

    def test_grenade_side_selection_and_direct_path(self):
        def execute(r):
            scene(r)
            r.wf(BOT + 0x1ca0, 4, 0, 0)
            r.wf(DATA, 1, 0, 0)
            r.at('GetCurrentPathNode__10CBotObject', lambda: AI)
            r.at(DIRECT, lambda: r.tracecall('path', r.rf(r.rr(4), 4)) or int(r.rf(r.rr(4), 4)[3] > 0))
            if unit == 'ai_BotDirectPath':
                self.assertEqual(r.call('DirectPathOK__10CBotObjectRC8CVector3', BOT, DATA), 0)
                self.assertEqual(r.trace, [('path', (0, 0, 1, 0))])
            else:
                r.call('AStarAvoid__10CBotObjectR8CVector3', BOT, DATA)
                self.assertEqual(r.trace, [('path', (0, 0, 4, 5)), ('path', (0, 0, 4, -5))])
                self.assertEqual(r.rd(BOT + 0x1cb8), 1)
            return r.trace, memory(r, BOT, 0x2000)

        for unit in ('ai_BotAStarAvoid', 'ai_BotDirectPath'):
            with self.subTest(unit=unit):
                self.check(unit, execute)

    def test_soldier_translation_and_tracking(self):
        def execute(r):
            scene(r)
            r.wr(AI + 0x72c, BOT_VT)
            r.wr(AI + 0xb4, FOE)
            for i in range(3):
                r.wf(BOT + 0xb20 + 16 * i + i * 4, 1)
            r.wf(BOT + 0xb60, 1, 2, 3)
            r.at('SetPos__7CMatrixRC8CVector3', lambda: r.tracecall('pos', r.rr(3), r.rf(r.rr(4))))
            r.at('AddObserver__8ISubjectP9IObserver', lambda: r.tracecall('watch', r.rr(3), r.rr(4)))
            r.slot(AI_VT, 136, lambda: OTHER)
            r.slot(BOT_VT, 48, lambda: r.tracecall('update', r.rr(3), r.fr(1)))
            r.fw(1, 0.25)
            r.call('UpdateAI__14CSoldierObjectf', BOT)
            self.assertEqual(r.trace, [('pos', BOT + 0xb20, (1, 2, 3)),
                                       ('watch', OTHER, BOT + 0x140), ('update', AI, 0.25)])
            self.assertEqual(r.rd(BOT + 0x154), OTHER)
            return r.trace, memory(r, BOT, 0x2000)

        self.check('scene_SoldierUpdateAI', execute)

    def test_collision_directions_and_height_probes(self):
        def execute(r):
            r.wf(AI + 0x30, 5, 6, 0)
            r.wf(AI + 0x50, 1, 0, 0)
            r.wf(AI + 0x60, 0, 1, 0)
            r.wr(AI + 4, OTHER)
            r.at(NETWORK, lambda: r.tracecall('point', r.rf(r.rr(3))) or 1)
            expected = [(0, 1), (0.707, 0.707), (1, 0), (0.707, -0.707),
                        (0, -1), (-0.707, -0.707), (-1, 0), (-0.707, 0.707)]
            for i, (x, y) in enumerate(expected):
                r.fw(1, 2)
                self.assertEqual(r.call('IsNearbyPositionOnAStarMesh__9CAIObject23ECollisionTestDirectionf', AI, i), 1)
                self.assertAlmostEqual(r.trace[-1][1][0], 5 + 2 * x, places=5)
                self.assertAlmostEqual(r.trace[-1][1][1], 6 + 2 * y, places=5)

            def probe():
                r.tracecall('probe', r.rf(r.rr(3)), r.rf(r.rr(4)), r.rr(5), r.fr(1))
                r.fw(1, -1)

            r.at('GetCollisionDistLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P15CAIFilterObjectf', probe)
            r.fw(1, 3)
            r.call('PerformCollisionTest__9CAIObject23ECollisionTestDirectionfQ29CAIObject19ECollisionTestStyle',
                   AI, 0, 3)
            self.assertEqual(r.fr(1), 0)
            probes = r.trace[8:]
            self.assertEqual([row[3] for row in probes], [OTHER] * 3)
            self.assertEqual([round(row[4], 3) for row in probes], [3, -1, -0.8])
            self.assertEqual([round(row[2][2], 3) for row in probes], [1.2, 0.4, -0.4])
            return r.trace

        self.check('ai_AICollisionTest', execute)

    def test_reachable_checks_raised_segment(self):
        def execute(r):
            r.wr(AI + 8, OTHER)
            r.wf(AI + 0x30, 1, 2, 3)
            r.wf(DATA, 4, 5, 6)
            r.at('CheckCollisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3',
                 lambda: r.tracecall('segment', r.rf(r.rr(3)), r.rf(r.rr(4)), r.rr(5), r.rr(6)) or 0)
            self.assertEqual(r.call('IsObjectReachable__9CAIObjectRC8CVector3', AI, DATA), 1)
            self.assertEqual(r.trace[0][3:], (OTHER, 0))
            self.assertAlmostEqual(r.trace[0][1][2], 3.4, places=5)
            self.assertAlmostEqual(r.trace[0][2][2], 6.4, places=5)
            return r.trace

        self.check('ai_AIReachable', execute)

    def test_threat_score_and_bounds(self):
        def execute(r):
            r.at('GetVarValue__C9CAIStatus12aistatus_var',
                 lambda: r.tracecall('status', r.rr(3), r.rr(4)) or (threat if r.rr(4) == 2 else 0))
            r.at('ComputeStatusExponentialDistance__9CAIObjectP9CAITarget', lambda: distance)
            query = 'ComputeStatusThreatValue__9CAIObjectP9CAITarget'
            self.assertEqual(r.call(query, AI, DATA), 0)
            self.assertEqual(r.trace, [])
            r.wr(DATA + 4, FOE)
            for threat, distance, expected in ((10, 8, 8), (60, 0, 15), (-9, 15, 0)):
                self.assertEqual(r.call(query, AI, DATA), expected)
            self.assertEqual(r.trace, [('status', FOE + 0x5ec, 2), ('status', FOE + 0x5ec, 6)] * 3)
            return r.trace

        self.check('ai_AIThreatValue', execute)

    def test_registered_target_search(self):
        def execute(r):
            header, first, second = DATA, DATA + 0x100, DATA + 0x200
            r.wr(addr('g_registered_targets') + 4, header)
            r.wr(header + 8, first)
            r.wr(first + 28, 0)
            r.wr(second + 28, OTHER)
            r.wr(OTHER + 8, GUN)
            r.wf(AI + 0x698, 55)
            r.wf(AI + 0x6a8, 0.25)
            r.at('_M_increment__Q24_STLt10_Rb_global1ZbPQ24_STL18_Rb_tree_node_base',
                 lambda: second if r.rr(3) == first else header)
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 3, 5, 7))
            r.at('IsObjectInFieldOfView__9CAIObjectRC8CVector3ffbP10ISceneNode',
                 lambda: r.tracecall('vision', r.rf(r.rr(4)), r.fr(1), r.fr(2), r.rr(6)) or visible)
            r.at('SetAsNonAITarget__9CAITargetP8BSObject', lambda: r.tracecall('set', r.rr(3), r.rr(4)))
            self.assertEqual(r.call('SearchNonAITargetsInFieldOfView__9CAIObjectR9CAITarget', AI, INFO), visible)
            expected = [('vision', (3, 5, 7), 55, 0.25, 0)]
            if visible:
                expected.append(('set', INFO, OTHER))
            self.assertEqual(r.trace, expected)
            return r.trace

        for visible in (0, 1):
            self.check('ai_AINonAITargets', execute)

    def test_movement_heading_and_grounded_jump(self):
        def execute(r):
            scene(r)
            r.at('FollowingAStar__10CBotObject', lambda: 0)
            r.at('AvoidGrenade__10CBotObjectR8CVector3', lambda: 0)
            r.at('SetLastSeenTargetPosition__12CAITargetingRC8CVector3',
                 lambda: r.tracecall('aim', r.rf(r.rr(4))))
            r.at('atan2f', lambda: r.fw(1, angle))
            r.at('MakeNoise__FP10ISceneNodeifi', lambda: r.tracecall('noise', r.rr(4), r.rr(5)))
            r.slot(BOT_VT, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.wf(addr('BOT_RUNSPEED'), 3)
            r.wf(addr('BOT_JUMPSPEED'), 4)
            r.wr(BOT + 0x1b28, 2)
            r.wr(BOT + 0x1c70, 1)
            r.wr(BOT + 0x220, 1)
            r.wf(BOT + 0x1b50, 0, 6, 0)
            r.wf(BOT + 0x1b40, 1, 1, 2)
            r.fw(1, 1)
            r.call('CalcMove__10CBotObjectf', BOT)
            self.assertEqual(r.rf(BOT + 0x1a0), (0, 3, 4))
            self.assertEqual(r.rd(BOT + 0x1c40), 1)
            self.assertEqual(r.rd(BOT + 0x1c78), int(angle == 0))
            self.assertAlmostEqual(r.rf(BOT + 0x1d4, 1)[0], expected_rate, places=5)
            self.assertEqual(r.trace[1:], [('event', 360), ('noise', 48, 1), ('event', 132)])
            self.assertAlmostEqual(r.trace[0][1][2], 2.9, places=5)
            return r.trace, memory(r, BOT, 0x2000)

        for angle, expected_rate in ((0, 0), (4, -0.05235988), (-4, 0.05235988)):
            with self.subTest(angle=angle):
                self.check('ai_BotCalcMove', execute)
