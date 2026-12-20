"""Isolated GR8E69 scene-light and bot routines with stubbed external calls."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, VT, OTHER, RECORD, DATA, BUFFER = [0x10100000 + i * 0x10000 for i in range(6)]


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SceneSetup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(case(Run()), case(Run(path)))

    def test_animated_light(self):
        def run(r):
            r.wr(OBJ, VT)
            r.wr(OBJ + 224, RECORD, (frame << 16) | (reverse << 15) | 0x15)
            r.wr(RECORD + 112, (mode << 24) | 4, DATA)
            r.u.mem_write(DATA, bytes(range(240, 256)))
            r.slot(VT, 8, lambda: r.tracecall('end', r.rr(4)))
            r.fw(1, ticks)
            r.call('BeginUpdate__18CPropertyAnimLightf', OBJ)
            self.assertEqual(r.rd(OBJ + 228), (after << 16) | (back << 15) | 0x15)
            self.assertEqual(r.rf(OBJ + 200, 4), tuple(range(240 + after * 4, 244 + after * 4)))
            self.assertEqual(r.trace, [('end', 0)] if end else [])
            return r.trace, memory(r, OBJ, 232)

        for mode, frame, reverse, ticks, after, back, end in [
            (0, 1, 0, 2.9, 3, 0, False), (0, 3, 0, 1, 3, 0, True),
            (1, 2, 0, 11, 1, 0, False), (2, 3, 0, 1, 2, 1, False),
            (2, 1, 1, 1, 1, 0, False), (2, 0, 0, 6, 1, 0, False),
            (3, 2, 0, 4, 2, 0, False),
        ]:
            with self.subTest(mode=mode, frame=frame, ticks=ticks):
                self.check('lighting_AnimLightUpdate', run)

    def test_light_events(self):
        def run(r):
            r.wr(OBJ, VT)
            r.wr(OTHER, VT)
            r.wr(addr('_7CMatrix.s_ClassInit'), 0)
            r.at('InitClass__7CMatrix', lambda: r.tracecall('init'))
            r.slot(VT, 152, lambda: r.wr(r.rr(4), 77))
            r.slot(VT, 568, lambda: r.tracecall('matrix', r.rr(3), r.rd(r.rr(4))))
            r.slot(VT, 128, lambda: r.tracecall('detach'))
            r.slot(VT, 8, lambda: r.tracecall('mark', r.rr(4)))
            r.call('HandleEvent__6CLightP8ISubject13ESubjectEvent', OBJ, OTHER, event)
            self.assertEqual(r.trace, expected)
            return r.trace

        for event, expected in [(1, [('init',), ('matrix', OBJ, 77)]),
                                (8, [('detach',), ('mark', 3)]), (3, [])]:
            self.check('lighting_HandleEvent', run)

    def test_property_id_visitor(self):
        def run(r):
            r.wr(OBJ + 4, 9, 1)
            r.wr(OTHER, VT)
            r.slot(VT, 416, lambda: OTHER if light else 0)
            r.slot(VT, 712, lambda: prop)
            r.slot(VT, 8, lambda: r.tracecall('mark', r.rr(4)))
            result = r.call('Visit__12CDestroyByIDR10ISceneNode', OBJ, OTHER)
            self.assertEqual((result, r.rd(OBJ + 8)), (found, found))
            self.assertEqual(r.trace, [('mark', 1)] if found else [])
            return result, r.trace

        for light, prop, found in [(False, 9, 0), (True, 2, 0), (True, 9, 1)]:
            self.check('lighting_LightVisitor', run)

    def test_bot_init(self):
        def run(r):
            table = BUFFER + 4096
            r.u.mem_write(OBJ, b'\xa5' * 0x1a40)
            r.wr(addr('g_scene'), OTHER if populated else 0)
            for node, following in ((OTHER, RECORD), (RECORD, DATA), (DATA, 0)):
                r.wr(node, VT)
                r.wr(node + 28, following)
            r.wr(OTHER + 0x1a18, 99)
            r.slot(VT, 480, lambda: OTHER if r.rr(3) == OTHER else 0)
            r.slot(VT, 368, lambda: RECORD if r.rr(3) == RECORD else 0)
            r.slot(VT, 512, lambda: r.rr(3) + 512)
            r.slot(VT, 288, lambda: DATA if r.rr(3) == DATA else 0)
            r.slot(VT, 248, lambda: BUFFER)
            r.wr(BUFFER, BUFFER + 32)
            r.cstring(BUFFER + 40, script)
            r.string_stubs()
            r.at('SetupMMG__7CBotManiP13CStaticObjectP8BSObject',
                 lambda: r.tracecall('gun', r.rr(4), r.rr(5), r.rr(6)))
            r.at('InitBotAttributes__7CBotMan', lambda: r.tracecall('attributes'))

            def entry():
                r.tracecall('collision', r.rr(3), r.rr(4))
                return table + 64 * r.rr(3) + r.rr(4)

            r.at('CollisionTableEntry__F7EClsnIdT0', entry)
            r.call('Init__7CBotMan', OBJ)
            enemies = [OTHER + 512, RECORD + 512] if populated else []
            for i in range(8):
                self.assertEqual(r.rd(OBJ + 4 * i), enemies[i] if i < len(enemies) else 0)
                self.assertEqual(r.rd(OBJ + 64 + 4 * i), OTHER if populated and i == 0 else 0)
                slot = OBJ + 96 + 80 * i
                self.assertEqual([r.rd(slot + n) for n in (0, 4, 8)], [0, 0xa5a5a5a5, 0])
            gun = populated and script == 'Type11'
            if gun:
                self.assertIn(('gun', 0, DATA, BUFFER), r.trace)
            self.assertEqual(r.rd(OTHER + 0x1a18), 0 if populated else 99)
            self.assertEqual(r.rd(OBJ + 0x18f0), int(gun))
            self.assertEqual(r.rd(OBJ + 0x18f4), len(enemies))
            self.assertEqual(r.rd(OBJ + 0x1a2c), 0)
            self.assertEqual(r.trace[-1], ('attributes',))
            self.assertEqual(sum(t[0] == 'collision' for t in r.trace), 98)
            for i in range(7):
                for j in range(7):
                    pair = table + 64 * (31 + 2 * i) + 31 + 2 * j
                    self.assertEqual(memory(r, pair, 2), bytes(2) if i == j else bytes((1, 2)))
            return r.trace, memory(r, OBJ, 0x1a40), memory(r, table, 4096)

        for populated, script in ((False, ''), (True, 'Type11'), (True, 'Other')):
            with self.subTest(populated=populated, script=script):
                self.check('ai_BotManInit', run)

    def test_team_centre(self):
        def run(r):
            r.wr(addr('g_NumBotsCreated'), 1)
            r.wr(addr('g_BotMan') + 64, OBJ)
            r.wr(addr('g_NumPlayers'), 1)
            r.wr(OBJ, VT)
            r.wr(OTHER, VT)
            r.wr(OBJ + 0x1B24, state)
            r.wr(OBJ + 0x1CE8, mode)
            r.wf(OBJ + 0x1B60, 3, 6, 9)
            r.wr(OTHER + 68, DATA)
            r.wf(DATA + 48, 12, 24, 36)
            r.slot(VT, 696, lambda: 1)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
            r.at('GetPlayer__C6CScenei', lambda: OTHER)
            r.call('CalcTeamCentre__7CBotMani', BUFFER, addr('g_BotMan'), team)
            self.assertEqual(r.rf(BUFFER, 4), (*expected, 1.0))
            return memory(r, BUFFER, 16)

        for team, state, mode, expected in [
            (1, 2, 3, (5, 10, 15)), (1, 2, 4, (6, 12, 18)),
            (1, 0, 1, (12, 24, 36)), (0, 2, 3, (0, 0, 0)),
        ]:
            self.check('ai_BotTeamCentre', run)

    def test_camping_targets(self):
        def run(r):
            base = addr('g_pTriggerObjects')
            r.wr(addr('g_pNumTriggers'), len(groups))
            r.cstring(DATA, 'CampingPoint')
            r.cstring(DATA + 40, 'CampingLookAt')
            r.string_stubs()

            def index():
                return (r.rr(3) - base) // 12

            def vision():
                r.tracecall('visibility', r.rf(r.rr(3)), r.rf(r.rr(4)))
                return int(r.rf(r.rr(4))[0] == 3)

            r.at('GetClassName__C13TriggerObject', lambda: DATA if not index() else DATA + 40)
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), index(), 1, 4))
            r.at('GetInt__C13TriggerObjectPCc', lambda: groups[index()] if r.text(r.rr(4)) == 'ID' else 2)
            r.at('GetFloat__C13TriggerObjectPCc', lambda: r.fw(1, 0.25))
            r.at('CheckVisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3', vision)
            r.at('DistanceXY__C8CVector3RC8CVector3', lambda: r.fw(1, r.rf(r.rr(3))[0]))
            r.call('SetupCampingPoints__7CBotMan', OBJ)
            point = OBJ + 0x2E0
            self.assertEqual(r.rd(OBJ + 0x18E0), len(groups) - 1)
            self.assertEqual(r.rd(OBJ + 0x18E4), 1)
            self.assertEqual(memory(r, point + 16, 3), bytes((4, 2, 8)))
            self.assertEqual(memory(r, point + 22, 8), bytes((0, 3, 4, 5, 6, 7, 8, 9)))
            self.assertEqual(r.rf(point + 32, 1), (10,))
            self.assertEqual(r.rf(OBJ + 0x8E0, 4), (1, 1, 4, 0.25))
            self.assertEqual(r.trace, [('visibility', (0, 1, 5), (i, 1, 5)) for i in (3, 4)])
            return r.trace, memory(r, OBJ, 0x18E8)

        groups = [4, 4, 1, 255, 255] + [4] * 7
        self.check('ai_SetupCampingPoints', run)

    def test_duplicate_bot_names(self):
        def run(r):
            r.string_stubs()
            bots = [OBJ + 256 * i for i in range(len(names))]
            for bot, name in zip(bots, names):
                r.wr(bot, VT)
                r.cstring(bot + 4, name)
            r.wr(addr('g_NumBotsCreated'), len(names))
            r.wr(addr('g_pBots'), *bots)
            r.slot(VT, 688, lambda: r.rr(3) + 4)

            def format_name():
                self.assertEqual(r.text(r.rr(4)), '%s%d')
                r.cstring(r.rr(3), r.text(r.rr(5)) + str(r.rr(6)))

            r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
            r.at('strncpy', lambda: r.u.mem_write(r.rr(3), memory(r, r.rr(4), r.rr(5))))
            r.at('sprintf', format_name)
            r.at('SetName__10CBotObjectPCc', lambda: r.cstring(r.rr(3) + 4, r.text(r.rr(4))))
            r.call('FixDuplicateNames__Fv')
            result = [r.text(bot + 4) for bot in bots]
            self.assertEqual(result, ['Red3', 'abcdefghi2', 'Red2', 'Solo', 'Red', 'abcdefghij'])
            return result

        names = ['Red', 'abcdefghij', 'Red', 'Solo', 'Red', 'abcdefghij']
        self.check('ai_FixDuplicateNames', run)

    def test_create_bots(self):
        def run(r):
            r.wr(addr('g_GameSettings'), RECORD)
            r.u.mem_write(RECORD + 0x32022, bytes([count]))
            r.wr(RECORD + 0x32140, 0x80000000)
            r.wr(RECORD + 0x32140 + 2 * 20 + 4, 1)
            r.wr(addr('g_pBotMem'), existing)
            r.at('DWI_getallocid', lambda: DATA)
            r.at('DWI_setallocid', lambda: r.tracecall('tag', r.rr(3) == DATA))
            r.at('GetBotMem__Fv', lambda: r.wr(addr('s_BotMemSize'), 11568))
            r.at('DWI_alloc', lambda: r.tracecall('allocate', r.rr(4), r.rr(5)) or BUFFER)
            r.at('TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_', lambda: OTHER)
            r.at('CreateBot__FP13TriggerObjectiP24LevelFileContentsStruct_',
                 lambda: r.tracecall('create', r.rr(3), r.rr(4), r.rr(5)) or OBJ + r.rr(4))
            trace(r, 'FixDuplicateNames__Fv')
            result = r.call('CreateBots__FP13TriggerObject', OBJ)
            expected = [('tag', False)]
            if not existing:
                expected.append(('allocate', count * 11568, 1024))
            expected.extend(('create', OBJ, i, OTHER) for i in (1, 3)[:count])
            expected.extend([('FixDuplicateNames__Fv',), ('tag', True)])
            self.assertEqual(r.trace, expected)
            self.assertEqual(result, OBJ + 3 if count else 0)
            return r.trace, r.rd(addr('g_pBotMem')), result

        for count, existing in [(2, 0), (2, DATA), (0, DATA)]:
            self.check('ai_CreateBots', run)
