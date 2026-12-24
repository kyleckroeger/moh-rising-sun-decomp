"""PowerPC comparisons for bot creation, area coverage, scripts and projectile setup.

The scene, allocation, script and renderer services are isolated stubs. These
checks need Unicorn and a locally built GR8E69 image and do not run the game.
"""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native, trace

VT, OBJ, NODE, SCRIPT, TRIGGER, STATE, PROFILE, RESOURCE, CHARACTER, FIELDS, NAME, AI = [
    0x10100000 + i * 0x40000 for i in range(12)
]


def create_bot(r, team_dm, team):
    # Slot 3 selects character 2, which in turn supplies a different runtime ID.
    r.wr(addr('g_GameSettings'), PROFILE)
    r.u.mem_write(PROFILE + 0x32140 + 3 * 20, b'\x02')
    r.wr(addr('g_NumPlayers'), 4)
    r.wr(addr('g_NumBotsCreated'), 2)
    r.wr(addr('g_bTeamDM'), team_dm)
    r.wr(RESOURCE + 8, RESOURCE + 20)
    r.wr(RESOURCE + 20, RESOURCE + 32)
    r.wr(RESOURCE + 32 + 8 + 2 * 4, 1234)
    r.wr(CHARACTER + 2 * 12 + 8, FIELDS)
    for i in range(13):
        record = FIELDS + 64 + i * 12
        r.wr(FIELDS + i * 4, record)
        if i < 3:
            r.wr(record + 8, [NAME, 47, team][i])
        else:
            r.wf(record + 8, i / 4)
    r.wr(NODE, VT)
    r.wr(NODE + 5540, 9)
    r.cstring(NAME, 'Character')
    r.slot(VT, 240, lambda: r.tracecall('collision', r.rr(4)))
    r.slot(VT, 632, lambda: r.tracecall('position', r.rf(r.rr(4))))
    r.slot(VT, 624, lambda: r.tracecall('yaw', r.fr(1)))
    r.slot(VT, 768, lambda: r.tracecall('script', r.rr(4)))
    r.slot(VT, 512, lambda: AI)
    r.slot(VT, 688, lambda: NAME)
    r.at('DWI_getallocid', lambda: NAME)
    r.at('DWI_setallocid', lambda: r.tracecall('pool', r.text(r.rr(3))))
    trace(r, '__nw__12BSGO_SoldierUi', 1, OBJ)
    trace(r, 'AddObjectToList__FP10BSGO_BasicPP10BSGO_Basic', 2)
    trace(r, 'TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_', 2, RESOURCE)

    def allocate():
        r.tracecall('allocate', r.rr(4), r.rr(5))
        return NODE

    r.at('AllocateObject__18CAnimObjectFactoryUi12EObjectClass', allocate)
    trace(r, 'Add__6CSceneR10ISceneNodeP10ISceneNode', 3)
    trace(r, 'AddObserver__8ISubjectP9IObserver', 2)
    r.at('GetInt__C13TriggerObjectPCc', lambda: 75 if r.text(r.rr(4)) == 'HitPoints' else 0)
    r.at('GetChildScript__C13TriggerObject', lambda: NAME)
    r.at('CreateBSObject__FPCcPP8BSObjectP10BSGO_BasicP13TriggerObjectPPv', lambda: r.wr(r.rr(4), SCRIPT))
    trace(r, 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b', 5)
    trace(r, 'InitAI__10CBotObject', 1)
    trace(r, 'SetCurrentWeapon__14CSoldierObjectiib', 4)
    r.at('SetName__10CBotObjectPCc', lambda: r.tracecall('name', r.text(r.rr(4)), r.rd(NODE + 6684)))
    r.at('DebugMsg__FPCce', lambda: r.tracecall('debug', r.rr(4), r.text(r.rr(5)), r.text(r.rr(6))))
    r.at('SetUpperTranslation__16CAISoldierDoodadRC8CVector3', lambda: r.tracecall('upper', r.rf(r.rr(4))))
    for axis in 'XZ':
        r.at('SetUpper' + axis + 'AngleDifference__16CAISoldierDoodadff',
             lambda axis=axis: r.tracecall(axis, r.fr(1), r.fr(2)))
    trace(r, 'ForceUpdateProximityTriggerStatus__FP10BSGO_Basicb', 2)
    trace(r, 'SetPlayerIndex__10CBotObjectUc', 2)
    go = r.call('CreateBot__FP13TriggerObjectiP24LevelFileContentsStruct_', TRIGGER, 3, CHARACTER)
    return (go, r.rd(go + 248), r.rf(go + 20, 1)[0], r.rd(NODE + 5540),
            r.u.mem_read(AI + 1432, 1)[0], r.rf(NODE + 6876, 11), r.trace)


def bounds(r, points):
    # The list sentinel is embedded in the world. Each rectangle is closed in XY.
    sentinel = STATE + 0x60
    r.wr(addr('g_scene') + 24, STATE)
    r.wr(sentinel, sentinel + 32, sentinel + 16)
    r.wr(sentinel + 16, sentinel, sentinel + 32, NODE)
    r.wr(sentinel + 32, sentinel + 16, sentinel, NODE + 32)
    r.wr(NODE, VT)
    r.wr(NODE + 32, VT)
    r.slot(VT, 144, lambda: r.rr(3))

    def extents():
        x = 0 if r.rr(3) == NODE else 20
        r.tracecall('box', x)
        r.wf(r.rr(4), x, 0, 0)
        r.wf(r.rr(5), x + 10, 10, 10)

    r.slot(VT, 136, extents)
    r.wr(addr('g_pAreaVertices'), FIELDS)
    r.u.mem_write(OBJ + 4, bytes([max(0, len(points) - 1), int(bool(points))]))
    r.wr(OBJ + 8, OBJ + 32)
    for i, (x, y) in enumerate(points):
        r.u.mem_write(OBJ + 32 + 2 * i, struct.pack('>H', 2 * i + 1))
        r.wf(FIELDS + 12 * (2 * i + 1), x, y, 1000)
    r.at('MarkAsOutOfArea__13CAreaPathNode', lambda: r.tracecall('out'))
    r.at('MarkAsInArea__13CAreaPathNode', lambda: r.tracecall('in'))
    r.call('UpdateOutOfArea__13CAreaPathNode', OBJ)
    return r.trace


def move(r, target):
    stack, slots = r.script([SCRIPT, SCRIPT + 256, 55])
    r.wr(SCRIPT + 32, OBJ)
    r.wr(SCRIPT + 256 + 8, TRIGGER)
    r.wr(OBJ, VT)
    r.wr(NODE, VT)
    r.slot(VT, 40, lambda: NODE)
    r.slot(VT, 288, lambda: NODE)
    r.slot(VT, 168, lambda: r.wf(r.rr(4), 4, 5, 6))
    r.at('GetPlayer__C6CScenei', lambda: NODE)
    r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), *target))
    r.at('Distance__C8CVector3RC8CVector3', lambda: r.tracecall('distance', r.rf(r.rr(3)), r.rf(r.rr(4))))
    r.slot(VT, 736, lambda: r.tracecall('translate', r.rf(r.rr(4)), r.rf(r.rr(5)), r.rr(6)))
    r.call('BIFunc_MoveFromObjToObj__FPPiPv', stack, 0)
    return r.rd(stack) - slots, ppc.normalized(r.trace)


