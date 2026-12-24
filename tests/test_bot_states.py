"""GR8E69 PowerPC checks for bot state tables, transition order and path replay."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

BOT, VT, AI, ENEMY, DATA = [0x10100000 + i * 0x10000 for i in range(5)]
INIT = 'InitStates__10CBotObject'
CHANGE = 'ChangeState__10CBotObject9eBotStatePc'
STEP = 'ProcessState__10CBotObject'
STATES = ('Dead', 'Goto', 'Combat', 'Retreat', 'Chase', 'UseMMG', 'Camp', 'Recover')


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class BotStates(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, execute):
        path = native('ai_Bot' + unit)
        if not (path / 'compiled.elf').is_file():
            self.skipTest('Build ai_Bot' + unit + ' first')
        self.assertEqual(execute(Run()), execute(Run(path)))

    def test_dispatch_tables(self):
        def execute(r):
            r.u.mem_write(BOT, b'\xa5' * 0x2000)
            r.at(CHANGE, lambda: r.tracecall('change', r.rr(3), r.rr(4), r.text(r.rr(5))))
            r.call(INIT, BOT)
            self.assertEqual(r.trace, [('change', BOT, 0, 'Begin')])
            for i, state in enumerate(STATES):
                for table, prefix in ((0x1610, ''), (0x1650, 'Enter_'), (0x1690, 'Exit_')):
                    slot = BOT + table + 8 * i
                    if table == 0x1690 and state not in ('UseMMG', 'Camp'):
                        self.assertEqual(memory(r, slot, 8), bytes(8))
                    else:
                        self.assertEqual(r.rd(slot), 0xffff)
                        self.assertEqual(r.rd(slot + 4), addr('BS_' + prefix + state + '__10CBotObject'))
            self.assertEqual([r.rd(BOT + n) for n in (0x1c80, 0x1c88, 0x1c90)], [0, 0, 0])
            return r.trace, memory(r, BOT, 0x2000)

        self.check('InitStates', execute)

    def test_change_state(self):
        def execute(r):
            r.wr(BOT + 0x1a18, 2)
            r.wr(BOT + 0x1b24, 5)
            r.cstring(DATA, 'cause')
            r.wr(addr('s_nSCText') + 8, index)
            r.wr(addr('bBotDebugText.6255'), 1)
            r.at('DebugMsg__FPCce', lambda: r.tracecall('debug', r.text(r.rr(5))))
            r.at('sprintf', lambda: r.tracecall('write', r.rr(3), r.text(r.rr(6))))
            r.at('GetClock__10CBotObject', lambda: r.fw(1, 12.5))
            if hooks:
                r.wr(BOT + 0x1690 + 5 * 8, 0xffff, addr('BS_Exit_UseMMG__10CBotObject'))
                r.wr(BOT + 0x1650 + 6 * 8, 0xffff, addr('BS_Enter_Camp__10CBotObject'))
                r.at('BS_Exit_UseMMG__10CBotObject', lambda: r.tracecall('exit', r.rd(r.rr(3) + 0x1b24)))
                r.at('BS_Enter_Camp__10CBotObject', lambda: r.tracecall('enter', r.rd(r.rr(3) + 0x1b24)))
            r.call(CHANGE, BOT, 6, DATA)
            next_index = (index + 1) % 3
            line = addr('szStateChangeText') + 128 * (7 * next_index + 2)
            expected = [('debug', 'cause'), ('write', line, 'cause')]
            if hooks:
                expected += [('exit', 5), ('enter', 6)]
            self.assertEqual(r.trace, expected)
            self.assertEqual(r.rd(addr('s_nSCText') + 8), next_index)
            self.assertEqual(r.rd(BOT + 0x1b24), 6)
            self.assertEqual(r.rf(BOT + 0x1cd4, 1), (12.5,))
            return r.trace, memory(r, BOT, 0x2000)

        for index, hooks in ((0, False), (2, True)):
            self.check('ChangeState', execute)

    def test_process_state(self):
        def execute(r):
            r.wr(BOT, VT)
            r.wr(BOT + 0x15a8, AI)
            r.wr(BOT + 0x1a10, ENEMY)
            r.wr(ENEMY + 56, DATA)
            r.wr(BOT + 0x1a18, 3)
            r.wr(BOT + 0x1b24, 2)
            r.wr(BOT + 0x1610 + 2 * 8, 0xffff, addr('BS_Combat__10CBotObject'))
            r.wr(addr('g_ForceBotTargetLoc'), forced)
            r.wr(addr('g_TargetSet'), target_set)
            r.wr(addr('s_nRepeatLastAStar'), 3 if replay else -1)
            r.wf(addr('g_ftX'), 12, 13, 14)
            r.wf(BOT + 0x1f10, 1, 2, 3, 1, 4, 5, 6, 1)
            r.wr(BOT + 0x1f30, 7, -1)
            r.at('GetAIStatusVar__C9CAIObject12aistatus_var', lambda: 1)
            r.at('BS_Combat__10CBotObject', lambda: r.tracecall('combat'))
            r.at('StealthLook__10CBotObject', lambda: r.tracecall('look'))
            r.at('GetPathNodeByIndex__13AIPathFindingUs', lambda: DATA + 16 * r.rr(3))
            r.at('CalcAStarPath__10CBotObjectRC8CVector3P13CAreaPathNode',
                 lambda: r.tracecall('path', r.rf(r.rr(4)), r.rr(5)))
            r.at('SetMoveState__10CBotObject13eBotMoveState', lambda: r.tracecall('move', r.rr(4)))
            r.at('GetCurrentObjectivePosition__13CAILocomotion', lambda: DATA)
            r.slot(VT, 760, lambda: r.tracecall('target', r.rr(4)))
            r.call(STEP, BOT)
            expected = [] if forced else [('combat',)]
            expected.append(('look',))
            if replay:
                expected.append(('path', (4, 5, 6), 0))
                self.assertEqual(r.rf(AI + 48), (1, 2, 3))
                self.assertEqual(r.rd(AI + 580), DATA + 7 * 16)
                self.assertEqual(r.rd(BOT + 0x1b24), 1)
                self.assertEqual(r.rd(addr('s_nRepeatLastAStar')), 0xffffffff)
            if forced:
                expected += [('move', 1), ('target', DATA)] if target_set else [('path', (12, 13, 14), 0)]
            self.assertEqual(r.trace, expected)
            self.assertEqual(r.rd(BOT + 0x1a10), 0)
            self.assertEqual(r.rd(addr('g_TargetSet')), forced)
            return r.trace, memory(r, BOT, 0x2000), memory(r, AI, 0x300)

        for forced, target_set, replay in ((0, 1, False), (0, 0, True), (1, 0, False), (1, 1, False)):
            with self.subTest(forced=forced, target_set=target_set, replay=replay):
                self.check('ProcessState', execute)

    def test_path_setup_and_replay(self):
        def execute(r):
            r.wr(BOT, VT)
            r.wr(BOT + 0x15a8, AI)
            r.wr(addr('s_bRepeatingLastAStar'), replay)
            r.wf(AI + 672, 7, 8, 9)
            r.wf(DATA, 4, 5, 6)
            r.wr(AI + 492, 3)
            r.at('SetArbitraryWalkMPType__13CAILocomotion14EMovePointType',
                 lambda: r.tracecall('type', r.rr(4)))
            r.at('SetupBotAStarPathWalk__18CAIAreaPathFindingRC8CVector3P13CAreaPathNode', lambda: found)
            r.at('GetCurrentObjectivePosition__13CAILocomotion', lambda: AI + 672)
            r.at('GetCurrentPathNode__10CBotObject', lambda: DATA + 16)
            r.at('GetIndexByPathNode__13AIPathFindingP13CAreaPathNode', lambda: (r.rr(3) - DATA) // 16)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 1, 2, 3))
            r.slot(VT, 760, lambda: r.tracecall('target', r.rf(r.rr(4))))
            result = r.call('CalcAStarPath__10CBotObjectRC8CVector3P13CAreaPathNode', BOT, DATA, node)
            self.assertEqual(result, found)
            self.assertEqual(r.trace, [('type', 3), ('target', (7, 8, 9))])
            self.assertEqual(r.rf(BOT + 0x1b60), (7, 8, 9))
            self.assertEqual(r.rd(AI + 492), 2 if found else 0)
            self.assertEqual(r.rf(AI + 464), (4, 5, 6))
            if replay:
                self.assertEqual(memory(r, BOT + 0x1f10, 44), bytes(44))
            else:
                self.assertEqual(r.rf(BOT + 0x1f10), (1, 2, 3))
                self.assertEqual(r.rf(BOT + 0x1f20), (4, 5, 6))
                self.assertEqual(r.rd(BOT + 0x1f30), 1)
                self.assertEqual(r.rd(BOT + 0x1f34), 2 if node else 0xffffffff)
                self.assertEqual(r.rd(BOT + 0x1f38), int(bool(node)))
            return r.trace, memory(r, BOT, 0x2000), memory(r, AI, 0x300)

        for replay, node, found in ((0, 0, 0), (0, DATA + 32, 1), (1, DATA + 32, 1)):
            self.check('NewObjective', execute)

    def test_new_objective(self):
        def execute(r):
            r.wr(BOT, VT)
            r.wr(BOT + 0x15a8, AI)
            r.wr(BOT + 0x1b2c, 99)
            r.wr(addr('g_bTeamDM'), team)
            r.wr(addr('g_numPlayerStarts'), 1)
            r.wr(addr('g_playerStartIndices'), 2)
            r.slot(VT, 696, lambda: 0)
            r.at('CalcTeamCentre__7CBotMani', lambda: r.wf(r.rr(3), 7, 8, 9, 1))
            r.at('AssistTeammate__10CBotObject', lambda: 1)
            r.at('GetWeapon__C14CSoldierObjecti', lambda: 0)
            r.at('GetGrenade__10CBotObject', lambda: 0)
            r.at('GetBSGO__C15CAIFilterObject', lambda: DATA)
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 0.5))
            r.at('rand', lambda: 1)
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 10, 11, 12))
            r.at('CalcAStarPath__10CBotObjectRC8CVector3P13CAreaPathNode',
                 lambda: r.tracecall('path', r.rf(r.rr(4)), r.rr(5)) or 1)

            def find_weapon():
                r.wf(r.rr(4), 1, 2, 3)
                return weapon

            r.at('FindWeapon__10CBotObjectP8CVector3P7CWeapon', find_weapon)
            r.call('SetNewObjectivePos__10CBotObject', BOT)
            self.assertEqual(r.rd(BOT + 0x1b2c), objective)
            if team:
                self.assertEqual(r.rf(BOT + 0x1e40), (7, 8, 9))
                self.assertEqual(r.trace, [])
            else:
                self.assertEqual(r.trace, [('path', (1, 2, 3) if weapon else (10, 11, 12), 0)])
            return r.trace, memory(r, BOT, 0x2000)

        for team, weapon, objective in ((1, 0, 99), (0, 1, 2), (0, 0, 4)):
            self.check('NewObjective', execute)

    def test_stealth_look(self):
        def execute(r):
            r.wr(BOT, VT)
            r.wr(BOT + 0x15a8, AI)
            r.wr(BOT + 0x1b24, state)
            r.wr(BOT + 0x1c6c, 1)
            r.wf(BOT + 0x1b50, 5, 4, 9)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 2, 4, -3))
            r.at('GetCurrentPathNode__10CBotObject', lambda: DATA)
            r.at('GetIndexByPathNode__13AIPathFindingP13CAreaPathNode', lambda: 7)
            r.at('sqrtf', lambda: r.fw(1, r.fr(1) ** 0.5))

            def look():
                r.tracecall('look', r.rr(3), r.rf(r.rr(4)), r.rf(r.rr(5)))
                r.wf(r.rr(6), 0, 1, 0)
                return 1

            r.at('StealthLook2__FsRC8CVector3T1R8CVector3', look)
            r.at('SetLookTarget__10CBotObjectRC8CVector3', lambda: r.tracecall('target', r.rf(r.rr(4))))
            r.call('StealthLook__10CBotObject', BOT)
            expected = [('look', 7, (1, 0, 0), (2, 4, -3)), ('target', (2, 29, -3))]
            self.assertEqual(r.trace, expected if state in (1, 3, 4) else [])
            return r.trace

        for state in range(8):
            self.check('StealthLook', execute)

    def test_goto_transitions(self):
        def execute(r):
            r.wr(BOT + 0x1b2c, objective)
            r.wr(BOT + 0x1b24, 1)
            r.wr(BOT + 0x1c78, 1)
            r.wr(BOT + 0x1cf4, 10)
            r.wr(BOT + 0x16d0, hit)
            r.wr(addr('s_bRepeatingLastAStar'), replay)
            r.at('SetMoveState__10CBotObject13eBotMoveState', lambda: r.tracecall('move', r.rr(4)))
            r.at('EnemyInView__10CBotObject', lambda: 0)
            r.at('LookAlongPath__10CBotObject', lambda: None)
            r.at('GetClock__10CBotObject', lambda: r.fw(1, 100.0))
            r.at('GoalReached__10CBotObject', lambda: reached)
            r.at(CHANGE, lambda: r.tracecall('change', r.rr(4), r.text(r.rr(5))))
            result = r.call('BS_Goto__10CBotObject', BOT)
            self.assertEqual(result, int(next_state is None))
            self.assertEqual(r.trace[0], ('move', 2))
            changes = [t[1] for t in r.trace if t[0] == 'change']
            self.assertEqual(changes, [] if next_state is None else [next_state])
            self.assertEqual(r.rd(addr('s_bRepeatingLastAStar')), 0 if reached else replay)
            return result, r.trace, memory(r, BOT, 0x2000)

        for objective, reached, hit, replay, next_state in (
            (3, 1, 0, 1, 6), (5, 1, 0, 0, 5), (4, 1, 0, 0, 1),
            (0, 0, 1, 0, 2), (0, 0, 1, 1, None), (0, 0, 0, 0, None),
        ):
            self.check('StateGoto', execute)

    def test_teammate_selection(self):
        def execute(r):
            other = AI
            r.wr(addr('g_NumBotsCreated'), 2)
            r.wr(addr('g_BotMan') + 64, BOT, other)
            r.wr(BOT, VT)
            r.wr(other, VT)
            r.wr(other + 0x1a10, ENEMY)
            r.wr(other + 0x1b24, 2 if assist else 1)
            r.wf(BOT + 0x1aec, 0.5)
            r.wf(ENEMY + 48, 95)
            r.wf(BOT + 0x1b70, 7, 8, 9)
            r.slot(VT, 696, lambda: 1 if same_team or r.rr(3) == BOT else 2)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
            r.at('GetClock__10CBotObject', lambda: r.fw(1, 100.0))
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 0.25))
            r.at('DistanceSquared__C8CVector3RC8CVector3', lambda: r.fw(1, 25.0))
            r.at('DistanceSquaredXY__C8CVector3RC8CVector3', lambda: r.fw(1, 25.0))
            r.at('RetreatForAmmo__10CBotObject', lambda: 0)
            r.at('RetreatForHealth__10CBotObject', lambda: 0)
            r.at('GetCurrentPathNode__10CBotObject', lambda: DATA)
            r.at('GetIndexByPathNode__13AIPathFindingP13CAreaPathNode', lambda: 4)
            r.at('FindCover2__FiRC8CVector3P10CBotObjectR10sCoverData', lambda: 1)
            r.at('GetFollowTeammatePos__10CBotObject', lambda: r.wf(r.rr(3), 4, 5, 6, 1))
            r.at('CalcAStarPath__10CBotObjectRC8CVector3P13CAreaPathNode',
                 lambda: r.tracecall('path', r.rf(r.rr(4))) or 1)
            result = r.call(method + '__10CBotObject', BOT)
            self.assertEqual(result, int(same_team))
            target = (7, 8, 9) if assist else (4, 5, 6)
            self.assertEqual(r.trace, [('path', target)] if same_team else [])
            self.assertEqual(r.rd(BOT + 0x1e38), other if same_team else 0)
            self.assertEqual(r.rd(BOT + 0x1b2c), (7 if assist else 8) if same_team else 0)
            return r.trace, memory(r, BOT, 0x2000)

        for assist in (True, False):
            method = 'AssistTeammate' if assist else 'FollowTeammate'
            for same_team in (True, False):
                with self.subTest(method=method, same_team=same_team):
                    self.check(method, execute)

    def test_cover_movement(self):
        def execute(r):
            r.wr(BOT, VT)
            r.wr(BOT + 0x15a8, AI)
            r.wr(BOT + 0x1a10, ENEMY)
            r.wr(ENEMY, 1)
            r.wr(BOT + 0x1bc4, index)
            r.wr(BOT + 0x1bd4, DATA)
            r.wr(DATA + 4, 1, 1)
            r.wf(BOT + 0x1b80, 1, 0, 0)
            r.wf(BOT + 0x1ba0, 3, 0, 0)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
            r.at('SetMoveState__10CBotObject13eBotMoveState', lambda: r.tracecall('move', r.rr(4)))
            r.at('StopAStarPathWalk__18CAIAreaPathFinding', lambda: r.tracecall('stop'))
            r.at('DistanceSquared__C8CVector3RC8CVector3', lambda: r.fw(1, r.rf(r.rr(4), 1)[0] ** 2))
            r.at('CoverPointHasVisibility__10CBotObjectRC8CVector3', lambda: 0)
            r.at('CalcAStarPath__10CBotObjectRC8CVector3P13CAreaPathNode',
                 lambda: r.tracecall('path', r.rf(r.rr(4))))
            r.call('UpdateCoverMovement__10CBotObject', BOT)
            self.assertEqual(r.rd(BOT + 0x1bc4), expected)
            self.assertEqual(r.rd(BOT + 0x1ce8), 1)
            if index == 2:
                self.assertEqual(r.trace, [])
            else:
                self.assertEqual(r.trace[-1], ('path', (expected, 0, 0)))
            return r.trace, memory(r, BOT, 0x2000)

        for index, expected in enumerate((1, 3, 1, 1, 3)):
            self.check('CoverMovement', execute)

    def test_ai_init(self):
        def execute(r):
            r.wr(BOT + 0x15a8, AI)
            r.wr(addr('g_bUseWeaponSet'), use_set)
            r.at('Init__16CAISoldierDoodadP10CBotObject', lambda: r.tracecall('doodad', r.rr(3), r.rr(4)))
            r.at('InitAI2__14CSoldierObject', lambda: r.tracecall('soldier'))
            r.at('AddWeaponSet__10CBotObject', lambda: r.tracecall('set'))
            r.at('GetStringCRC__FPCc', lambda: r.tracecall('name', r.text(r.rr(3))) or 1)
            r.at('AddWeapon__14CSoldierObjectiii', lambda: r.tracecall('add', r.rr(4), r.rr(6)))
            r.at('GetWeapon__C14CSoldierObjecti', lambda: DATA + 4 * r.rr(4))
            r.at('Init__10CBotWeaponP7CWeaponP13CBotCharacter',
                 lambda: r.tracecall('weapon', r.rr(3), r.rr(4)))
            r.at('Set__6CGraphP10SGraphPairUi', lambda: r.tracecall('graph', r.rr(5)))
            r.at(INIT, lambda: r.tracecall('states'))
            r.at('ClearEvents__10CBotObject', lambda: r.tracecall('events'))
            r.call('InitAI__10CBotObject', BOT)
            self.assertEqual(r.rd(AI + 584), BOT + 0x1d00)
            self.assertEqual(r.rf(BOT + 0x1c50, 2), (-1, -1))
            self.assertEqual(r.trace[:2], [('doodad', BOT + 0x2e0, BOT), ('soldier',)])
            self.assertEqual(r.trace[-3:], [('graph', 21), ('states',), ('events',)])
            self.assertEqual(r.trace[-7:-3], [('weapon', BOT + 6688 + 40 * i, DATA + 4 * i) for i in range(4)])
            if use_set:
                self.assertEqual(r.trace[2], ('set',))
            else:
                self.assertEqual([t[1:] for t in r.trace if t[0] == 'add'], [(0, 99), (1, 120), (3, 32), (2, 20)])
            return r.trace, memory(r, BOT, 0x2000), memory(r, AI, 0x300)

        for use_set in (0, 1):
            self.check('InitAI', execute)

    def test_ai_update_frame_parity(self):
        def execute(r):
            r.wr(addr('g_logicalFrameNum'), frame)
            r.wr(BOT + 0x1a18, 0)
            r.wr(BOT + 0x1a44, 1)
            r.wr(BOT + 0x1c68, 1)
            r.wr(BOT + 0x1c7c, 1)
            r.wr(BOT + 0x1ef0, 1)
            r.wr(addr('g_BotMan') + 96 + 80, DATA)
            r.at('UpdateAI__14CSoldierObjectf', lambda: r.tracecall('base', r.fr(1)))
            r.at('PathUpdate__10CBotObject', lambda: r.tracecall('path'))
            r.at('UpdateEnemyInfo__10CBotObjectf', lambda: r.tracecall('enemies', r.fr(1)))
            r.at('GetClock__10CBotObject', lambda: r.fw(1, 10.0))
            r.at('ChooseWeapon__10CBotObject', lambda: r.tracecall('choose'))
            r.at('GrenadeCheck__10CBotObject', lambda: r.tracecall('grenade'))
            r.at('GetCurrentWeapon__C14CSoldierObject', lambda: DATA)
            r.at('DoneReloading__7CWeapon', lambda: r.tracecall('reloaded'))
            r.at(STEP, lambda: r.tracecall('state'))
            r.at('UpdateTargetting__10CBotObject', lambda: r.tracecall('aim'))
            r.at('CanFireWeapon__10CBotObject', lambda: 1)
            r.at('ShootEnemy__10CBotObject', lambda: r.tracecall('shoot'))
            r.at('FireMMG__14CSoldierObjectP13CStaticObject', lambda: r.tracecall('gun', r.rr(4)))
            r.at('CalcMove__10CBotObjectf', lambda: r.tracecall('move', r.fr(1)))
            r.at('ClearEvents__10CBotObject', lambda: r.tracecall('clear'))
            r.fw(1, 0.5)
            r.call('UpdateAI__10CBotObjectf', BOT)
            expected = [('base', 0.5)]
            if frame:
                expected += [('path',), ('enemies', 1), ('choose',), ('grenade',),
                             ('reloaded',), ('state',), ('aim',), ('shoot',)]
            self.assertEqual(r.trace, expected + [('gun', DATA), ('move', 0.5), ('clear',)])
            self.assertEqual(r.rd(BOT + 0x1ef0), 0)
            self.assertEqual(r.rd(BOT + 0x1c68), 1 - frame)
            return r.trace, memory(r, BOT, 0x2000)

        for frame in (0, 1):
            self.check('UpdateAI', execute)

    def test_path_jump_and_recovery(self):
        def execute(r):
            r.wr(BOT + 0x15a8, AI)
            r.wr(BOT + 0x1b24, 1)
            r.wr(BOT + 0x1f00, 1, 30)
            r.wr(AI + 572, phase, DATA)
            r.wf(DATA, 1, 2, 3, 1, 4, 5, 6, 1)
            r.at('BelowAStarCheck__10CBotObject', lambda: below)
            r.at('DebugMsg__FPCce', lambda: r.tracecall('debug', r.text(r.rr(3))))
            r.at('BSObjectTriggerEvent__FP8BSObjectUsPvT0b',
                 lambda: r.tracecall('event', r.rr(4), r.rf(r.rr(5) + 4, 1)[0]))
            r.at('DistanceSquaredXY__C8CVector3RC8CVector3', lambda: r.fw(1, distance))
            r.at('Jump__10CBotObject', lambda: r.tracecall('jump'))
            r.at(CHANGE, lambda: r.tracecall('change', r.rr(4), r.text(r.rr(5))))
            r.call('PathUpdate__10CBotObject', BOT)
            self.assertEqual(r.rd(AI + 572), expected & 0xffffffff)
            self.assertEqual(r.rd(BOT + 0x1f00), 15)
            self.assertEqual(r.rd(BOT + 0x1f04), 0 if below else 29)
            if below:
                self.assertEqual(r.trace[-1], ('event', 40, 100))
            if expected == -60:
                self.assertEqual(r.rf(AI + 448), (4, 5, 6))
                self.assertEqual(r.trace, [('jump',)])
            if phase == -1:
                self.assertEqual(r.trace, [('change', 1, 'Jump failed!')])
            return r.trace, memory(r, BOT, 0x2000), memory(r, AI, 0x300)

        for phase, distance, below, expected in (
            (0, 0, 1, 0), (1, 0.25, 0, -60), (1, 1, 0, 1),
            (-60, 0, 0, 0), (-9, 1, 0, -8), (-1, 1, 0, 0),
        ):
            with self.subTest(phase=phase, distance=distance):
                self.check('PathUpdate', execute)

    def test_volume_init(self):
        def execute(r):
            def init_soldier():
                r.tracecall('base', r.rr(3))
                # The base call precedes the volume writes. Seed every word
                # so a missing store and a write past the center are visible.
                r.wr(BOT + 0x128, 0)
                r.wr(BOT + 0x1740, 0)
                r.wf(BOT + 0x171c, -1, 2, 3, 4, 5)

            r.at('Init__14CSoldierObject', init_soldier)
            r.call('Init__10CBotObject', BOT)
            self.assertEqual(r.trace, [('base', BOT)])
            self.assertEqual(r.rd(BOT + 0x128), BOT + 0x1710)
            self.assertEqual(r.rd(BOT + 0x1740), BOT)
            self.assertAlmostEqual(r.rf(BOT + 0x171c, 1)[0], 1.2)
            x, y, z, w = r.rf(BOT + 0x1720, 4)
            self.assertEqual((x, y, w), (0, 0, 5))
            self.assertAlmostEqual(z, 0.9)
            return r.trace, memory(r, BOT, 0x2000)

        self.check('Init', execute)

    def test_cover_visibility(self):
        def execute(r):
            r.wf(BOT + 0x1b90, 1, 3, 4)
            r.wf(BOT + 0x1ba0, 3, 6, 5)
            r.wf(DATA, 2, 3, 1)
            r.at('IsPointVisible__10CBotObjectP8CVector3T1',
                 lambda: r.tracecall('line', r.rf(r.rr(4)), r.rf(r.rr(5))) or 1)
            result = r.call('CoverPointHasVisibility__10CBotObjectRC8CVector3', BOT, DATA)
            self.assertEqual(result, 1)
            self.assertEqual(r.trace, [('line', (2, 3, 2), (-1, 5, 3))])
            return result, r.trace

        self.check('CoverVisibility', execute)
