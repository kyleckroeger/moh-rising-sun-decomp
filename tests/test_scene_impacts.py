"""Original/native PowerPC fixtures for object motion, impacts and bullet effects.

Scene traversal, resources, AI, scripts, sound and the particle manager have
deterministic stand-ins. These comparisons exercise the local callbacks only.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, PLAYER, OTHER, WORLD, SRC, DST, VT, DATA, INFO, CONTACT, TRI, EFFECT = [
    0x10100000 + 0x10000 * i for i in range(12)
]
EVENT = 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b'
CREATE = 'Create__10CPSManagerUib15eParticleSystem'
IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SceneImpacts(unittest.TestCase):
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

    def test_path_heading_wrap_and_pending_consumption(self):
        def execute(r):
            r.at('atan2f', lambda: r.fw(1, math.atan2(r.fr(1), r.fr(2))))
            r.wf(DATA, 0.125)
            r.wf(OBJ + 256, 1, 2, 3)
            turns = []
            for mode, yaw, expected in [(None, 6, 2*math.pi - 6), (0, 2, -math.pi/4),
                                        (1, 2, math.pi/4), (2, 0, -math.pi/4), (3, 0, math.pi/4)]:
                r.wr(OBJ + 656, 1)
                r.wf(OBJ + 304, 1, 4, 7)
                r.wf(OBJ + 344, yaw)
                r.wr(OBJ + 392, mode or 0)
                method = 'Pathing' if mode is None else 'PathingFacing'
                r.call(method + '_cb__11CAnimObjectRCf', OBJ, DATA)
                self.assertEqual(r.rd(OBJ + 656), 0)
                self.assertEqual(r.rf(OBJ + 304), (0, 2, 4))
                turns.append(r.rf(OBJ + 468, 1)[0])
                self.assertAlmostEqual(turns[-1], expected, places=5)
            r.wr(OBJ + 556, 1)
            r.wr(OBJ + 656, 1)
            r.call('Pathing_cb__11CAnimObjectRCf', OBJ, DATA)
            self.assertEqual(r.rd(OBJ + 656), 0)
            self.assertEqual(r.rf(OBJ + 304), (0, 2, 4))
            return turns

        self.check('scene_AnimObjectPathing', execute)

    def test_movement_time_signed_axes_and_zero(self):
        def execute(r):
            times = []
            for v, d in [((2, 3, 4), (8, 6, 16)), ((0, 0, 0), (4, 6, 5)),
                         ((-2, 0, 0), (4, 6, 0)), ((1, 1, 1), (2, 0, -3))]:
                r.wf(DATA, *v)
                r.wf(INFO, *d)
                r.call('CalculateMovementTime__13CStaticObjectRC8CVector3T1', OBJ, DATA, INFO)
                times.append(r.fr(1))
            self.assertEqual(times, [2, 0, -2, -3])
            return times

        self.check('scene_StaticObjectMovementTime', execute)

    def test_script_rotation_axes_and_saved_position(self):
        def execute(r):
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.at('BuildRotX__7CMatrixf', lambda: r.tracecall('x', r.fr(1)))
            r.at('BuildRot__7CMatrixRC8CVector3f', lambda: r.tracecall('turn', r.rf(r.rr(4)), r.fr(1)))
            r.at('Multiply__7CMatrixRC7CMatrixT1', lambda: None)
            r.at('SetFromMatrix__11CQuaternionRC7CMatrix', lambda: None)
            r.wf(DATA, 1, -2, 3)
            r.wf(INFO, 3, -4, 15)
            r.wf(OBJ + 128, 11, 22, 33)
            r.call('RotateFromScript__13CStaticObjectRC8CVector3T112EBSEventEnum', OBJ, DATA, INFO, 42)
            self.assertEqual(r.trace, [('x', -1), ('turn', (0, 1, 0), -2), ('turn', (0, 0, 1), 3)])
            self.assertEqual(r.rd(OBJ + 504), 42)
            self.assertEqual(r.rf(OBJ + 492, 1), (2,))
            self.assertEqual(r.rf(OBJ + 416), (11, 22, 33))
            return memory(r, OBJ + 416, 128)

        self.check('scene_StaticObjectRotate', execute)

    def test_static_contact_rollback_and_wall_events(self):
        def execute(r):
            r.at('AttemptCollisionDamage__13CStaticObjectRC10CCollision', lambda: r.tracecall('damage'))
            r.at(EVENT, lambda: r.tracecall(r.rr(4), r.rr(5), r.rr(7)))
            r.wr(OTHER, VT)
            r.slot(VT, 288, lambda: OTHER)
            r.slot(VT, 448, lambda: 0)
            r.wr(DATA, OBJ, OTHER)
            r.wr(DATA + 28, CONTACT)
            r.wr(CONTACT + 44, CONTACT + 48)
            r.wf(CONTACT + 8, -0.25)
            r.wf(CONTACT + 56, 0.9)
            r.wr(OBJ + 300, 2)
            r.wf(OBJ + 416, 3, 5, 7)
            r.wf(OBJ + 432, 0, 0, 0, 1)
            r.wf(OBJ + 512, 2, 3, 4)
            r.call('OnCollision__13CStaticObjectRC10CCollision', OBJ, DATA)
            self.assertEqual(r.trace, [('damage',), (171, DATA, 1), (142, DATA, 1)])
            self.assertEqual(r.rf(OBJ + 128), (3, 5, 7))
            self.assertEqual(r.rf(OBJ + 512), (0, 0, 0))
            self.assertEqual(r.rf(OBJ + 464, 4), (0, 0, 0, 1))
            return memory(r, OBJ, 568)

        self.check('scene_StaticObjectOnCollision', execute)

    def test_hierarchy_short_long_and_missing_motion(self):
        def execute(r):
            r.at('sqrtf', r.sqrt)
            name = 'ModifyMotionData__11CHierObjectP10MotionData'
            r.wf(OBJ + 648, 3)
            for frames, last in [(4, 3), (15, 9)]:
                r.wr(DATA, 0, 2, frames, 1)
                r.wf(DATA + 16 + last*32, 3, 4, 0)
                r.call(name, OBJ, DATA)
                self.assertEqual(r.rd(OBJ + 656), DATA + 16)
                self.assertAlmostEqual(r.rf(OBJ + 612, 1)[0], 100 / (last + 1), places=5)
            r.call(name, OBJ, 0)
            self.assertEqual((r.rd(OBJ + 656), r.rd(OBJ + 604), r.rd(OBJ + 612)), (0, 0, 0))
            return memory(r, OBJ + 536, 124)

        self.check('scene_HierObjectDamage', execute)

    def test_impact_nearest_visible_target(self):
        def execute(r):
            r.wr(PLAYER, SRC)
            r.wr(OTHER, DST)
            r.wr(OBJ + 64, PLAYER)
            r.wf(OBJ + 72, 50)
            r.wr(addr('g_scene') + 24, WORLD)
            r.wr(WORLD, VT)
            r.wr(DATA, VT + 0x400)
            r.wr(addr('g_bInMultiplayerMode'), 0)
            r.at('sqrtf', r.sqrt)
            r.slot(SRC, 352, lambda: 0)
            r.slot(SRC, 368, lambda: 0)
            r.slot(SRC, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
            r.slot(SRC, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.slot(DST, 248, lambda: INFO)
            r.slot(DST, 232, lambda: 1)
            r.slot(DST, 352, lambda: OTHER)
            r.slot(DST, 168, lambda: r.wf(r.rr(4), *point))
            r.slot(VT, 144, lambda: DATA)

            def cast():
                r.tracecall('cast', r.rr(6))
                r.wr(r.rr(5) + 28, CONTACT)
                return 2

            r.wr(CONTACT + 36, TRI)
            r.slot(VT + 0x400, 72, cast)
            r.at('IsShootThru__12CSurfaceTypeUsb', lambda: through)
            r.at('_._10CCollision', lambda: None)
            r.at('_._9CVolFiber', lambda: None)
            name = 'Visit__7CImpactR10ISceneNode'
            for point, through, distance in [((2, 0, 0), 1, 50), ((0, 4, 0), 0, 50),
                                             ((0, 4, 0), 1, 4), ((0, 5, 0), 1, 4), ((0, 2, 0), 1, 2)]:
                self.assertEqual(r.call(name, OBJ, OTHER), 0)
                self.assertEqual(r.rf(OBJ + 72, 1), (distance,))
            self.assertEqual(r.trace, [('cast', 1)] * 4)
            self.assertEqual(r.rd(OBJ + 68), OTHER)
            self.assertEqual(r.rf(OBJ + 80), (0, 2, 0.75))
            return memory(r, OBJ + 64, 32)

        self.check('bullets_ImpactVisit', execute)

    def test_impact_direction_and_damage_event(self):
        def execute(r):
            r.wr(PLAYER, SRC)
            r.wr(OTHER, DST)
            r.wf(OBJ + 52, 13)
            r.wr(OBJ + 64, PLAYER, OTHER)
            r.at('BSEventGetEventMemoryBlock__FUi', lambda: INFO)
            r.wr(addr('g_bInMultiplayerMode'), 0)
            r.slot(SRC, 248, lambda: DATA)
            r.slot(SRC, 368, lambda: 0)
            r.slot(DST, 248, lambda: CONTACT)
            r.slot(DST, 368, lambda: 0)
            r.slot(DST, 352, lambda: 0)
            r.slot(DST, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.slot(DST, 168, lambda: r.wf(r.rr(4), 0, y, 0))
            r.at(EVENT, lambda: r.tracecall(r.rr(3), r.rr(4), r.rr(5)))
            for y, front, damage in [(-1, 0, 13), (0, 0, 13), (1, 1, 26)]:
                self.assertEqual(r.call('DamageClosestObject__7CImpact', OBJ), 1)
                self.assertEqual(r.rd(INFO), DATA)
                self.assertEqual(r.rf(INFO + 4, 1), (damage,))
                self.assertEqual(r.rd(INFO + 8), front)
                self.assertEqual(r.rd(INFO + 12), 25)
                self.assertEqual(r.rd(INFO + 16), 1 - front)
            self.assertEqual(r.trace, [(CONTACT, 40, INFO)] * 3)
            return memory(r, INFO, 32)

        self.check('bullets_ImpactDamage', execute)

    def test_hearing_volume_whiz_or_reflected_spark(self):
        def execute(r):
            r.wr(OBJ + 56, PLAYER)
            r.wr(OBJ + 212, r.callback(0x80002000, lambda: r.tracecall('notify', r.rr(3), r.rr(4))))
            r.wr(OTHER, VT)
            r.wr(DATA, OBJ, OTHER)
            r.wr(DATA + 28, CONTACT)
            r.wf(CONTACT, 0, 1, 0, 1, 4, 5, 6)
            r.wr(EFFECT, DST)
            r.slot(VT, 768, lambda: OTHER)
            r.slot(VT, 784, lambda: r.tracecall('pair', r.rr(4)))
            r.slot(VT, 792, lambda: r.tracecall('penetrate', r.rr(4)))
            r.slot(VT, 192, lambda: r.wf(r.rr(4), *direction))
            r.slot(DST, 568, lambda: r.tracecall('spark', r.rf(r.rr(4) + 32), r.rf(r.rr(4) + 48)))
            r.at('ExcludeCollision__6CSceneRC10ISceneNodeT1i',
                 lambda: r.tracecall('exclude', r.rr(4), r.rr(5), r.rr(6)))
            r.at('sqrtf', r.sqrt)
            r.at('Orthonormalize__7CMatrix', lambda: None)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.at('GetSlot__7CMatrixUi', lambda: r.wf(r.rr(3), *IDENTITY))
            r.at(CREATE, lambda: EFFECT)
            r.at('GetStringCRC__FPCc', lambda: r.tracecall(r.text(r.rr(3))))
            name = 'HandleBulletCollision__14CHearingVolumeP7CBulletRC10CCollision'
            r.wr(addr('g_cheats') + 20, 0)
            r.call(name, OBJ, OTHER, DATA)
            notify = ('notify', PLAYER, OTHER)
            self.assertEqual(r.trace, [notify, ('pair', OBJ), ('penetrate', DATA),
                                       ('exclude', OBJ, OTHER, 0xffffffff)])
            r.wr(addr('g_cheats') + 20, 1)
            for direction in [(0, 1, 0), (1, 0, 0)]:
                r.call(name, OBJ, OTHER, DATA)
                expected = (direction[0], -direction[1], 0)
                self.assertEqual(r.trace[-3:], [('Pls_impactSpark01',), ('spark', expected, (4, 5, 6)), notify])
            return r.trace

        self.check('scene_HearingVolumeBullet', execute)

    def test_world_surface_and_texture_swap(self):
        def execute(r):
            r.wr(OTHER, VT)
            r.wr(DATA + 28, CONTACT)
            r.wf(CONTACT, 0, 1, 0, 1, 4, 5, 6)
            r.wr(CONTACT + 36, TRI, INFO)
            r.wr(OBJ + 100, DST)
            r.wr(DST, OBJ + 96, OBJ + 96, WORLD)
            r.wr(WORLD, SRC)
            r.wr(TRI + 12, 0x00020005)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.slot(SRC, 136, lambda: INFO)
            r.slot(VT, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.slot(VT, 752, lambda: 0)
            r.slot(VT, 768, lambda: projectile)
            r.slot(VT, 792, lambda: r.tracecall('penetrate', r.rr(4)))
            r.at('sqrtf', r.sqrt)
            r.at('GetSlot__7CMatrixUi', lambda: r.wf(r.rr(3), *IDENTITY))
            r.at('DoTextureSwap__12CCompartmenti', lambda: hit)
            r.at('IsShootThru__12CSurfaceTypeUsb', lambda: through)
            r.at('GetParticleCRC__12CSurfaceTypeUsb', lambda: r.tracecall('particle', r.rr(3), r.rr(4)) or 0)
            r.at('AddBulletDecal__13CDecalManagerRC10CCollisionb', lambda: r.tracecall('decal', r.rr(4)))
            r.at('GetSoundIndex__12CSurfaceTypeUsb', lambda: 77)
            r.at('PlayBackgroundImpactSound__FP7CBulleti', lambda: r.tracecall('sound', r.rr(4)))
            r.at('MakeNoise__FPvP9CAIObjectRC8CVector3ifbi', lambda: r.tracecall('noise', r.rf(r.rr(5))))
            name = 'HandleBulletCollision__12CWorldObjectP7CBulletRC10CCollision'
            traces = []
            for hit, through, projectile in [(0, 0, 1), (1, 0, 1), (1, 1, 0), (1, 0, 0)]:
                r.trace.clear()
                r.call(name, OBJ, OTHER, DATA)
                expected = []
                if hit:
                    if projectile or through:
                        expected.append(('particle', 5, 1))
                    if projectile:
                        expected.append(('decal', 1))
                    expected.extend([('sound', 77), ('noise', (4, 5, 6))])
                if not hit or through:
                    expected.append(('penetrate', DATA))
                self.assertEqual(r.trace, expected)
                traces.append(list(r.trace))
            return traces

        self.check('scene_WorldObjectBullet', execute)

    def test_hierarchy_root_rebinds_touching_storage(self):
        def execute(r):
            r.at('Init__13CStaticObject', lambda: None)
            r.at('GetSlot__7CMatrixUi', lambda: r.wf(r.rr(3), *IDENTITY))
            r.at('Init__10CCSGVolumeiP11CHierObject', lambda: r.tracecall('volume', r.rr(4), r.rr(5)))
            r.at('DWI_free', lambda: r.tracecall('free', r.rr(3)))
            r.wr(OBJ + 2704, DATA)
            r.wr(OBJ + 2720, 1)
            r.wf(INFO, 2, 3, 8)
            r.call('Init__11CHierObjectP11CHierObjectiiiR8CVector3', OBJ, OBJ, 0, 0, 0, INFO)
            self.assertEqual(r.trace, [('volume', 20, OBJ), ('free', DATA)])
            self.assertEqual(r.rd(OBJ + 2464), OBJ)
            self.assertEqual(r.rf(OBJ + 2672), (2, 3, 8))
            self.assertEqual(r.rd(OBJ + 2704), OBJ + 2728)
            self.assertEqual(r.rd(OBJ + 2716), 32)
            self.assertEqual(r.rd(OBJ + 2720), 0)
            self.assertEqual(r.rd(OBJ + 2856), 0xffffffff)
            self.assertEqual(r.rd(OBJ + 2868), 0xffffffff)
            return memory(r, OBJ + 2432, 448)

        self.check('scene_HierObjectInit', execute)

    def test_hierarchy_child_attaches_without_owning_the_root_table(self):
        def execute(r):
            r.at('Init__13CStaticObject', lambda: None)
            r.at('GetSlot__7CMatrixUi', lambda: r.wf(r.rr(3), *IDENTITY))
            r.at('InitClass__7CMatrix', lambda: None)
            r.at('Init__10CCSGVolumeiP11CHierObject', lambda: self.fail('child initialized a root volume'))
            r.at('DWI_free', lambda: self.fail('child freed borrowed contact storage'))

            def get_parent():
                r.tracecall('parent', r.rr(3), r.rr(4))
                return OTHER

            def attachment():
                r.tracecall('point', r.rr(3), r.rr(4))
                r.wf(r.rr(5), *IDENTITY)

            r.at('GetSubObject__11CHierObjecti', get_parent)
            r.at('GetAttachPointMatrix__11CHierObjectiR7CMatrix', attachment)
            r.at('SetAttachPointMatrix__11CHierObjectR7CMatrix',
                 lambda: r.tracecall('matrix', r.rr(3), r.rf(r.rr(4), 16)))
            r.at('AddObjectToTree__11CHierObjectP11CHierObjectii',
                 lambda: r.tracecall('add', r.rr(3), r.rr(4), r.rr(5), r.rr(6)))
            r.wr(OBJ + 2440, 0xf0001234)
            r.wr(OBJ + 2464, DATA)
            r.wr(OBJ + 2704, DATA)
            r.wr(OBJ + 2720, 0)
            r.wf(INFO, 3, 5, 7)
            r.call('Init__11CHierObjectP11CHierObjectiiiR8CVector3', OBJ, WORLD, 5, 2, 8, INFO)
            self.assertEqual(r.trace, [('parent', WORLD, 2), ('point', OTHER, 8),
                                       ('matrix', OBJ, IDENTITY), ('add', WORLD, OBJ, 5, 2)])
            self.assertEqual(r.rd(OBJ + 2440), 0x40001234)
            self.assertEqual(r.rd(OBJ + 2444), 5)
            self.assertEqual(r.rd(OBJ + 2448), WORLD)
            self.assertEqual(r.rd(OBJ + 2464), DATA)
            self.assertEqual(r.rf(OBJ + 2672), (3, 5, 7))
            self.assertEqual(r.rd(OBJ + 2704), OBJ + 2728)
            return memory(r, OBJ + 2432, 448)

        self.check('scene_HierObjectInit', execute)

    def test_factory_resource_variants_and_pool_sizes(self):
        def execute(r):
            r.wr(DATA + 8, INFO)
            for i in range(56):
                field = TRI + 16 * i
                r.wr(INFO + i*4, field)
                r.wr(field + 8, i + 100)
            r.wr(TRI + 8, 2)
            r.wr(TRI + 16*6 + 8, 16)
            r.wr(TRI + 16*9 + 8, 0)
            r.wr(TRI + 16*3 + 8, 0)
            r.wr(TRI + 16*4 + 8, 0)

            def resource():
                return DATA if r.rr(3) in (25, 27, 35) and not r.rr(4) else 0

            r.at('TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_', resource)
            r.at('TLT_FindNextResourceByTypeAndVal__F13TLTResourceIDiiP24LevelFileContentsStruct_', lambda: 0)
            r.at('DWI_alloc', lambda: OTHER)
            r.at('InitMotionData__FPCc', lambda: r.rr(3))
            r.at('InitMeshData__FR14CAnyStaticMeshPC16LevelFileFields_i',
                 lambda: r.tracecall('mesh', r.rr(3), r.rr(4)))
            r.at('Init__18CGameObjectFactoryiif', lambda: r.tracecall('pool', r.rr(4), r.rr(5)))
            r.at('qsort', lambda: r.tracecall('sort', r.rr(4), r.rr(5)))
            r.at('AllocateStaticObject__20CStaticObjectFactoryiiP10PickupInfo', lambda: r.rr(3))
            r.call('Init__20CStaticObjectFactory')
            first = r.rd(addr('g_pStaticObjectTemplates'))
            self.assertEqual(r.rd(addr('g_numTemplates')), 2)
            self.assertEqual(r.trace[0], ('mesh', first + 112, TRI + 8*16))
            self.assertEqual([p[1] for p in r.trace if p[0] == 'pool'], [944, 768, 944, 2432, 2880, 2976, 5072])
            self.assertEqual(r.trace[-1], ('sort', 2, 112))
            self.assertEqual([r.rd(first + i*112 + 48) for i in range(2)], [24, 8])
            self.assertEqual([r.rd(first + i*112 + 64) for i in range(2)], [0, 1])
            self.assertEqual(r.rd(addr('g_pStaticObjectGrenade')), 0xa55dda2d)
            return memory(r, first, 224), r.trace

        self.check('scene_StaticFactoryInit', execute)

    @staticmethod
    def setup_soldier_update(r):
        r.wr(OBJ, VT)
        r.wr(OBJ + 5544, OTHER)
        r.wr(OTHER + 1836, SRC)
        r.wr(OBJ + 732, 1)
        r.wr(addr('g_bHulkArms'), 0)
        r.at('SetAttached__11CAnimObjectb', lambda: r.tracecall('detach', r.rr(4)))
        r.slot(VT, 632, lambda: r.tracecall('move', r.rf(r.rr(4))))
        r.slot(SRC, 40, lambda: r.tracecall('pre'))
        r.at('BeginUpdate__11CAnimObjectf', lambda: None)
        r.at('Update__16CCharacterShadowf', lambda: None)
        r.at('Update__18CObjectFadeManagerf', lambda: None)
        r.at('AreFading__18CObjectFadeManager', lambda: 1)
        ch = '__Q34EALA9Character13Choreographer'
        partition = 'PQ44EALA9Character8Skeleton9Partition'
        r.at('SetState' + ch + 'PCcPQ24EALA4TaskfPCQ44EALA9Character8Skeleton9Partition',
             lambda: r.tracecall('state', r.text(r.rr(4))))
        r.at('Enable' + ch + partition, lambda: r.tracecall('enable'))
        r.at('Disable' + ch + partition, lambda: r.tracecall('disable'))

    def test_soldier_teleport_fade_and_lipsynch(self):
        def execute(r):
            self.setup_soldier_update(r)
            r.wr(OTHER + 544, 1)
            r.wf(OTHER + 528, 6, 7, 8)
            r.wf(OBJ + 416, 4, 5, 6)
            r.wf(OBJ + 4344, 0.5)
            for weight in [0.5, 0]:
                r.wf(OBJ + 5600, weight)
                r.fw(1, 3)
                r.call('BeginUpdate__14CSoldierObjectf', OBJ)
            self.assertEqual(r.rd(OTHER + 544), 0)
            self.assertEqual(r.rf(OBJ + 416), (0, 0, 0))
            self.assertAlmostEqual(r.rf(OBJ + 4344, 1)[0], 0.4, places=5)
            self.assertEqual(r.trace, [('detach', 0), ('move', (6, 7, 8)), ('pre',), ('state', 'lipsynch:normal'),
                                       ('enable',), ('pre',), ('disable',)])
            return r.trace

        self.check('scene_SoldierBeginUpdate', execute)

    def test_soldier_lipsynch_state_transitions(self):
        def execute(r):
            self.setup_soldier_update(r)
            # Only the full word 1 enables lip sync. Other nonzero states disable it.
            r.wf(OBJ + 5600, 0.5)
            for state, enabled in [(0x101, 0), (1, 1), (1, 1), (2, 0)]:
                r.wr(OBJ + 732, state)
                r.fw(1, 3)
                r.call('BeginUpdate__14CSoldierObjectf', OBJ)
                self.assertEqual(r.rd(OBJ + 0x15e4), enabled)
            self.assertEqual(r.trace, [('pre',), ('disable',), ('pre',), ('state', 'lipsynch:normal'),
                                       ('enable',), ('pre',), ('pre',), ('disable',)])
            return r.trace

        self.check('scene_SoldierBeginUpdate', execute)

    def test_soldier_shoulder_descendants_and_cached_indices(self):
        def execute(r):
            self.setup_soldier_update(r)
            r.wr(addr('g_bHulkArms'), 1)
            r.wr(OBJ + 0x38, VT + 0x400)
            r.wr(OBJ + 0x88 + 0x34, DST)
            # Look up joints on the client skeleton and scale matrices on the current one.
            r.wr(PLAYER, DATA)
            r.wr(DATA + 12, INFO)
            parents = (-1, 0, 1, 2, 0, 0, 5, 6)
            r.wr(INFO + 8, len(parents))
            for i, parent in enumerate(parents):
                r.wr(INFO + 16 + i * 112 + 12, parent)
                r.wf(DST + i * 64, *range(1, 17))

            def skeleton():
                self.assertEqual(r.rr(3), OBJ + 0x38)
                r.tracecall('skeleton')
                return PLAYER

            def find_joint():
                self.assertEqual(r.rr(3), PLAYER)
                name = r.text(r.rr(4))
                r.tracecall('find', name)
                return {'JO_shoulder_R': 1, 'JO_shoulder_L': 5}[name]

            r.slot(VT + 0x400, 16, skeleton)
            r.at('FindJoint__CQ34EALA9Character8SkeletonPCc', find_joint)
            for frame in (1, 2):
                r.fw(1, 3)
                r.call('BeginUpdate__14CSoldierObjectf', OBJ)
                # The counter holds the last occupied index, so joint 7 stays untouched.
                for i in range(len(parents)):
                    factor = 2.5 ** frame if i in (1, 2, 3, 5, 6) else 1
                    expected = tuple(n * factor if n in (5, 6, 7, 9, 10, 11) else n for n in range(1, 17))
                    self.assertEqual(r.rf(DST + i * 64, 16), expected, (frame, i))
            self.assertEqual(r.trace, [('pre',), ('skeleton',), ('find', 'JO_shoulder_R'),
                                       ('find', 'JO_shoulder_L'), ('pre',)])
            return memory(r, DST, 64 * len(parents)), r.trace

        self.check('scene_SoldierBeginUpdate', execute)

    @staticmethod
    def matrix_calls(r):
        # Identity rotations let the fixtures isolate angle selection and translation.
        def rotate():
            r.tracecall('turn', r.rf(r.rr(4)), r.fr(1))
            r.wf(r.rr(3), *IDENTITY)

        def multiply():
            a, b = r.rf(r.rr(4), 16), r.rf(r.rr(5), 16)
            r.wf(r.rr(3), *(sum(a[i+k] * b[4*k+j] for k in range(4))
                            for i in (0, 4, 8, 12) for j in range(4)))

        r.wr(addr('_7CMatrix.s_ClassInit'), 1)
        r.at('BuildRot__7CMatrixRC8CVector3f', rotate)
        r.at('GetSlot__7CMatrixUi', lambda: r.wf(r.rr(3), *IDENTITY))
        r.at('Multiply__7CMatrixRC7CMatrixT1', multiply)

    def test_weapon_transform_split_screen_and_camera_vectors(self):
        def execute(r):
            self.matrix_calls(r)
            r.wr(OBJ + 744, PLAYER, OTHER)
            r.wf(OBJ + 832, 1, 2, 3)
            r.wf(OBJ + 848, 1, -2, 3)
            r.wf(OBJ + 864, 1, 1, 1)
            r.wr(PLAYER, SRC)
            r.wr(PLAYER + 3396, 1 << 27)
            r.wf(PLAYER + 3672, 2, 1)
            r.wf(PLAYER + 144, *IDENTITY)
            r.wr(PLAYER + 4432, DST)
            r.slot(SRC, 152, lambda: r.wf(r.rr(4), *IDENTITY))
            r.slot(DST, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.slot(DST, 168, lambda: r.wf(r.rr(4), 8, 9, 10))
            r.at('GetBulletEmitterMatrix__19CPlayerWeaponObject', lambda: 1)
            r.wr(addr('g_bInMultiplayerMode'), 1)
            results = []
            for count in (2, 4):
                r.wr(addr('g_NumPlayers'), count)
                r.call('UpdateWeaponTransforms__19CPlayerWeaponObject', OBJ)
                self.assertEqual(r.rd(OBJ + 1008), 0x90000000)
                self.assertEqual(r.rf(OTHER + 816), (0, 1, 0))
                self.assertEqual(r.rf(OTHER + 832), (8, 9, 10))
                self.assertEqual([t[2] for t in r.trace[-3:]], [-3, 2, -4])
                results.append(r.rf(OBJ + 256))
            self.assertEqual(results[0], (1, 3, 3))
            self.assertAlmostEqual(results[1][0], 0.992, places=5)
            self.assertAlmostEqual(results[1][2], 2.94, places=5)
            return results, r.trace

        self.check('weapons_PlayerWeaponTransforms', execute)

    def test_weapon_class_ammo_and_trigger(self):
        def execute(r):
            r.at('Init__13CStaticObject', lambda: None)
            r.at('DoneReloading__7CWeapon', lambda: r.tracecall('reload', r.rd(OBJ + 780) >> 16))
            r.at('ConfigMuzzleFlash__7CWeapon', lambda: None)
            r.at('TLT_FindNextResourceByTypeAndVal__F13TLTResourceIDiiP24LevelFileContentsStruct_', lambda: 0)
            r.at('AddObserver__8ISubjectP9IObserver', lambda: r.tracecall('link', r.rr(4)))
            r.wr(PLAYER, VT)
            r.slot(VT, 232, lambda: collision)
            r.wr(DATA + 16, 5)
            r.wr(DATA + 104, 23 << 16)
            for collision, projectile, expected in [(2, 1, 4), (1, 0, 9), (5, 1, 6), (33, 0, 34), (77, 0, -1)]:
                r.wr(DATA + 12, projectile)
                r.call('Init__7CWeaponiP23WeaponProperties_structP10ISceneNodes', OBJ, 77, DATA, PLAYER, 12)
                self.assertEqual(r.rd(OBJ + 796), expected & 0xffffffff)
                self.assertEqual(r.rd(OBJ + 800), 23)
                self.assertEqual(r.rd(OBJ + 924), OBJ)
                self.assertEqual(r.trace[-2:], [('reload', 5), ('link', OBJ + 904)])
            return memory(r, OBJ + 768, 176), r.trace

        self.check('weapons_WeaponInit', execute)

    def test_weapon_flash_joint_and_particle_override(self):
        def execute(r):
            self.matrix_calls(r)
            r.wr(OBJ + 188, DATA)
            r.wr(OBJ + 744, PLAYER, OTHER)
            r.wr(OBJ + 760, WORLD)
            r.wf(OBJ + 920, 2)
            r.wf(OBJ + 864, 1, 1, 1)
            r.wf(OBJ + 208, *IDENTITY)
            r.wf(DATA, *IDENTITY)
            r.wf(DATA + 48, 4, 5, 6)
            r.wr(EFFECT, DST)
            r.slot(DST, 568, lambda: r.tracecall('matrix', r.rf(r.rr(4) + 48)))
            r.at('GetMuzzleFlashStatus__7CWeapon', lambda: 1)
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 0.5))
            r.at('GetStringCRC__FPCc', lambda: r.tracecall(r.text(r.rr(3))) or 22)
            r.at(CREATE, lambda: r.tracecall('create', r.rr(3)) or EFFECT)
            name = 'UpdateMuzzleFlash__19CPlayerWeaponObject'
            r.wr(PLAYER + 3396, 1 << 14)
            r.call(name, OBJ)
            self.assertFalse(r.trace)
            r.wr(PLAYER + 3396, 0)
            r.call(name, OBJ)
            self.assertEqual(r.trace[-3:], [('muzzle_puff',), ('create', 22), ('matrix', (4, 5, 6))])
            r.wr(OBJ + 928, 43)
            r.call(name, OBJ)
            self.assertEqual(r.trace[-2:], [('create', 43), ('matrix', (4, 5, 6))])
            self.assertEqual(r.rf(OBJ + 768, 1), (2,))
            return memory(r, OBJ + 768, 64), r.trace

        self.check('weapons_PlayerWeaponFlash', execute)

    def test_soldier_flash_status_and_mount_override(self):
        def execute(r):
            self.matrix_calls(r)
            r.wr(addr('g_bInMultiplayerMode'), 0)
            r.wr(addr('g_bCoopMultiplayer'), 0)
            r.wr(OTHER + 864, EFFECT)
            r.wf(OTHER + 860, 0.25)
            r.wf(OTHER + 868, 2)
            r.wr(EFFECT, VT)
            r.slot(VT, 568, lambda: r.tracecall('matrix', r.rf(r.rr(4), 1)[0]))
            r.slot(VT, 112, lambda: r.tracecall('draw', r.rr(4)))
            r.at('GetMuzzleFlashStatus__7CWeapon', lambda: status)
            r.wf(OBJ + 208, *IDENTITY)
            r.wf(OBJ + 3888, *IDENTITY)
            r.wr(OBJ + 2980, INFO)
            r.wf(INFO, *IDENTITY)
            r.wr(OBJ + 4336, WORLD)
            r.wr(WORLD + 76, DATA)
            r.wr(DATA, TRI)
            r.wf(WORLD + 80, *IDENTITY)
            name = 'DrawMuzzleFlash__14CSoldierObjectR12CDrawContextP7CWeaponb'
            status = 0
            r.call(name, OBJ, PLAYER, OTHER, 0)
            self.assertFalse(r.trace)
            r.call(name, OBJ, PLAYER, OTHER, 1)
            self.assertEqual(r.trace[-2:], [('matrix', 1), ('draw', PLAYER)])
            status = 1
            r.call(name, OBJ, PLAYER, OTHER, 0)
            self.assertEqual(r.trace[-2:], [('matrix', 2), ('draw', PLAYER)])
            return r.trace

        self.check('scene_SoldierDrawMuzzleFlash', execute)

    def test_shell_joint_and_velocity_override(self):
        def execute(r):
            self.matrix_calls(r)
            r.wr(OBJ + 56, SRC)
            r.slot(SRC, 16, lambda: INFO)
            r.at('FindJoint__CQ34EALA9Character8SkeletonPCc', lambda: joint)
            r.at('CreateSpecialThrownObject__FP13TriggerObjectii', lambda: EFFECT)
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, r.fr(1)))
            r.at('SetVelocity__13CThrownObjectR8CVector3', lambda: r.tracecall('speed', r.rf(r.rr(4))))
            r.at('SetFromMatrix__11CQuaternionRC7CMatrix', lambda: None)
            r.wr(OBJ + 188, DATA)
            r.wr(OBJ + 744, PLAYER, OTHER)
            r.wf(OBJ + 832, 1, 2, 3)
            r.wf(OBJ + 864, 2, 2, 2)
            r.wf(OBJ + 208, *IDENTITY)
            r.wf(DATA, *IDENTITY)
            r.wf(DATA + 48, 1, 1, 1)
            r.wr(PLAYER, DST)
            r.slot(DST, 160, lambda: r.wf(r.rr(3), 2, 0, 0, 1))
            r.wr(EFFECT, VT)
            r.slot(VT, 632, lambda: r.tracecall('position', r.rf(r.rr(4))))
            r.slot(VT, 240, lambda: r.tracecall('collision', r.rr(4)))
            r.slot(VT, 40, lambda: r.tracecall('begin', r.fr(1)))
            name = 'CreateEjectedShell__19CPlayerWeaponObjecti'
            joint = -1
            r.call(name, OBJ, 0x57756861)
            self.assertFalse(r.trace)
            joint = 0
            for shell, weapon, speed in [(0x57756861, 0, 2.3), (0x357a1c01, 0, 1.2), (0x57756861, 0x52df0b5f, -1.3)]:
                r.wr(OTHER + 776, weapon)
                r.call(name, OBJ, shell)
                self.assertEqual(r.rd(EFFECT + 928), OBJ)
                self.assertEqual(r.trace[-7:-5], [('position', (1, 2, 2)), ('collision', 0xffffffff)])
                self.assertAlmostEqual(r.trace[-5][1][0], 1 + speed * 0.01668335125, places=6)
                self.assertEqual(r.trace[-1], ('begin', 1))
            return r.trace

        self.check('weapons_PlayerWeaponEject', execute)
