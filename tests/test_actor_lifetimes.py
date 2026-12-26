"""Isolated GR8E69 PowerPC lifetime checks on nonzero storage.

Unicorn runs each original and native function. Allocation, subordinate
constructors, system services and resource management are isolated stubs.
"""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, PROFILE, ARCHIVE, NODES, REQUESTS, BLOCKS, MESH, LOCAL, WORLD, VT = [
    0x10100000 + i * 0x10000 for i in range(10)
]


def init_matrix(r):
    r.wr(addr('_7CMatrix.s_ClassInit'), 0)

    def init():
        r.tracecall('matrix')
        r.wr(addr('_7CMatrix.s_ClassInit'), 1)

    r.at('InitClass__7CMatrix', init)


def init_world(r, records, special, ready):
    r.u.mem_write(OBJ, b'\xa5' * 0x158)
    r.wr(addr('g_GameSettings'), PROFILE)
    r.u.mem_write(PROFILE + 0x31664, bytes([1, 16 if special else 15]))
    pools = iter([NODES, REQUESTS, BLOCKS])

    def allocate():
        r.tracecall('pool', r.text(r.rr(3)), r.rr(4), r.rr(5), r.rr(6))
        return next(pools)

    def archive():
        r.tracecall('archive', r.text(r.rr(3)), r.rr(4), r.rr(5))
        return ARCHIVE

    def size(index, kind):
        r.tracecall('size', index, kind)
        return records[index][kind] if index < len(records) else -1

    r.at('DWI_allocalign', allocate)
    r.at('DWI_alloc', archive)
    trace(r, 'DWI_free', 1)
    trace(r, '__12CWorldVolumei', 2)
    trace(r, '_._8CRtcFile')
    trace(r, 'TLT_IsCompartmentReady__Fv', 0, ready)
    trace(r, 'TLT_InitCompartment__Fv')
    for kind, name in enumerate(('Visual', 'Collision', 'RTC')):
        r.at('Get' + name + 'SizeFromIndex__Fi', lambda k=kind: size(r.rr(3), k))
    result = r.call('__12CWorldObject', OBJ)
    block_size = r.rd(addr('_12CWorldObject.m_sCompartmentSize'))
    count = r.rd(OBJ + 68)
    links = [r.rd(BLOCKS + i * block_size) for i in range(count)]
    return result, r.trace, block_size, links, [r.rd(OBJ + off) for off in (60, 84, 116, 324, 328, 340)]


def drop_world(r):
    r.wr(OBJ + 56, BLOCKS, BLOCKS, 1024, 3, 2, 1)
    r.wr(OBJ + 80, 0, 4, NODES, 0, OBJ + 96, OBJ + 96, 0, 1)
    r.wr(OBJ + 112, 1, 5, REQUESTS, 0, REQUESTS, REQUESTS)
    r.wr(OBJ + 204, 1)
    r.wr(OBJ + 324, ARCHIVE)
    r.wr(REQUESTS, OBJ + 128, OBJ + 128)
    for name in ('ReleaseAll__12CWorldObject', 'DWI_free', '_._12CWorldVolume', '_._8CRtcFile', '_._9IObserver'):
        trace(r, name, 1)
    r.call('_._12CWorldObject', OBJ, 0)
    return r.trace, memory(r, OBJ, 0x158)


def init_soldier(r):
    r.u.mem_write(OBJ, b'\xa5' * 0x1610)
    init_matrix(r)
    for name in ('__11CAnimObject', '__16CAISoldierDoodad', '__18CObjectFadeManager',
                 '__16CCharacterShadow', '__14CJawController', '__Q211CAnimObject9StateDone',
                 'MUTEX_create', 'DWI_free'):
        trace(r, name, 1)
    r.at('__Q34EALA9Character11AimModifierPQ44EALA9Character11AimModifier6Client',
         lambda: r.tracecall('modifier', r.rr(3), r.rr(4)))
    result = r.call('__14CSoldierObject', OBJ)
    vectors = [(r.rd(OBJ + i), r.rd(OBJ + i + 12), r.rd(OBJ + i + 16)) for i in (836, 860, 884)]
    filter_words = [r.rd(OBJ + i) for i in range(5612, 5636, 4)]
    return result, r.trace, vectors, filter_words, memory(r, OBJ, 0x1610)