def tracer(r):
    # These two file-local globals have namesakes in other units.
    renderer, screen = 0x80330C20, 0x80330C24
    r.wr(addr('_12EAGLInternal.EAGLMalloc'), r.callback(0x80001200, lambda: OBJ))
    r.at('__Q24EAGL12DrawTextured', lambda: r.rr(3))
    trace(r, 'Init__Q24EAGL12DrawTextured', 1)
    r.at('GetState__Q24EAGL12DrawTextured', lambda: STATE)
    for method in ['SetTransparencyMethod__Q24EAGL12GeoPrimStateQ24EAGL18TransparencyMethod',
                   'SetAlphaBlendMode__Q24EAGL12GeoPrimStateQ24EAGL14AlphaBlendMode',
                   'SetDepthTestMethod__Q24EAGL12GeoPrimStateQ24EAGL15DepthTestMethod',
                   'SetAlphaCompareValue__Q24EAGL12GeoPrimStatei',
                   'SetAlphaTestMethod__Q24EAGL12GeoPrimStateQ24EAGL15AlphaTestMethod',
                   'SetZWritesEnable__Q24EAGL21GeoPrimStateExtensionb',
                   'SetClampMode__Q24EAGL3TARQ24EAGL9ClampMode',
                   'SetTexture__Q24EAGL12DrawTexturedPQ24EAGL3TAR',
                   '_._Q24EAGL3TAR', '_._Q24EAGL12DrawTextured']:
        trace(r, method, 2)
    files = iter([0, RESOURCE, RESOURCE])

    def load():
        r.tracecall('load', r.text(r.rr(3)), r.rd(r.rr(4)), r.rr(5))
        return next(files)

    def register():
        r.entries['tracer_exit'] = {'address': r.rr(3)}
        r.tracecall('exit', r.rr(3))
        return 0

    r.wr(RESOURCE + 20, 0x40)
    r.at('TLT_LoadFileNormal__FPCcPii', load)
    r.at('__Q24EAGL3TARPC5SHAPE', lambda: r.tracecall('tar', r.rr(3), r.rr(4)))
    r.at('atexit', register)
    for _ in range(3):
        r.call('InitClass__17CProjectileBulletP7CScreen', NODE)
        r.tracecall('init', r.rd(renderer), r.rd(screen))
        r.call('ShutdownClass__17CProjectileBullet')
        r.tracecall('close', r.rd(renderer), r.rd(screen))
    r.call('tracer_exit')
    return r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC comparisons')
