"""Isolated PowerPC checks for particle, geometry and draw paths in GR8E69."""
import math
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import private
from test_sound_controls import Run, addr, memory, native, trace

(OBJ, TABLE, NODE, DEF, VT, MODEL, HEADER, FILE, OTHER, LIST, ROOT,
 CTX, CAMERA, LIGHT, SHAPE, TEXTURE) = [0x10100000 + i * 0x10000 for i in range(16)]
CRC = 0xD1546132
CREATE = 'Create__10CPSManagerUib15eParticleSystem'
ADD = 'Add__6CSceneR10ISceneNodeP10ISceneNode'


def recipe(r):
    # A single matching entry, including the RB tree's header and parent link.
    r.wr(addr('g_particleDefs') + 4, TABLE, 1)
    r.wr(TABLE, 0, NODE, NODE, NODE)
    r.wr(NODE, 1, TABLE, 0, 0, CRC, DEF)
    r.wr(DEF + 8, VT)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class GeometryEffects(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, action, *args):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        actual = action(Run(path), *args)
        self.assertEqual(actual, action(Run(), *args))
        return actual

    def test_particle_definitions(self):
        def duplicates(r):
            recipe(r)
            r.at('TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_',
                 lambda: 0 if r.rr(4) else FILE + r.rr(3))
            r.at('DWI_alloc', lambda: OBJ)

            def make():
                r.wr(OBJ + 8, VT)
                return OBJ

            r.at('__16CProcParticleDef', make)
            r.at('__16CMeshParticleDef', make)
            r.slot(VT, 16, lambda: r.tracecall('init', r.rr(4)))
            r.slot(VT, 32, lambda: CRC)
            r.slot(VT, 8, lambda: r.tracecall('delete', r.rr(3), r.rr(4)))
            trace(r, 'Init__18MeshParticleSystem')
            return r.call('InitDefs__10CPSManager'), r.rd(NODE + 20), r.trace

        self.assertEqual(self.check('particlesystemmanager', duplicates), (
            1, DEF, [('init', FILE + 18), ('delete', OBJ, 3), ('init', FILE + 19),
                     ('delete', OBJ, 3), ('Init__18MeshParticleSystem',)]))

    def test_particle_factory(self):
        def create(r, key, kind, procedural, add):
            recipe(r)
            r.slot(VT, 40, lambda: DEF)
            r.slot(VT, 56, lambda: DEF)
            trace(r, 'Create__15CParticleSystemP12CParticleDef', 1, procedural)
            trace(r, 'Create__18MeshParticleSystemP12CParticleDef', 1, OTHER)
            trace(r, ADD, 3)
            return r.call(CREATE, key, add, kind), r.trace

        for key, kind, procedural, add, result in (
            (CRC - 1, 0, OBJ, 1, 0), (CRC, 0, OBJ, 1, OBJ), (CRC, 0, 0, 1, OTHER),
            (CRC, 1, 0, 1, 0), (CRC, 2, OBJ, 0, OTHER), (CRC, 3, OBJ, 1, 0),
            (CRC, 99, OBJ, 1, 0)
        ):
            ptr, calls = self.check('particlesystemmanager', create, key, kind, procedural, add)
            self.assertEqual(ptr, result)
            self.assertEqual([c for c in calls if c[0] == ADD],
                             [(ADD, addr('g_scene'), ptr, 0)] if ptr and add else [])

    def test_particle_trigger(self):
        def spawn(r, key):
            trace(r, 'GetChildType__C13TriggerObject', 1, CRC)
            trace(r, CREATE, 3, OBJ)
            trace(r, 'InitClass__7CMatrix')
            r.at('GetMatrix__C13TriggerObjectR7CMatrix', lambda: r.wr(r.rr(4), 42))
            r.wr(OBJ, VT)
            r.slot(VT, 568, lambda: r.tracecall('transform', r.rr(3), r.rd(r.rr(4))))
            trace(r, ADD, 3)
            r.call('Create__10CPSManagerPC13TriggerObjectUib15eParticleSystem', OTHER, key, 1, 2)
            return r.trace

        for key in (0, CRC + 1):
            calls = self.check('particlesystemmanager', spawn, key)
            self.assertIn((CREATE, key or CRC, 0, 2), calls)
            self.assertEqual(calls[-2:], [('transform', OBJ, 42), (ADD, addr('g_scene'), OBJ, 0)])

    def test_line_intersection(self):
        def intersect(r, margin, output):
            r.wf(OBJ, 0, 0, 8, 0)
            r.wf(OTHER, 2, -2, 2, 2)
            r.wf(FILE, 11, 9)
            r.fw(1, margin)
            hit = r.call('Intersect__C6CLine2RC6CLine2fP8CVector2', OBJ, OTHER, output)
            return hit, r.rf(FILE, 2)

        for args, result in [((0.25, FILE), (1, (2, 0))), ((0.5, FILE), (0, (11, 9))),
                             ((0, 0), (1, (11, 9)))]:
            self.assertEqual(self.check('line2_intersect', intersect, *args), result)

    def test_glare_position(self):
        def move(r):
            r.u.mem_write(OBJ, b'\xa5' * 112)
            r.call('__6CGlareR14CGlareResource', OBJ, DEF)
            return r.rd(OBJ), r.rd(OBJ + 80), r.rd(OBJ + 84), r.rf(OBJ + 76, 1)

        self.assertEqual(self.check('game_glare_node', move), (addr('_vt.6CGlare'), 1, DEF, (1,)))

    def test_decal_creation(self):
        def create(r):
            singleton = private('decal.cpp', 'g_pSingleton')
            r.wr(singleton, 0)
            trace(r, 'DWI_alloc', 3, OBJ)
            trace(r, '__13CDecalManager', 1, OBJ)
            trace(r, 'Init__13CDecalManager', 1)
            r.wr(OBJ, VT)
            r.slot(VT, 16, lambda: r.tracecall('destroy', r.rr(3), r.rr(4)))
            for _ in range(2):
                r.call('GetSingleton__13CDecalManager')
            r.call('ResetSingleton__13CDecalManager')
            return r.trace, r.rd(singleton)

        calls, state = self.check('decal_singleton', create)
        self.assertEqual((len(calls), calls[0][2:], calls[-1], state),
                         (4, (300, 1024), ('destroy', OBJ, 3), 0))

    def test_compartment_cleanup(self):
        def release(r, shared, models):
            global_compartment = private('compartment.cpp', 'g_GlobalCpt')
            owner = global_compartment if shared else OBJ
            r.wr(owner + 56, TABLE)
            r.wr(owner + 168, HEADER, 0, 0, 1)
            r.wr(HEADER + 8, TEXTURE)
            r.wr(HEADER + 20, FILE)
            r.wr(HEADER + 28, OTHER)
            r.wr(HEADER + 44, models)
            r.wr(HEADER + 60, ROOT)
            r.wr(ROOT, 1, NODE)
            r.wr(NODE + 20, LIST)
            r.wr(LIST, MODEL)
            r.wr(FILE, 2, TEXTURE + 1, 5, TEXTURE + 2, 10)
            r.wr(OTHER, 1, TEXTURE + 3, 6)
            trace(r, '__builtin_delete', 1)
            trace(r, 'UnRegisterShapes__Q24EAGL13DynamicLoaderPc', 1)
            trace(r, 'DeleteInstanceLoaders__12CCompartment', 1)
            r.call('DeInit__12CCompartment', owner)
            return r.rd(owner + 56), r.rd(owner + 168), r.rd(owner + 180), r.trace

        for shared in (False, True):
            for models in (0, MODEL):
                ptr, header, enabled, calls = self.check('compartment_deinit', release, shared, models)
                self.assertEqual((ptr, header, enabled), (0, 0, 0))
                self.assertEqual([value for fn, value in calls if fn.startswith('UnRegister')],
                                 [] if models else [TEXTURE + i for i in (1, 2, 3, 0)])
                self.assertEqual([value for fn, value in calls if fn == '__builtin_delete'],
                                 [TABLE] if shared else [MODEL, LIST, TABLE])

    def test_compartment_draw(self):
        def draw(r, slot):
            # One near and one far light, two ordinary models, one instance variation.
            cache = addr('_11CLightCache.ms_slots')
            r.wr(addr('_11CLightCache.ms_iCurrFrame'), 3 if slot is None else 4)
            r.wr(addr('_11CLightCache.ms_iLastSlot'), 1)
            if slot in (0, 1):
                r.wr(cache + slot * 544 + 528, OBJ)
            r.wr(CTX + 192, SHAPE, CAMERA)
            r.wr(CTX + 212, CAMERA)
            r.wr(CTX + 240, TABLE)
            r.wr(TABLE, LIST, 0, 2)
            r.wr(LIST, LIGHT, LIGHT + 256)
            for pos in [LIGHT, LIGHT + 256]:
                r.wr(pos, VT)
                r.wf(pos + 200, 10, 20, 30, 1, 0, 5)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 1 if r.rr(3) == LIGHT else 20, 0, 0))
            r.wr(OBJ + 168, HEADER)
            r.wr(OBJ + 188, DEF, DEF + 8)
            r.wr(DEF, MODEL, MODEL + 512)
            r.wf(MODEL + 512 + 140, 3, 4, 0)
            r.wr(OBJ + 252, OTHER, OTHER + 32)
            r.wr(OBJ + 268, SHAPE, SHAPE + 60)
            r.wr(OBJ + 284, SHAPE + 60, SHAPE + 120)
            r.wr(HEADER + 76, ROOT)
            r.wf(ROOT + 12, 2, 2, 2, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0)
            r.wr(HEADER + 52, FILE)
            r.wr(FILE, 1, NODE)
            r.wr(NODE + 4, 1, 7)
            r.wf(NODE + 16 + 48, 3, 0, 0)

            def command():
                cmd = r.rr(5)
                r.tracecall('bin', r.rr(4), r.rd(cmd), r.rd(cmd + 12), r.rd(cmd + 16),
                            r.rd(cmd + 24), r.rd(cmd + 28))

            def light():
                r.tracecall('light', r.rr(3), r.rf(r.rr(4), 4), r.rf(r.rr(5)), r.fr(1))

            def cull():
                lights = r.rd(addr('_12CCompartment.ms_pLights'))
                r.tracecall('visible', r.rr(4), r.rr(5), r.rr(6), r.rd(lights + 8), r.rd(r.rd(lights)))

            def copy():
                r.u.mem_write(r.rr(3), memory(r, r.rr(4), 64))
                return r.rr(3)

            r.at('GetFrameCount__Fv', lambda: 4)
            r.at('AddCommand__12CDrawContext11ERenderBinsRC11DrawCommand', command)
            r.at('AddLight__Q211CLightCache11CLightBlockRC10CNormColorRC8CVector3f', light)
            r.at('CullTreeNodes__12CCompartmentP13PartitionNodeUiUi', cull)
            r.at('__as__7CMatrixRC7CMatrix', copy)
            r.at('Multiply__7CMatrixRC7CMatrixT1', copy)
            trace(r, 'RebindTARs__9AnimShape', 1)
            trace(r, 'Reset__Q211CLightCache11CLightBlock', 1)
            trace(r, 'EnableOrDisablePrimers__12CCompartmenti', 2)
            trace(r, 'SetModelMatrix__Q212CCompartment14CInstanceModelRC7MATRIX4', 1)
            trace(r, 'GetBoundingSphere__Q212CCompartment14CInstanceModelR6COORD3Rf', 1)
            trace(r, 'GetInstanceModel__12CCompartmentii', 3, TEXTURE)
            r.call('Draw__12CCompartmentR12CDrawContext', OBJ, CTX)
            return r.trace, r.rd(CTX + 192), r.rd(addr('_11CLightCache.ms_iCurrSlot'))

        # None starts a fresh frame. Slot 2 is a miss with two prior slots in use.
        for slot in (None, 0, 1, 2):
            calls, saved, current = self.check('compartment_draw', draw, slot)
            self.assertEqual((saved, current), (SHAPE, slot or 0))
            self.assertIn(('visible', ROOT, 1023, 1, 1, LIGHT), calls)
            self.assertIn(('light', addr('_11CLightCache.ms_slots') + current * 544,
                           (10, 20, 30, 1), (1, 0, 0), 5), calls)
            submit = addr('DrawCompartment__12CCompartmentR12CDrawContextPPv')
            instance = addr('DrawInstance__12CCompartmentR12CDrawContextPPv')
            self.assertEqual([c[1:] for c in calls if c[0] == 'bin'], [
                (3, MODEL, OBJ, MODEL, 0, submit),
                (8, 25, OBJ, MODEL + 512, 1, submit),
                (9, 9, OBJ, TEXTURE, NODE + 16, instance)
            ])

    def test_decal_recycling(self):
        def acquire(r, full):
            r.wr(OBJ + 60, 256 if full else 0, TABLE, TABLE + 32)
            r.wr(TABLE + 4, LIST, 0, FILE)
            r.wr(TABLE + 20, LIST + 16, 0, FILE)
            r.wr(FILE + 8, HEADER)
            r.wr(HEADER, DEF)
            r.wr(DEF + 8, CRC)

            # At capacity, the second set is larger. Recycle its oldest member
            # even though the requested resource belongs to the first set.
            for head, base, count in ((LIST, NODE + 0x4000, 96), (LIST + 16, NODE, 160)):
                if not full:
                    r.wr(head, head, head)
                    continue
                r.wr(head, base, base + (count - 1) * 64)
                for i in range(count):
                    item = base + i * 64
                    r.wr(item, item + 64 if i + 1 < count else head, item - 64 if i else head)
            trace(r, '__builtin_new', 1, OTHER)
            trace(r, '__builtin_delete', 1)
            r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
            result = r.call('AcquireDecal__13CDecalManageri', OBJ, CRC)
            return result, r.rd(OBJ + 60), r.rf(result + 48, 1), r.rd(result + 52), r.trace

        for full in (True, False):
            ptr, count, fade, owner, calls = self.check('decal_acquire', acquire, full)
            self.assertEqual((ptr, count, fade, owner), (OTHER + 8, 256 if full else 1, (-1,), TABLE))
            self.assertEqual(('__builtin_delete', NODE) in calls, full)

    def test_glare_resource(self):
        def init(r, near, far, inner, outer):
            r.wr(FILE + 8, HEADER)
            r.wr(HEADER, 0, DEF, 0, DEF + 16, DEF + 32, DEF + 48, DEF + 64)
            r.wr(DEF + 8, TEXTURE)
            for i, x in enumerate((near, far, inner, outer), 1):
                r.wf(DEF + 16 * i + 8, x)
            r.wr(SHAPE + 20, 48)
            angles = []

            def cosine():
                angles.append(r.fr(1))
                r.fw(1, math.cos(angles[-1]))

            r.at('cosf', cosine)
            trace(r, 'TLT_LoadFromRepository__FPCcPiPb', 1, SHAPE)
            trace(r, 'SwapShape__Q24EAGL3TARPC5SHAPE', 2)
            trace(r, 'SetClampMode__Q24EAGL3TARQ24EAGL9ClampMode', 2)
            r.call('Init__14CGlareResourceP24LevelFileContentsStruct_', OBJ, FILE)
            values = tuple(r.rf(DEF + 16 * i + 8, 1)[0] for i in range(1, 5))
            return r.rd(OBJ + 88), r.trace, angles, values

        # The end comparison uses the original signed start, even after the write.
        fades = (
            (0, 0, (0, 0)), (0, -1, (0, -1)), (5, 2, (5, 6)), (5, 5, (5, 6)),
            (5, 8, (5, 8)), (-5, 2, (5, 2)), (-5, -6, (5, 6)),
        )
        cones = (
            (0, 0, ()), (0, 15, (0, 15)), (15, 0, (15, 45)), (15, 10, (15, 45)),
            (15, 15, (15, 45)), (-1, 0, (0, 30)), (89, 95, (89, 95)),
            (90, 0, (0, 30)), (95, 20, (0, 20)),
        )
        for near, far, distances in fades:
            for inner, outer, degrees in cones:
                with self.subTest(near=near, far=far, inner=inner, outer=outer):
                    ptr, calls, angles, values = self.check(
                        'game_glare_resource', init, near, far, inner, outer)
                    self.assertEqual(ptr, FILE)
                    self.assertEqual(calls, [
                        ('TLT_LoadFromRepository__FPCcPiPb', TEXTURE),
                        ('SwapShape__Q24EAGL3TARPC5SHAPE', OBJ, SHAPE + 48),
                        ('SetClampMode__Q24EAGL3TARQ24EAGL9ClampMode', OBJ, 0),
                    ])
                    self.assertEqual(values[:2], distances)
                    self.assertEqual(len(angles), len(degrees))
                    if not degrees:
                        self.assertEqual(values[2:], (0, 0))
                    for angle, arg, stored in zip(degrees, angles, values[2:]):
                        self.assertAlmostEqual(arg, math.radians(angle), places=6)
                        self.assertAlmostEqual(stored, math.cos(arg), places=6)

    def test_glare_sphere(self):
        def visible(r):
            r.wf(OBJ + 64, 2, -3, 1)
            r.wr(OBJ + 84, DEF)
            r.wr(DEF + 88, FILE)
            r.wr(FILE + 8, HEADER)
            r.wr(HEADER + 8, OTHER)
            r.wf(OTHER + 8, 5)
            trace(r, 'Get__Q24EAGL6Device', 0, NODE)
            trace(r, 'GetCurrentRenderContext__CQ24EAGL6Device', 1, CTX)
            trace(r, 'GetCurrentViewPort__CQ24EAGL17RenderContextBase', 1, CAMERA)

            def test():
                r.tracecall('sphere', r.rr(3), r.rf(r.rr(4)), r.fr(1))
                return 1

            r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
            r.at('IsSphereInView__Q24EAGL8ViewPortRC6COORD3f', test)
            return r.call('IsVisible__C6CGlareR12CDrawContext', OBJ, CTX), r.trace[-1]

        self.assertEqual(self.check('game_glare_visible', visible), (1, ('sphere', CAMERA, (2, -3, 1), 5)))

    def test_decal_contact(self):
        def place(r, reverse):
            r.wr(OBJ + 52, TABLE)
            r.wr(TABLE + 12, FILE)
            r.wr(FILE + 8, HEADER)
            for index, value in enumerate([2, 3, -1, 1, 0.25], 2):
                r.wr(HEADER + 4 * index, DEF + 16 * index)
                r.wf(DEF + 16 * index + 8, value)
            r.wf(NODE, 0, 0, 1, 1, 10, 20, 30, 1)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)

            def random(value):
                def generate():
                    r.tracecall('range', r.fr(1), r.fr(2))
                    r.fw(1, value)
                return generate

            r.at('MathFunRandomRealSigned__Fff', random(0))
            r.at('MathFunRandomReal__Fff', random(1))
            # A zero spin leaves the constructed contact frame unchanged.
            trace(r, 'BuildRotZ__7CMatrixf')
            trace(r, 'Multiply__7CMatrixRC7CMatrixT1')
            r.call('InitDecalFromCollision__13CDecalManagerR5DecalPC12SClsnContactb',
                   TABLE, OBJ, NODE, reverse)
            return r.rf(OBJ, 12), r.trace

        for reverse in (False, True):
            positions, calls = self.check('decal_contact', place, reverse)
            self.assertIn(('range', -0.25, 0.25), calls)
            self.assertIn(('range', 1, 1), calls)
            self.assertEqual(set(positions[0::3]), {8, 12})
            self.assertEqual(set(positions[1::3]), {17, 23})
            self.assertAlmostEqual(positions[2], 30 + (-0.005 if reverse else 0.005), places=5)

    def test_mesh_particle_draw(self):
        def draw(r):
            r.wr(CTX + 192, OTHER)
            r.wr(TABLE, OBJ)
            r.wr(OBJ + 212, LIST, DEF)
            r.wr(DEF + 12, MODEL)
            r.wr(MODEL, HEADER)
            r.wr(HEADER + 32, 1, 2)
            r.wr(LIST, NODE, NODE)
            r.wr(NODE, LIST, LIST)
            r.wf(NODE + 16, 10, 20, 30)
            r.wf(NODE + 80, 0.25, 0.5, 0.75)
            r.wf(NODE + 120, 2)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)

            def draw_part():
                model = r.rd(CTX + 192)
                r.tracecall('part', r.rd(r.rr(4) + 12), r.rf(model, 1), r.rf(model + 48))

            r.at('SetFromEuler__11CQuaternionfff',
                 lambda: r.tracecall('angles', r.fr(1), r.fr(2), r.fr(3)))
            r.at('GetMatrix__C11CQuaternionR7CMatrix',
                 lambda: r.wf(r.rr(4), *[int(i % 5 == 0) for i in range(16)]))
            r.at('DrawMesh__11CStaticMeshR12CDrawContextPPv', draw_part)
            r.call('DrawParticles__18MeshParticleSystemR12CDrawContextPPv', CTX, TABLE)
            return r.trace, r.rd(CTX + 192)

        self.assertEqual(self.check('meshparticle_draw_particles', draw), ([
            ('angles', 0.25, 0.5, 0.75),
            ('part', 0, (2,), (10, 20, 30)),
            ('part', 1, (2,), (10, 20, 30))
        ], OTHER))

    def test_quaternion_product_and_rotation(self):
        def product(r):
            r.wf(OBJ, 0, 1, 0, 0)
            r.wf(OTHER, 0, 0, 1, 0)
            r.call('Multiply__11CQuaternionT0', OBJ, OTHER)
            return r.rf(OBJ, 4)

        def rotation(r):
            r.wf(OBJ, 0, 0, 0, 1)
            r.wf(OTHER, 1, 2, 3, 9)
            r.call('Rotate__11CQuaternionR8CVector3RC8CVector3', OBJ, OTHER, OTHER)
            return r.rf(OTHER, 4)

        self.assertEqual(self.check('quaternion_product', product), (0, 0, 0, 1))
        self.assertEqual(self.check('quaternion_rotate', rotation), (-1, -2, 3, 9))

    def test_decal_submission(self):
        from struct import pack, unpack
        from unicorn import UC_HOOK_MEM_WRITE

        def render(r, fog):
            fifo = 0xCC008000
            stream = []
            r.u.mem_map(fifo, 4096)

            def write(u, access, address, size, value, data):
                stream.append(unpack('>f', pack('>I', value & 0xffffffff))[0])

            r.u.hook_add(UC_HOOK_MEM_WRITE, write, begin=fifo, end=fifo + 3)
            r.wr(TABLE, OBJ)
            r.wr(OBJ + 64, DEF, DEF + 32)
            r.wr(DEF + 4, OTHER, 0)
            r.wr(OTHER, OTHER, OTHER)
            r.wr(DEF + 20, LIST, TEXTURE)
            r.wr(LIST, NODE, NODE)
            r.wr(NODE, LIST, LIST)
            r.wf(NODE + 8, *range(12))
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            for symbol in (
                'GetSlot__7CMatrixUi', 'SetCullEnable__Q24EAGL12GeoPrimStateb',
                'BuildMatrix__Q24EAGL9TransformPC7MATRIX4',
                'PrependMatrix__Q24EAGL9TransformPC7MATRIX4',
                'Transpose__Q24EAGL9TransformRCQ24EAGL9TransformRQ24EAGL9Transform',
                'GXLoadPosMtxImm', 'GXSetCurrentMtx', 'GXSetNumChans', 'GXSetChanCtrl',
                'GXSetChanAmbColor', 'GXSetChanMatColor',
                'SetPS2StyleOverBright__Q24EAGL8TevStagebT1',
                'Use__CQ24EAGL21GeoPrimStateExtension',
                'SetCurrentVertex__Q24EAGL21GeoPrimStateExtensionUiUi',
                'SetAttributeFormat__Q24EAGL21GeoPrimStateExtensioni7_GXAttr10_GXCompCnt11_GXCompTypeUc',
                'SetTexCoordGen__Q24EAGL12TARExtension13_GXTexCoordID13_GXTexGenType12_GXTexGenSrcUiUcUi',
                'SetNumTexGens__Q24EAGL12TARExtensioni', 'ResetToDefault__Q24EAGL8TevStage',
                'SetNumActiveStages__Q24EAGL8TevStageUc', 'SetColourIn__Q24EAGL8TevStage14_GXTevColorArgN31',
                'SetAlphaIn__Q24EAGL8TevStage14_GXTevAlphaArgN31', 'SetHardware__Q24EAGL8TevStage'
            ):
                trace(r, symbol)
            trace(r, 'GetState__Q24EAGL12DrawTextured', 1, ROOT)
            trace(r, 'Get__Q24EAGL6Device', 0, MODEL)
            trace(r, 'GetCurrentRenderContext__CQ24EAGL6Device', 1, CTX)
            r.at('GetFogEnable__CQ24EAGL26RenderContextExtensionBaseRb', lambda: r.wr(r.rr(4), fog))
            trace(r, 'SetFogEnable__Q24EAGL26RenderContextExtensionBaseb', 2)
            trace(r, 'Use__Q24EAGL3TAR', 1)
            trace(r, 'GXBegin', 3)
            r.call('ExecuteDraw__13CDecalManagerR12CDrawContextPPv', CTX, TABLE)
            return r.trace, stream

        for fog in (False, True):
            calls, stream = self.check('decal_execute', render, fog)
            self.assertEqual(calls[-1], ('GXBegin', 128, 0, 4))
            self.assertEqual([args[1] for args in calls if args[0] == 'Use__Q24EAGL3TAR'], [TEXTURE])
            self.assertEqual(('SetFogEnable__Q24EAGL26RenderContextExtensionBaseb', CTX + 16, 0) in calls, fog)
            self.assertEqual(stream, [0, 1, 2, 0, 0, 6, 7, 8, 1, 0, 9, 10, 11, 1, 1, 3, 4, 5, 0, 1])

    def test_animated_texture_settings(self):
        def settings(r, found):
            r.wr(addr('_9AnimShape.ms_initMap') + 4, TABLE, 1)
            r.wr(TABLE, 0, NODE, NODE, NODE)
            r.wr(NODE, 1, TABLE, 0, 0, CRC)
            trace(r, 'FindFromCRC__9AnimShapei', 1, OBJ if found else 0)
            r.fw(1, 24.0)
            r.call('InitByCRC__9AnimShapeiQ29AnimShape6EStatef', CRC, 79)
            return r.rd(NODE + 20), r.rf(NODE + 24, 1), memory(r, OBJ + 5, 1), r.rf(OBJ + 20, 2)

        for found in (False, True):
            self.assertEqual(self.check('anim_texture', settings, found),
                             (79, (24,), b'O' if found else b'\0', (24, -1) if found else (0, 0)))