def drop_soldier(r):
    r.wr(OBJ + 276, LOCAL)
    r.wr(OBJ + 284, WORLD)
    r.wr(LOCAL, VT)
    r.wr(WORLD, VT)
    r.slot(VT, 8, lambda: r.tracecall('delete', r.rr(3), r.rr(4)))
    r.wr(OBJ + 3960, MESH)
    r.wr(MESH, 2)
    for index, offset in enumerate((836, 860, 884, 4408 + 316, 4772 + 340, 5136 + 340)):
        r.wr(OBJ + offset, BLOCKS + index, 0, 0, 12, index != 1)
    for name in ('MUTEX_destroy', 'DWI_free', '_._16CCharacterShadow',
                 '_._16CAISoldierDoodad', '_._11CAnimObject'):
        trace(r, name, 1)
    r.call('_._14CSoldierObject', OBJ, 0)
    return r.trace, r.rd(MESH), memory(r, OBJ, 0x1610)


def actor(r, destroy):
    if destroy:
        r.wr(OBJ + 200, MESH)
        r.wr(MESH, 2)
        for name in ('_._19CLightVolumeManager', '_._9IObserver',
                     '_._Q34EALA9Character8Skeleton', '_._Q34EALA9Character13Choreographer'):
            trace(r, name, 2)
        r.call('_._11CAnimObject', OBJ, 0)
    else:
        r.u.mem_write(OBJ, b'\xa5' * 0x2e0)
        init_matrix(r)
        trace(r, '__Q34EALA9Character13ChoreographerPQ34EALA9Character19ChoreographerClient', 2)
        for name in ('__19CLightVolumeManager', '__Q34EALA9Character8Skeleton', '__Q211CAnimObject9StateDone'):
            trace(r, name, 1)
        r.call('__11CAnimObject', OBJ)
    return r.trace, r.rd(OBJ + 732), r.rd(MESH), memory(r, OBJ, 0x2e0)


def bot(r):
    r.u.mem_write(OBJ, b'\xa5' * 0x1f30)
    for name in ('__14CSoldierObject', '__15CAnimatedVolume', '__6CGraph', '__13CBotCharacter',
                 '__11CSplinePath', '_._15CAnimatedVolume', '_._14CSoldierObject'):
        trace(r, name, 1)
    result = r.call('__10CBotObject', OBJ)
    state = memory(r, OBJ, 0x1f30)
    r.call('_._10CBotObject', OBJ, 0)
    return result, state, r.trace


def bullets(r, name):
    r.u.mem_write(OBJ, b'\xa5' * 628)
    init_matrix(r)
    for member in ('__7CBullet', '__19CLightVolumeManager', '_._9IObserver', '_._7CBullet',
                   '_._9CVolFiber', '_._19CLightVolumeManager', '_._8ISubject'):
        if name != '7CBullet' or member not in ('__7CBullet', '_._7CBullet'):
            trace(r, member, 1)
    result = r.call('__' + name, OBJ)
    kind = r.rd(OBJ + 68)
    state = memory(r, OBJ, 628)
    r.call('_._' + name, OBJ, 0)
    return result, kind, state, r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC comparisons')