class GameplaySetup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, body, *args):
        if not (native(unit) / 'compiled.elf').is_file():
            self.skipTest('Build ' + unit + ' first')
        expected = body(Run(), *args)
        self.assertEqual(expected, body(Run(native(unit)), *args))
        return expected

    def test_character_selection_and_creation_order(self):
        for team_dm, team in [(False, 1), (True, 2)]:
            go, weak, hp, flag, assigned, skills, calls = self.check('ai_CreateBot', create_bot, team_dm, team)
            self.assertEqual((go, weak, hp, flag, assigned), (OBJ, NODE, 75, team if team_dm else 9, team))
            self.assertEqual(skills, (0.75, 1, 1.25, 1.5, 1.75, 2, 2.25, 2.5, 1, 2.75, 3))
            self.assertIn(('allocate', 1234, 4), calls)
            self.assertIn(('position', (0, 0, 1000)), calls)
            self.assertIn(('collision', 33), calls)
            self.assertIn(('name', 'Character', 2), calls)
            self.assertIn(('debug', 47, 'Character', 'TEAM_ALLIED' if team == 1 else 'TEAM_AXIS'), calls)
            self.assertEqual(calls[-2:], [('SetPlayerIndex__10CBotObjectUc', NODE, 5), ('pool', 'Character')])

    def test_compartment_union_and_early_exit(self):
        self.assertEqual(self.check('ai_AreaPathUpdateBounds', bounds, []), [('in',)])
        self.assertEqual(self.check('ai_AreaPathUpdateBounds', bounds, [(0, 0), (30, 10)]),
                         [('box', 0), ('box', 0), ('box', 20), ('in',)])
        self.assertEqual(self.check('ai_AreaPathUpdateBounds', bounds, [(11, 1), (2, 2)]),
                         [('box', 0), ('box', 20), ('out',)])

    def test_signed_xy_movement_and_stack(self):
        for point, rate, delta in [((3, 5, 20), (-0.1, 0.1, 0), (-1, 0, 0)),
                                   ((6, 2, -1), (0.1, -0.1, 0), (2, -3, 0))]:
            offset, calls = self.check('script_move_from_obj_to_obj', move, point)
            self.assertEqual(offset, 0)
            self.assertEqual(calls, (('distance', point, (4, 5, 6)), ('translate', rate, delta, 55)))

    def test_symmetric_collision_slot(self):
        def entries(r):
            return [r.call('CollisionTableEntry__F7EClsnIdT0', i, j)
                    for i, j in [(0, 0), (4, 2), (2, 4), (44, 44), (-1, 0), (0, -1)]]

        base = addr('g_theCollisionTable')
        self.assertEqual(self.check('geometry_CollisionTableEntry', entries),
                         [base, base + 12, base + 12, base + 1034, 0, 0])

    def test_sound_stub(self):
        name = 'PlaySoundFromTriggerOrObject__FP13TriggerObjectP8BSObjectPviiR8CVector3'
        self.assertEqual(self.check('script_sound_from_trigger_stub',
                                   lambda r: r.call(name, TRIGGER, SCRIPT, STATE, 5, 6, OBJ)), 0xffffffff)

    def test_tracer_lifetime(self):
        calls = self.check('projectile_tracer', tracer)
        self.assertEqual(calls.count(('init', OBJ, NODE)), 3)
        self.assertEqual(calls.count(('close', 0, 0)), 3)
        self.assertEqual(calls.count(('load', 'data\\tracer.gsh', 0, 0)), 3)
        self.assertEqual(calls.count(('tar', 0x80330B20, RESOURCE + 0x40)), 1)
        self.assertEqual(calls.count(('exit', 0x8014D474)), 1)
        self.assertEqual(calls.count(('SetTexture__Q24EAGL12DrawTexturedPQ24EAGL3TAR', OBJ, 0x80330B20)), 2)
        self.assertEqual(calls[-1][0], '_._Q24EAGL3TAR')

    def test_bot_manager_vector_arrays(self):
        def construct(r):
            r.u.mem_write(OBJ, b'\xaa' * 0x1a34)
            self.assertEqual(r.call('__7CBotMan', OBJ), OBJ)
            return bytes(r.u.mem_read(OBJ, 0x1a34))

        expected = bytearray(b'\xaa' * 0x1a34)
        arrays = [(0x80, 8, 80), (0x90, 8, 80), (0xa0, 8, 80), (0x2e0, 32, 48),
                  (0x8e0, 64, 32), (0x10e0, 32, 32), (0x14e0, 32, 32)]
        for base, count, stride in arrays:
            for i in range(count):
                struct.pack_into('>f', expected, base + i * stride + 12, 1)
        self.assertEqual(self.check('ai_BotManCtor', construct), expected)

    def test_threat_slots(self):
        def construct(r):
            r.u.mem_write(OBJ, b'\xaa' * 0x3e0)
            r.at('__9CAIThreat', lambda: r.tracecall('threat', r.rr(3)))
            name = '__19CAIThreatEvaluationP16CAISoldierObjectP10CAIPhysicsP8BSObject'
            self.assertEqual(r.call(name, OBJ, AI, STATE, SCRIPT), OBJ)
            self.assertEqual([r.rd(OBJ + i * 4) for i in range(4)],
                             [addr('_vt.19CAIThreatEvaluation'), AI, STATE, SCRIPT])
            self.assertEqual((r.rd(OBJ + 976), r.rd(OBJ + 980)), (0, 0))
            for i in range(15):
                slot = OBJ + 16 + i * 64
                self.assertEqual((r.rd(slot), r.rd(slot + 60)), (0, 0))
            return r.trace, bytes(r.u.mem_read(OBJ, 0x3e0))

        calls, _ = self.check('ai_AIThreatsCtor', construct)
        self.assertEqual(calls, [('threat', OBJ + 32 + i * 64) for i in range(15)])

    def test_embedded_filter_storage(self):
        def construct(r, filter_type, object_type, obj):
            def placement():
                r.tracecall('placement', r.rr(3), r.rr(4))
                return r.rr(4)

            def build():
                r.tracecall('construct', r.rr(3), r.rr(4))
                return r.rr(3)

            trace(r, '__15CAIFilterObjectP8BSObject', 2, obj)
            r.at('__nw__' + object_type + 'UiPv', placement)
            r.at('__' + object_type + 'Pv', build)
            result = r.call('__' + filter_type + 'P8BSObject', obj, SCRIPT)
            return result, r.rd(obj + 4), r.rd(obj + 16), r.trace

        for unit, filter_type, object_type, size in [
            ('ai_AIFilterHead', '22CAIFilterSoldierObject', '16CAISoldierObject', 3536),
            ('ai_filter_combat', '19CAIFilterTankObject', '13CAITankObject', 1968),
        ]:
            for offset in (0, 4, 8, 12):
                with self.subTest(unit=unit, offset=offset):
                    obj = OBJ + offset
                    expected = (obj + 20 + 15) & ~15
                    result, place, table, calls = self.check(unit, construct, filter_type, object_type, obj)
                    self.assertEqual((result, place, table), (obj, expected, addr('_vt.' + filter_type)))
                    self.assertEqual(calls, [('__15CAIFilterObjectP8BSObject', obj, SCRIPT),
                                             ('placement', size, expected), ('construct', expected, obj)])

    def test_player_filter(self):
        def construct(r):
            def allocate():
                r.tracecall('allocate', r.text(r.rr(3)), r.rr(4), r.rr(5))
                return AI

            trace(r, '__15CAIFilterObjectP8BSObject', 2, OBJ)
            r.at('DWI_alloc', allocate)
            trace(r, '__15CAIPlayerObjectPv', 2, AI)
            result = r.call('__21CAIFilterPlayerObjectP8BSObject', OBJ, SCRIPT)
            return result, r.rd(OBJ + 4), r.rd(OBJ + 16), r.trace

        result, player, table, calls = self.check('ai_AIFilterPlayerCtor', construct)
        self.assertEqual((result, player, table), (OBJ, AI, addr('_vt.21CAIFilterPlayerObject')))
        self.assertEqual(calls, [('__15CAIFilterObjectP8BSObject', OBJ, SCRIPT),
                                 ('allocate', 'source/ai_core/Filter/AIFilter.cpp:1265', 1856, 1024),
                                 ('__15CAIPlayerObjectPv', AI, OBJ)])

    def test_disable_look_at(self):
        def disable(r):
            r.wr(STATE, OBJ + 8)
            r.wr(OBJ + 8, NODE, STATE, OBJ, SCRIPT)
            r.wr(OBJ + 52, 1)
            r.wr(NODE + 4, OBJ + 8)
            name = 'Disable__Q213CPlayerObject12LookAtTarget'
            r.call(name, OBJ)
            r.call(name, OBJ)
            return [r.rd(a) for a in [STATE, NODE + 4, OBJ + 8, OBJ + 12, OBJ + 16, OBJ + 20, OBJ + 52]]

        self.assertEqual(self.check('player_PlayerLookDisable', disable), [NODE, STATE, 0, 0, OBJ, 0, 0])

    def test_node_pair_order(self):
        def compare(r):
            r.wr(OBJ, 0x80010000, 0x20)
            results = []
            for a, b in [(0x7fffffff, 0x40), (0x80010000, 0x20), (0x80010000, 0x21), (0x80020000, 0)]:
                r.wr(NODE, a, b)
                results.append(r.call('CmpNodePairs__FRCQ26CScene9UNodePairT0', OBJ, NODE))
            return results

        self.assertEqual(self.check('scene_SceneComparePairs', compare), [0, 0, 1, 1])
