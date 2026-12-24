"""Compare scene, respawn and weapon work in isolation against GR8E69.

The PowerPC routines run locally with deterministic world, skeleton, graphics
and allocation stubs. No external assets or live graphics device are used.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, OTHER, VT, DATA, MATRIX, WEAPON, PLAYER, VIEW, MESH, VOL, BOX = [
    0x10100000 + i * 0x10000 for i in range(11)
]
GET_PLAYER = 'GetPlayer__C6CScenei'
GET_START = 'GetPosition__C13TriggerObjectR8CVector3'
GET_KEY = 'GetInt__C13TriggerObjectPCc'
CREATE = 'CreateObject__FP13TriggerObjectiiiPv'
DRAW_CONTEXT = 'R12CDrawContext'
ASSIGN = '__as__7CMatrixRC7CMatrix'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class RespawnAndDrawing(unittest.TestCase):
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

    def test_save_point_prefers_matching_id_then_first_valid(self):
        def execute(r):
            base = addr('g_pTriggerObjects')
            r.wr(addr('g_pNumTriggers'), 4)
            r.at('GetNativeBindingType__C13TriggerObject', lambda: int(r.rr(3) != base))
            r.at('GetChildType__C13TriggerObject', lambda: 0x271bd574)
            r.at(GET_KEY, lambda: 7 if r.text(r.rr(4)) == 'SavePointID' else (r.rr(3) - base) // 12)
            r.at(CREATE, lambda: r.tracecall('create', r.rr(3), r.rr(7)))
            r.at('DebugMsg__FPCce', lambda: r.tracecall('missing'))
            for player, save in [(3, 7), (5, 7), (3, 8), (3, 0)]:
                r.call('FindPlayerStartTriggerAndCreatePlayer__FiUi', player, save)
            self.assertEqual(r.trace, [('create', base + 36, 3), ('create', base + 12, 5)]
                             + [('missing',)] * 5)
            return r.trace

        self.check('trigger_PlayerStartCreate', execute)

    def test_maximize_nearest_distance_exclude_previous_and_team(self):
        def execute(r):
            base = addr('g_pTriggerObjects')
            r.wr(addr('g_numPlayerStarts'), 4)
            r.wr(addr('g_playerStartIndices'), 0, 1, 2, 3)
            r.wr(addr('g_bTeamDM'), 1)
            r.wr(addr('g_NumPlayers'), 1)
            r.wr(addr('g_NumBotsCreated'), 1)
            r.wr(addr('g_BotMan') + 64, OTHER)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.at('FindPlayerStarts__Fv', lambda: None)
            r.at(GET_PLAYER, lambda: PLAYER)
            r.at(GET_START, lambda: r.wf(r.rr(4), (r.rr(3) - base) // 12 * 3, 0, 0))
            r.at(GET_KEY, lambda: 2 if r.rr(3) != base + 36 else 1)
            r.at('GetMatrix__C13TriggerObjectR7CMatrix', lambda: r.tracecall('matrix', r.rr(3)))
            r.at('DebugMsg__FPCce', lambda: None)
            r.at('sqrtf', r.sqrt)
            for obj in (OBJ, PLAYER, OTHER):
                r.wr(obj, VT)
            r.slot(VT, 696, lambda: 1)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 9 if r.rr(3) == OTHER else -2, 0, 0))
            r.slot(VT, 568, lambda: r.tracecall('move', r.rr(3)))
            r.wr(OBJ + previous, -1)
            results = []
            for expected in [1, 2]:
                if bot:
                    self.assertEqual(r.call('FindBotRespawn__FP10CBotObjectR7CMatrix', OBJ, MATRIX), 1)
                else:
                    r.call('RestartPlayer__FP13CPlayerObjectbUc', OBJ, 0, 1)
                results.append((r.rd(OBJ + previous), r.rf(addr('g_playerDistances'))))
                self.assertEqual(results[-1], (expected, (2, 5, 3)))
                self.assertIn(('matrix', base + 12 * expected), r.trace)
            r.wr(addr('g_NumPlayers'), 0)
            r.wr(addr('g_NumBotsCreated'), 0)
            if bot:
                self.assertEqual(r.call('FindBotRespawn__FP10CBotObjectR7CMatrix', OBJ, MATRIX), 0)
            else:
                r.at('GetNativeBindingType__C13TriggerObject', lambda: 1)
                r.at('GetChildType__C13TriggerObject', lambda: 0x271bd574)
                r.slot(VT, 0x2c0, lambda: 5)
                r.at(CREATE, lambda: r.tracecall('create', r.rr(3), r.rr(7)))
                r.call('RestartPlayer__FP13CPlayerObjectbUc', OBJ, 1, 1)
                self.assertEqual(r.trace[-1], ('create', base + 24, 5))
            return r.trace, results

        for bot, previous, unit in [(True, 0x1ec0, 'trigger_FindBotRespawn'),
                                    (False, 0x1f10, 'trigger_RestartPlayer')]:
            with self.subTest(unit=unit):
                self.check(unit, execute)

    def test_motion_load_patch_once(self):
        def execute(r):
            def load():
                r.tracecall('load', r.text(r.rr(3)))
                r.wr(r.rr(5), cached)
                return DATA

            def swap():
                address = r.rr(3)
                r.u.mem_write(address, memory(r, address, 4)[::-1])

            r.at('TLT_LoadFromMVDBigFile__FPCcPiPb', load)
            r.at('ChangeEndian__FRi', swap)
            r.at('ChangeEndian__FRf', swap)
            r.at('VMStoreAllPages', lambda: r.tracecall('store'))
            self.assertEqual(r.call('InitMotionData__FPCc', 0), 0)
            self.assertEqual(r.call('InitMotionData__FPCc', OTHER), 0)
            r.cstring(OTHER, r'data/MVD\path.mvd')
            r.wr(DATA, 0, 60, 2, 1)
            r.wf(DATA + 16, 1, 2, 3, 1, 0, 0, 0, 1, 3, 4, -1, 1, 0, 1, 0, 0)
            for offset in range(4, 80, 4):
                if offset not in (28, 60):
                    r.u.mem_write(DATA + offset, memory(r, DATA + offset, 4)[::-1])
            for cached in (0, 1):
                self.assertEqual(r.call('InitMotionData__FPCc', OTHER), DATA)
                self.assertEqual(r.rf(DATA + 48), (4, 6, 2))
                self.assertEqual(r.rf(DATA + 64, 4), (0, 1, 0, 0))
            self.assertEqual(r.trace, [('load', 'path.mvd'), ('store',)] * 2)
            return memory(r, DATA, 80)

        self.check('scene_StaticMotionLoad', execute)

    def test_collision_actor_routing_and_capacity(self):
        def execute(r):
            route = 'AddConstraints__20CClsnConstraintsBaseRC10CCollisionb'
            solve = 'AddConstraints__20CClsnConstraintsBaseRQ23dwit8fast_vec1Z15SClsnConstraintRC10CCollisionb'

            def append():
                r.tracecall('add', r.rr(3), r.rr(5))
                return 1

            r.at(solve, append)
            r.wr(OBJ + 0x34, OTHER, 0, 0, 1)
            r.wr(DATA, WEAPON, PLAYER)
            r.wr(DATA + 16, 0x20000000)
            r.wr(PLAYER, VT)
            r.wr(WEAPON, VT)
            r.slot(VT, 352, lambda: 0)
            r.slot(VT, 368, lambda: PLAYER if r.rr(3) == PLAYER else 0)
            self.assertEqual([r.call(route, OBJ, DATA, flip) for flip in (0, 1, 1)], [1, 1, 0])
            self.assertEqual((r.rd(OTHER), r.rd(OTHER + 4), r.rd(OBJ + 0x3c)), (PLAYER, 2, 1))
            self.assertEqual(r.trace, [('add', OBJ + 4, 0), ('add', OBJ + 28, 1)])
            return r.trace, memory(r, OBJ, 76)

        self.check('geometry_CollectConstraints', execute)

    def test_shoot_enemy_deadline_and_reload(self):
        def execute(r):
            shoot = 'ShootEnemy__10CBotObject'
            r.wr(OBJ + 0x1a10, OTHER)
            r.wf(OBJ + 0x1b00, 0.5)
            r.wr(WEAPON + 0x30c, 1 << 16)
            r.at('GetCurrentWeapon__C14CSoldierObject', lambda: WEAPON)
            r.at('StartReload__10CBotObject', lambda: r.tracecall('reload'))
            r.at('SetLookTarget__10CBotObjectRC8CVector3', lambda: r.tracecall('look', r.rr(4)))
            r.at('BotFireCurrentWeapon__10CBotObject', lambda: r.tracecall('fire'))
            r.at('GetClock__10CBotObject', lambda: r.fw(1, now))
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, r.fr(2)))
            r.at('TeammateInLOF__10CBotObjectb', lambda: blocked)
            r.call(shoot, OBJ)
            r.wr(OBJ + 0x1c78, 1)
            for blocked, now, expected in [(1, 1, 0), (0, 2, 2.75), (0, 2.5, 2.75), (0, 2.75, 0)]:
                r.call(shoot, OBJ)
                self.assertEqual(r.rf(OBJ + 0x1e90, 1), (expected,))
            self.assertEqual(r.trace, [('reload',), ('look', OTHER + 16), ('fire',)] * 3)
            return r.trace

        self.check('ai_BotShootEnemy', execute)

    def test_bind_mesh_reference_counts(self):
        def execute(r):
            bind = 'BindMesh__11CAnimObjectGQ34EALA8Resourcet7Pointer1ZQ34EALA9Character4Mesh'
            r.wr(OBJ + 0xc8, OTHER)
            r.wr(MESH, 3)
            r.wr(OTHER, 2)
            r.wr(DATA, MESH)
            r.call(bind, OBJ, DATA)
            self.assertEqual((r.rd(OBJ + 0xc8), r.rd(MESH), r.rd(OTHER)), (MESH, 3, 1))
            return memory(r, OBJ, 208), r.rd(MESH)

        self.check('scene_AnimObjectBindMesh', execute)

    def test_team_flag_visibility_texture_and_fade(self):
        def execute(r):
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.wr(addr('g_pAlliedIcon'), VT)
            r.wr(addr('g_pJapaneseIcon'), WEAPON)
            r.wr(VT + 4, BOX)
            r.wr(WEAPON + 4, VOL)
            r.wr(DATA, OBJ, MATRIX)
            r.wr(VIEW + 0xd4, OTHER)
            r.wf(OTHER + 0x40, 1)
            r.wf(OTHER + 0x60, 0, 1, 0)
            r.wf(OTHER + 0x80, 0, 0, 0)
            r.at('sqrtf', lambda: r.fw(1, math.sqrt(r.fr(1))))
            r.at('GetSlot__7CMatrixUi', lambda: None)
            for method in ('SetPos', 'SetFront', 'SetRight', 'SetUp', 'PreTranslate'):
                r.at(method + '__7CMatrixRC8CVector3', lambda: None)
            draw = '__Q24EAGL12DrawTextured'
            r.at('SetTexture' + draw + 'PQ24EAGL3TAR', lambda: r.tracecall('texture', r.rr(4)))
            r.at('SetModelMatrix' + draw + 'RC7MATRIX4', lambda: None)
            r.at('Begin' + draw + 'Q24EAGL13PrimitiveType', lambda: r.tracecall('begin', r.rr(4)))
            r.at('AddVertex' + draw + 'RC6COORD3RCQ24EAGL6ColourRC6COORD2',
                 lambda: r.tracecall('vertex', r.rf(r.rr(4)), r.rd(r.rr(5)), r.rf(r.rr(6), 2)))
            r.at('End' + draw, lambda: r.tracecall('end'))
            r.at('InternalFlush' + draw, lambda: r.tracecall('flush'))

            def flag(team, distance, multiplayer=1, ended=0):
                r.wr(addr('g_bInMultiplayerMode'), multiplayer)
                r.wr(addr('g_bMPEndLevel'), ended)
                r.wr(OBJ + 0x15a4, team)
                r.wf(MATRIX + 48, distance, 0, 0)
                start = len(r.trace)
                r.call('DrawTeamFlag__14CSoldierObjectR12CDrawContextPPv', VIEW, DATA)
                return r.trace[start:]

            self.assertEqual(flag(0, 10, multiplayer=0), [])
            self.assertEqual(flag(0, 10, ended=1), [])
            self.assertEqual(flag(-1, 10), [])
            self.assertEqual(flag(1, 1), [])
            for team, distance, texture in [(0, 3, BOX), (1, 10, VOL)]:
                events = flag(team, distance)
                self.assertEqual(events[:2], [('texture', texture), ('begin', 0x98)])
                self.assertEqual(events[6:], [('end',), ('flush',)])
                vertices = events[2:6]
                self.assertEqual([v[0] for v in vertices], ['vertex'] * 4)
                alpha = 255 if distance == 10 else int(distance * 1.428148 * 39.23077 - 58.84616)
                self.assertEqual([v[2] for v in vertices], [0xffffff00 | alpha] * 4)
                self.assertEqual([(v[1][0] > 0, v[1][2] > 0) for v in vertices],
                                 [(False, True), (True, True), (False, False), (True, False)])
            return r.trace

        self.check('scene_SoldierDrawFlag', execute)

    def test_soldier_draw_pose_guard_and_shadow(self):
        def execute(r):
            r.wr(addr('g_cheats') + 44, 0)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.wr(VIEW + 192, MATRIX)
            r.wr(OBJ + 0x10ec, 1, OTHER)
            r.at('ShouldDrawFlag__14CSoldierObject' + DRAW_CONTEXT, lambda: 0)
            r.at('DebugMsg__FPCce', lambda: r.tracecall('stale'))
            r.at('AreFading__18CObjectFadeManager', lambda: 0)
            r.at('Draw__11CAnimObject' + DRAW_CONTEXT, lambda: r.tracecall('pose', r.rd(VIEW + 192)))
            r.at('Draw__16CCharacterShadow' + DRAW_CONTEXT, lambda: r.tracecall('shadow', r.rd(VIEW + 192)))
            for pose in [0, 1]:
                r.wr(OBJ + 0x2d8, pose)
                r.call('Draw__14CSoldierObject' + DRAW_CONTEXT, OBJ, VIEW)
                self.assertEqual(r.rd(OBJ + 0x10ec), 1 - pose)
            self.assertEqual([t[0] for t in r.trace], ['stale', 'pose', 'shadow'])
            self.assertEqual(r.trace[-1][1], MATRIX)
            return r.trace

        self.check('scene_SoldierDraw', execute)

    def test_character_initialization_with_existing_partitions(self):
        def execute(r):
            volumes = iter([VOL, VOL + 512])
            boxes = iter([BOX, BOX + 512])
            r.wr(addr('g_bInMultiplayerMode'), 0)
            r.wr(OBJ + 0x38, VT)
            r.wr(OBJ, VT)
            r.slot(VT, 240, lambda: r.tracecall("id", r.rr(4)))
            for offset in (168, 184, 192, 200):
                r.slot(VT, offset, lambda: r.wf(r.rr(4), 1, 2, 3))
            r.slot(VT, 16, lambda: OBJ + 0x88)
            r.slot(VT, 152, lambda: r.tracecall('radius', r.fr(1)))
            r.at('rand', lambda: 33)
            r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
            r.at('AllocateAnimatedVolume__Fv', lambda: next(volumes))
            r.at('__15CAnimatedVolume', lambda: r.wr(r.rr(3), VT))
            r.at('AllocateBoxVolume__Fv', lambda: next(boxes))
            r.at('CreateWeapon__14CWeaponFactoryiP10ISceneNodei', lambda: WEAPON)
            r.at('FindJoint__CQ34EALA9Character8SkeletonPCc',
                 lambda: {'JO_gun': 7, 'JO_prop': 9}.get(r.text(r.rr(4)), 11))
            r.at('Initialized__CQ44EALA9Character8Skeleton9Partition', lambda: 1)
            for name in ['Init__11CAnimObject', 'SetExpression__14CSoldierObject15EExpressionTypef',
                         'SetMotionType__14CJawController8EJawType', 'SetBlink__14CSoldierObjecti',
                         'SetShadowCaster__16CCharacterShadowP11CAnimObject',
                         'Init__Q34EALA9Character11AimModifierPCQ28EAGLAnim8Skeletonffiii',
                         'AddPoseModifier__Q34EALA9Character13ChoreographerPQ44EALA9Character13Choreographer12PoseModifier',
                         'SetEnabled__Q34EALA9Character11AimModifierb', 'GetSlot__7CMatrixUi']:
                r.at(name, lambda name=name: r.tracecall(name, r.rr(3)))
            for method in ['Right', 'Front', 'Up', 'Pos']:
                r.at('Set' + method + '__7CMatrixRC8CVector3', lambda: None)
            r.call('Init__' + suffix, OBJ)
            self.assertEqual((r.rd(OBJ + 0x1120), r.rd(OBJ + 0x1124)), (7, 9))
            self.assertEqual((r.rd(OBJ + 0x118), r.rd(OBJ + 0x11c)), (BOX + 512, VOL + 512))
            self.assertEqual(sum(t[0].startswith('AddPose') for t in r.trace), modifiers)
            return r.trace, memory(r, OBJ, 0x1620), memory(r, BOX, 256)

        for unit, suffix, modifiers in [('scene_SoldierInit', '14CSoldierObject', 3),
                                        ('player_AnimPlayerInit', '15CAnimatedPlayer', 1)]:
            with self.subTest(unit=unit):
                self.check(unit, execute)