class ActorLifetimes(unittest.TestCase):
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

    def test_world_pool_sizing(self):
        for records, special, ready, archive, size in (
                ([(80, 40, 300)] * 5, True, False, ARCHIVE, 264),
                ([(80, 40, 300)], True, True, 0, 524),
                ([(80, 40, 20)] * 2, False, True, 0, 1210144),
                ([], False, False, 0, 1210144)):
            with self.subTest(records=records):
                result, calls, block, links, fields = self.check(
                    'scene_world_object', init_world, records, special, ready)
                count = min(4, len(records))
                self.assertEqual((result, block), (OBJ, size))
                self.assertEqual(links, [BLOCKS + i * block for i in range(1, count)] + ([0] if count else []))
                self.assertEqual(fields, [BLOCKS if count else 0, 4, 5, archive, 0, 0])
                self.assertEqual([c[2] for c in calls if c[0] == 'pool'], [48, 380, block * count])
                self.assertEqual(('TLT_InitCompartment__Fv',) in calls, not ready)
                self.assertIn(('__12CWorldVolumei', OBJ + 208, 8), calls)

    def test_world_release_order(self):
        calls, _ = self.check('scene_world_object', drop_world)
        self.assertEqual([p for name, p in calls if name == 'DWI_free'], [ARCHIVE, REQUESTS, NODES, BLOCKS])
        self.assertEqual([p for name, p in calls if name == '_._8CRtcFile'], [REQUESTS + 60, OBJ + 188])

    def test_actor(self):
        calls, state, _, _ = self.check('scene_ActorConstructor', actor, False)
        self.assertEqual((state, calls.count(('matrix',))), (1, 1))
        self.assertEqual(calls[0][1:], (OBJ + 84, OBJ + 56))
        calls, _, refs, _ = self.check('scene_ActorDestructor', actor, True)
        self.assertEqual(refs, 1)
        self.assertEqual([p[1] for p in calls], [OBJ + i for i in (676, 320, 136, 84, 0)])

    def test_soldier(self):
        result, calls, vectors, words, _ = self.check('scene_SoldierConstructor', init_soldier)
        self.assertEqual(result, OBJ)
        self.assertEqual(vectors, [(OBJ + 912, 96, 0), (OBJ + 2448, 16, 0), (OBJ + 2704, 16, 0)])
        self.assertEqual([c[2] for c in calls if c[0] == 'modifier'], [OBJ + 4392, OBJ + 4392, OBJ + 4400])
        self.assertEqual(words, [OBJ, 32, 31, addr('LipSyncFilterInit__14CSoldierObjectPvii'),
                                 addr('LipSyncFilterUpdate__14CSoldierObjectPviT1T1i'),
                                 addr('LipSyncFilterRestore__14CSoldierObjectPv')])
        calls, refs, _ = self.check('scene_SoldierDestructor', drop_soldier)
        self.assertEqual(refs, 1)
        self.assertEqual(calls[1:3], [('delete', LOCAL, 3), ('delete', WORLD, 3)])
        self.assertEqual([c[1] for c in calls if c[0] == 'DWI_free'], [BLOCKS + i for i in (5, 4, 3, 2, 0)])

    def test_bot(self):
        result, state, calls = self.check('ai_Bot_Object', bot)
        self.assertEqual((result, state[7828]), (OBJ, 0))
        self.assertEqual(len([c for c in calls if c[0] == '__6CGraph']), 13)
        self.assertEqual([c[1] for c in calls[-3:]], [OBJ + 5968, OBJ + 5904, OBJ])

    def test_bullets(self):
        for expected, (unit, name) in enumerate((('bullet', '7CBullet'), ('projectilebullet', '17CProjectileBullet'),
                                                ('thrownbullet', '13CThrownBullet'))):
            result, kind, state, calls = self.check(unit, bullets, name)
            self.assertEqual((result, kind), (OBJ, expected))
            if kind:
                self.assertEqual(int.from_bytes(state[204:208], 'big'), addr('_vt.t7WeakPtr2Z10ISceneNodei12'))
                self.assertEqual(calls[-1], ('_._7CBullet', OBJ))

    def test_static_defaults(self):
        def run(r):
            r.u.mem_write(OBJ, b'\xff' * 0x2f0)
            init_matrix(r)
            for prefix in ('__', '_._'):
                for subobject in ('22CAISplinePathTraversal', '19CLightVolumeManager'):
                    trace(r, prefix + subobject, 1)
            trace(r, '__18CObjectFadeManager', 1)
            trace(r, '_._9IObserver', 2)
            trace(r, 'GetSlot__7CMatrixUi', 2)
            trace(r, 'Gameloop_QueryState__Fv')
            r.call('__13CStaticObject', OBJ)
            fields = (r.rd(OBJ + 536), r.rf(OBJ + 400), r.rf(OBJ + 272, 1)[0])
            state = memory(r, OBJ, 0x2f0)
            r.call('_._13CStaticObject', OBJ, 0)
            return fields, state, r.trace

        fields, state, calls = self.check('scene_StaticLifetime', run)
        self.assertEqual(int.from_bytes(state[748:752], 'big'), 0x7F7FFFFF)
        self.check('scene_StaticDestructor', run)
        self.assertEqual(fields, (0x980FFFFF, (0, 0, 0), 0.5))
        self.assertIn(('GetSlot__7CMatrixUi', OBJ + 80, 0), calls)
        self.assertEqual([c[1] for c in calls if c[0] == '_._22CAISplinePathTraversal'], [OBJ + 208, OBJ + 160])

    def test_hierarchy(self):
        def run(r, name, destroy):
            r.u.mem_write(OBJ, b'\xa5' * 0xc00)
            init_matrix(r)
            for label in ('__13CStaticObject', '__17CAttachableObject', '__11CHierObject', '__10CCSGVolume',
                          '__Q215CHierAnimObject9StateDone', '__13CAITankDoodad', 'CommonInit__11CTankObject',
                          '_._10CCSGVolume', '_._13CStaticObject', '_._11CHierObject', 'DWI_free'):
                if label not in ('__' + name, '_._' + name):
                    trace(r, label, 1)
            result = r.call('__' + name, OBJ)
            state = memory(r, OBJ, 0xc00)
            if destroy:
                r.call('_._' + name, OBJ, 0)
            return result, state, r.trace

        for unit, name, destroy in [('scene_attachobject', '17CAttachableObject', False), ('scene_HierarchyLifetime', '11CHierObject', True),
                                    ('scene_hierAnimobject', '15CHierAnimObject', True), ('scene_Tank_object', '11CTankObject', False)]:
            result, state, calls = self.check(unit, run, name, destroy)
            self.assertEqual(result, OBJ)
            if unit == 'scene_attachobject':
                self.assertEqual(state[768:848], bytes(80))
            if unit == 'scene_HierarchyLifetime':
                self.assertIn(('__10CCSGVolume', OBJ + 2452), calls)
                self.assertEqual(state[2704:2720], bytes(16))
                self.assertIn(('_._10CCSGVolume', OBJ + 2452), calls)
            if unit == 'scene_hierAnimobject':
                self.assertIn(('__Q215CHierAnimObject9StateDone', OBJ + 2960), calls)
            if unit == 'scene_Tank_object':
                self.assertEqual(calls[-1], ('CommonInit__11CTankObject', OBJ))

    def test_thrown_object(self):
        def run(r):
            r.u.mem_write(OBJ, b'\xff' * 932)
            for name in ('__13CStaticObject', '_._9IObserver', '_._8ISubject', '_._13CStaticObject'):
                trace(r, name, 1)
            r.call('__13CThrownObject', OBJ)
            result = r.rf(OBJ + 832, 4), r.rd(OBJ + 916), r.rd(OBJ + 848), r.rd(OBJ + 928)
            state = memory(r, OBJ, 932)
            r.call('_._13CThrownObject', OBJ, 0)
            return result, state, r.trace

        result, _, calls = self.check('scene_thrown_obj', run)
        self.assertEqual(result, ((1, 0, 0, 0), 0xF3FFFFFF, 0, 0))
        self.assertEqual([c[1] for c in calls], [OBJ, OBJ + 876, OBJ + 856, OBJ])

    def test_player_weapon(self):
        def run(r):
            r.u.mem_write(OBJ, b'\xa5' * 896)
            init_matrix(r)
            for name in ('__11CAnimObject', 'FreeAimOverlay__19CPlayerWeaponObject',
                         'FreeCrosshair__19CPlayerWeaponObject', '_._11CAnimObject'):
                trace(r, name, 1)
            r.call('__19CPlayerWeaponObject', OBJ)
            state = memory(r, OBJ, 896)
            r.call('_._19CPlayerWeaponObject', OBJ, 0)
            return state, r.trace

        state, calls = self.check('player_weapon_object', run)
        self.assertEqual(state[272:296], bytes(20) + b'\xff' * 4)
        self.assertEqual(state[736:764], bytes(8) + b'\xa5' * 4 + bytes(16))
        self.assertEqual([c[0] for c in calls[-3:]], ['FreeAimOverlay__19CPlayerWeaponObject',
                                                      'FreeCrosshair__19CPlayerWeaponObject', '_._11CAnimObject'])
