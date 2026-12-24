"""Isolated PowerPC exercises of GR8E69 object factories with stubbed dependencies."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

FACTORY, LEVEL, DEF, POOL, DATA, EXTRA, VT, TEXT = [0x10100000 + n * 0x10000 for n in range(8)]
OBJ = POOL + 16
ANIM = '__18CAnimObjectFactory'
ARG = 'P24LevelFileContentsStruct_'
RECORD = ANIM + ARG + 'P11CAnimObjDef'
COLLISION = 'LoadCollisionData' + RECORD + 'b'
TEXTURES = 'LoadTextures' + ANIM + ARG + 'UiRQ34EALA8Resourcet7Pointer1ZQ34EALA9Character4Mesh'
NEXT = 'TLT_FindNextResourceByType__F13TLTResourceID' + ARG
REPOSITORY = 'TLT_LoadFromRepository__FPCcPiPb'
CHECK = 'CheckRecycleThreshold__18CGameObjectFactory'
DEBUG = 'DebugMsg__FPCce'
COMPARE = 'CompareObjectDefinitions__FPCvT0'
STATIC_COMPARE = 'CompareStaticObjectDefinitions__FPCvT0'


def field(index, level=LEVEL):
    return level + 0x400 + 32 * index


def level_data(r, level=LEVEL):
    r.wr(level + 8, level + 16)
    r.wr(level + 16, *(field(i, level) for i in range(60)))


def resources(r, tables):
    def find():
        kind, prev = r.rr(3), r.rr(4)
        values = tables.get(kind, [])
        i = values.index(prev) + 1 if prev else 0
        r.tracecall('next', kind, prev)
        return values[i] if i < len(values) else 0

    r.at(NEXT, find)
    r.string_stubs()
    r.at('strcasecmp', lambda: int(r.text(r.rr(3)).lower() != r.text(r.rr(4)).lower()))


def pool(r, base, full):
    r.wr(base, 1, int(full), 0, 0x2400, POOL, 8)
    trace(r, CHECK, 1)
    trace(r, DEBUG, 1)
    trace(r, 'memset', 3, OBJ)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SceneFactories(unittest.TestCase):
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
        self.assertEqual(run(Run(), *args), run(Run(path), *args))

    def test_search_order(self):
        def run(r, animated):
            name = COMPARE if animated else STATIC_COMPARE
            offset = 52 if animated else 44
            r.wr(DEF + offset, 1)
            r.wr(DEF + 64, 4)
            for key, variant in ((-1, 3), (1, 3), (1, 4), (1, 5), (2, 1)):
                r.wr(DATA + offset, key)
                r.wr(DATA + 64, variant)
                result = r.call(name, DATA, DEF)
                order = key - 1 if animated or key != 1 else variant - 4
                self.assertEqual(result, 0xffffffff if order < 0 else int(order > 0))

        self.check('AnimFactoryCompare', run, True)
        self.check('StaticFactoryAllocate', run, False)

    def test_static_pool_and_retry(self):
        def run(r, flags, name, ctor, full=False, retry=False, missing=False):
            level_data(r)
            base = addr('_20CStaticObjectFactory.m_' + name + 'ObjectFactory')
            pool(r, base, full)
            r.wr(addr('g_pStaticObjectTemplates'), DEF)
            r.wr(addr('g_numTemplates'), 2)
            r.wr(DEF + 48, flags, DATA, LEVEL)
            r.wr(DATA + 4, 2, 3, 1)
            r.wr(DEF + 68, *range(1, 10))
            r.wf(DEF + 104, 1.25)
            r.wr(DEF + 108, 42)
            r.wr(field(2) + 8, int(name == 'Tank'))
            r.wr(field(18) + 8, int(name == 'Thrown'))
            keys = []

            def lookup():
                keys.append((r.rd(r.rr(3) + 44), r.rd(r.rr(3) + 64)))
                self.assertEqual((r.rr(4), r.rr(5), r.rr(6), r.rr(7)), (DEF, 2, 112, addr(STATIC_COMPARE)))
                return 0 if missing and len(keys) == 1 else DEF

            def destroy():
                r.tracecall('destroy')
                if retry:
                    r.wr(base + 4, 0)

            r.at('bsearch', lookup)
            r.at('DestroyOldestDumpObject__Fv', destroy)
            trace(r, ctor, 1, OBJ)
            trace(r, 'ptr__14CAnyStaticMesh')
            trace(r, 'numFrames__C14CAnyStaticMesh', 1, 5)
            trace(r, 'ticksPerFrame__C14CAnyStaticMesh', 1, 6)
            motion = 'InitMotionProperties__13CStaticObjectP11CStaticMeshiiiiiP11MotionFrame'
            trace(r, motion, 8)
            trace(r, 'InitAim__13CStaticObjectbf', 2)
            result = r.call('AllocateStaticObject__20CStaticObjectFactoryiiP10PickupInfo', 123, int(missing), EXTRA)
            self.assertEqual(keys, [(123, 1), (0x27d935a1, 0xffffffff)] if missing else [(123, 0)])
            self.assertEqual(r.trace.count((CHECK, base)), 2 if full and name == 'Static' else 1)
            self.assertEqual(result, 0 if full and not retry else OBJ)
            if result:
                self.assertEqual((r.rd(POOL + 4), r.rd(POOL + 8), r.rd(OBJ + 56)), (OBJ + 56, 9, POOL))
                self.assertEqual(r.rd(OBJ + 0x2f0), 42)
                self.assertIn((motion, OBJ, DEF + 4, 5, 6, 3, 2, 1, DATA + 16), r.trace)
                if flags == 4:
                    self.assertEqual(r.rd(OBJ + 0x350), LEVEL)
            return r.trace, memory(r, POOL, 0x400), memory(r, EXTRA, 36)

        for args in [(0, 'Static', '__13CStaticObject', True, True, True),
                     (0, 'Static', '__13CStaticObject', True), (8, 'Tank', '__11CTankObject'),
                     (8, 'Hier', '__11CHierObject'), (24, 'HierAnim', '__15CHierAnimObject'),
                     (1, 'Attach', '__17CAttachableObject'), (4, 'Thrown', '__13CThrownObject'),
                     (4, 'RecycledThrown', '__13CThrownObject')]:
            with self.subTest(args=args):
                self.check('StaticFactoryAllocate', run, *args)

    def test_animated_pool_and_binding(self):
        def run(r, kind, key=123, radius=0, full=False):
            level_data(r)
            base = FACTORY + (48, 16, 80, 112, 16)[kind]
            pool(r, base, full)
            r.wr(FACTORY, DEF, 1)
            r.wf(DEF + 44, 1.5)
            r.wr(DEF + 48, 1)
            r.wf(DEF + 56, radius, 4, 5)
            r.wr(DEF + 68, LEVEL)
            for i in range(15, 20):
                r.wr(field(i) + 8, i)
            r.wr(OBJ, VT)
            r.slot(VT, 712, lambda: r.tracecall('init', r.rr(3)))
            r.slot(VT, 240, lambda: r.tracecall('collision', r.rr(4)))
            trace(r, 'bsearch', 5, DEF if key else 0)
            trace(r, '_._11CAnimObjDef', 2)
            trace(r, 'GetBotMem__Fv', 0, OBJ)
            ctor = ('__11CAnimObject', '__14CSoldierObject', '__19CPlayerWeaponObject',
                    '__15CAnimatedPlayer', '__10CBotObject')[kind]
            trace(r, ctor, 1, OBJ)
            trace(r, 'InitProperties__19CPlayerWeaponObject' + ARG, 2)
            for method, owner in (('BindMesh', '11CAnimObject'), ('BindHeadMesh', '14CSoldierObject')):
                trace(r, method + '__' + owner + 'GQ34EALA8Resourcet7Pointer1ZQ34EALA9Character4Mesh', 2)
            trace(r, 'BindLocationCollision__11CAnimObjectPQ34EALA9Character13CollisionData', 2)
            trace(r, 'AttachMesh__14CSoldierObjectP11CStaticMeshPci', 4)
            trace(r, 'SetHelmetOffset__14CSoldierObjectRC8CVector3', 2)
            trace(r, 'AllocateSphereVolume__Fv', 0, DATA)
            r.wr(DATA, VT)
            r.slot(VT, 152, lambda: r.tracecall('radius', r.fr(1)))
            for which in ('Local', 'World'):
                trace(r, 'Set' + which + 'BoundingVolume__11CAnimObjectQ210ISceneNode11EVolumeTypeP7IVolume', 3)
            result = r.call('AllocateObject' + ANIM + 'Ui12EObjectClass', FACTORY, key, kind)
            self.assertEqual(result, OBJ if key == 123 and not full else 0)
            if result:
                self.assertIn(('init', OBJ), r.trace)
                self.assertEqual(r.rf(OBJ + 76, 1), (1.5,))
                self.assertEqual(r.rd(OBJ + 80), 1)
                if kind == 4:
                    self.assertEqual(r.rd(addr('g_NumBotsCreated')), 1)
                else:
                    self.assertEqual((r.rd(OBJ + 60), r.rd(POOL + 4)), (POOL, OBJ + 60))
                if kind in (1, 4):
                    self.assertEqual(r.rd(OBJ + 0x1058), 18)
                    self.assertAlmostEqual(r.rf(OBJ + 0x105c, 1)[0], 0.17)
                if kind == 0:
                    self.assertIn(('collision', 26 if radius else 0xffffffff), r.trace)
                    if radius:
                        self.assertEqual(r.rf(DATA + 16), (0, 4, 5))
            return r.trace, memory(r, OBJ, 0x1084)

        for args in [(i,) for i in range(5)] + [(0, 123, 3), (1, 0), (1, 123, 0, True),
                                               (0, 0xa55dda2d), (1, 0x9d4e6449), (3, 0x83674487)]:
            with self.subTest(args=args):
                self.check('AnimFactoryAllocate', run, *args)

    def test_factory_setup(self):
        def run(r, populated):
            level_data(r)
            limits = (15, 5, 6)
            tables = {27: [LEVEL]}
            if populated:
                limits = (17, 8, 9)
                for index, value in zip((46, 56, 57), limits):
                    r.wr(field(index) + 8, value)
                tables.update({22: [DATA], 23: [DATA + 4], 33: [DATA + 8], 24: [EXTRA], 10: [EXTRA]})
                level_data(r, EXTRA)
                r.wr(field(1, EXTRA) + 8, TEXT)
                r.cstring(TEXT, 'thing.MSH')
            resources(r, tables)
            r.wr(addr('g_aigAIFilterGlobalObject') + 16, 0x2400)
            trace(r, 'DWI_alloc', 3, DEF - 8)
            for name in ('InitAnimObject', 'InitLightAnimObject', 'InitPlayerWeapon'):
                trace(r, name + ANIM + ARG + 'i', 3)
            trace(r, 'qsort', 4)
            init = 'Init__18CGameObjectFactoryiif'
            trace(r, init, 3, 1)
            r.at('Load__Q34EALA9Character5StatePCc', lambda: r.wr(r.rr(3), 0))
            trace(r, 'sprintf', 3)
            trace(r, 'ReleaseDynamicLoaders' + ANIM, 1)
            r.call('Init' + ANIM, FACTORY)
            count = 3 if populated else 0
            self.assertEqual(r.rd(FACTORY + 4), count)
            self.assertEqual(r.rd(addr('g_staticObjCount')), int(populated))
            self.assertIn(('qsort', DEF if populated else 0, count, 96, addr(COMPARE)), r.trace)
            if populated:
                self.assertEqual(r.rd(DEF - 8), 3)
                for i in range(3):
                    self.assertEqual(r.rf(DEF + i * 96 + 44, 1), (1.0,))
            self.assertEqual([t[1:] for t in r.trace if t[0] == init],
                             [(FACTORY + offset, size, count) for offset, size, count in
                              zip((16, 48, 80, 112), (0x2400, 736, 1096, 0x2400), limits + (4,))])
            return r.trace, memory(r, DEF, 288)

        for populated in (True, False):
            self.check('AnimFactorySetup', run, populated)

    def test_factory_shutdown(self):
        def run(r):
            r.wr(FACTORY, DEF, 2)
            r.wr(DEF - 8, 2)
            r.wr(DEF + 4, EXTRA)
            r.wr(EXTRA + 24, VT)
            r.wr(DEF + 76, DATA, DATA)
            r.wr(DATA, 3)
            r.slot(VT, 8, lambda: r.tracecall('helmet', r.rr(3), r.rr(4)))
            trace(r, 'UnloadAll__Q34EALA9Character5State')
            trace(r, 'Shutdown__18CGameObjectFactory', 1)
            trace(r, '_._11CAnimObjDef', 2)
            trace(r, '__builtin_vec_delete', 1)
            r.call('Shutdown' + ANIM, FACTORY)
            self.assertEqual(r.rd(FACTORY), 0)
            self.assertEqual(r.rd(DATA), 1)
            self.assertEqual(r.trace[-4:], [('helmet', EXTRA, 3), ('_._11CAnimObjDef', DEF + 96, 0),
                                            ('_._11CAnimObjDef', DEF, 0), ('__builtin_vec_delete', DEF - 8)])
            return r.trace, memory(r, DEF, 192)

        self.check('AnimFactoryShutdown', run)

    def test_light_definition(self):
        def run(r, scale, present):
            level_data(r)
            r.wr(FACTORY, DEF - 96)
            r.wr(field(3) + 8, 42)
            r.wr(field(7) + 4, 3, TEXT, 0, TEXT + 8)
            r.wr(field(9) + 4, present, 7)
            for i, value in [(8, scale), (10, 4), (11, 5), (12, 6)]:
                r.wr(field(i) + 4, present)
                r.wf(field(i) + 8, value)
            r.wr(DATA, 1)
            r.wr(EXTRA, 1)
            r.at('Alloc__Q34EALA9Character12SkeletonDataPCc', lambda: r.wr(r.rr(3), DATA))
            r.at('Alloc__Q34EALA9Character4MeshPCcb', lambda: r.wr(r.rr(3), EXTRA))
            trace(r, TEXTURES, 4)
            trace(r, COLLISION, 4)
            hide = 'Hide__Q34EALA9Character4MeshPCc'
            trace(r, hide, 2)
            r.call('InitLightAnimObject' + ANIM + ARG + 'i', FACTORY, LEVEL, 1)
            self.assertEqual(r.rd(DEF + 52), 42)
            self.assertEqual(r.rd(DEF + 48), 7 if present else 0)
            self.assertEqual(r.rf(DEF + 56), (4, 6, 5) if present else (0, 0, 0))
            self.assertEqual(r.rf(DEF + 44, 1), (scale if present and scale > 0 else 1,))
            self.assertEqual(r.trace, [(TEXTURES, FACTORY, LEVEL, 2, DEF + 76), (COLLISION, FACTORY, LEVEL, DEF, 1),
                                       (hide, EXTRA, TEXT), (hide, EXTRA, TEXT + 8)])
            return r.trace, memory(r, DEF, 96), r.rd(DATA), r.rd(EXTRA)

        for scale, present in ((2, 1), (-2, 1), (2, 0)):
            self.check('AnimFactoryLight', run, scale, present)

    def test_collision_difficulty_and_cache(self):
        from unicorn import UC_HOOK_MEM_READ

        def run(r, light, multi, difficulty, missing, cached, expected):
            level_data(r)
            for i, index in enumerate((5, 6, 4) if light else (12, 13, 11)):
                r.wr(field(index) + 8, 0 if missing == i else TEXT + i)
            r.wr(addr('g_bInMultiplayerMode'), multi)
            r.wr(DEF + 40, 0xdeadbeef)
            trace(r, 'Get_currentDifficulty__C13CGameSettings', 1, difficulty)
            trace(r, DEBUG, 1)

            def load():
                r.tracecall('load', r.rr(3))
                r.wr(r.rr(4), 80)
                r.wr(r.rr(5), cached)
                return DATA

            def stream():
                r.wr(r.rr(3), VT, r.rr(4), r.rr(5), 0)
                return r.rr(3)

            r.at(REPOSITORY, load)
            r.at('__Q29Serialize2InPcUi', stream)
            r.wr(DATA, 0x00000300)
            trace(r, '__builtin_new', 1, EXTRA)
            trace(r, '__builtin_delete', 1)
            trace(r, 'size_of__Q34EALA9Character13CollisionDataUc', 1, 48)
            r.slot(VT, 32, lambda: r.tracecall('start', r.rr(4), r.rr(5), r.rr(6)))
            r.slot(VT, 40, lambda: r.tracecall('finish', r.rr(4)))
            trace(r, 'DoSerialize__Q34EALA9Character13CollisionDataRQ29Serialize3Any', 2)
            table_reads = []
            r.u.hook_add(UC_HOOK_MEM_READ,
                         lambda uc, access, address, size, value, user_data: table_reads.append(size),
                         begin=LEVEL + 8, end=LEVEL + 8)
            r.call(COLLISION, FACTORY, LEVEL, DEF, light)
            # Initial hard-slot check, single-player lookup, then an optional hard fallback.
            reads = 1
            if not multi and missing != 2:
                reads += 1
                if (difficulty, missing) in ((1, 0), (2, 1)):
                    reads += 1
            self.assertEqual(table_reads, [4] * reads)
            self.assertEqual(r.rd(DEF + 40), 0 if expected is None else DATA)
            self.assertEqual([t for t in r.trace if t[0] == 'load'],
                             [] if expected is None else [('load', TEXT + expected)])
            if not cached and expected is not None:
                self.assertIn(('start', DATA, 48, 4), r.trace)
                self.assertIn(('finish', DATA), r.trace)
            return r.trace

        for case in [(0, 0, 1, None, 1, 0), (1, 0, 2, None, 0, 1), (1, 0, 3, None, 1, 2),
                     (0, 0, 2, 1, 1, 2), (0, 0, 8, None, 0, 2), (1, 1, 2, None, 1, 0),
                     (1, 0, 1, 0, 0, 2), (0, 1, 3, 2, 1, None), (1, 0, 1, 2, 1, None)]:
            with self.subTest(case=case):
                self.check('AnimFactoryCollision', run, *case)

    def test_helmet_selection(self):
        def run(r, helmet, which, cached):
            r.wr(FACTORY, DEF)
            level_data(r)
            r.wr(field(7) + 8, TEXT if helmet else 0)
            for i, x in ((8, 3), (9, -4), (10, 7), (23, 2)):
                r.wr(field(i) + 4, 1)
                r.wf(field(i) + 8, x)
            entries = [EXTRA + i * 4096 for i in range(3)]
            for i, suffix in enumerate(('.MSH', '.bin', '.msh')):
                level_data(r, entries[i])
                r.wr(field(1, entries[i]) + 8, TEXT + 16 * (i + 1))
                r.cstring(TEXT + 16 * (i + 1), 'mesh' + suffix)
            resources(r, {24: entries})
            r.wr(addr('g_cheats') + 24, int(which > 0))
            r.wr(addr('g_staticObjCount'), 3)
            r.at('MathFunRandomI64__Fxx', lambda: r.rw(4, which))
            for name in ('LoadSkeleton', 'LoadBody', 'LoadHead'):
                trace(r, name + RECORD, 3)
            trace(r, TEXTURES, 4)
            trace(r, COLLISION, 4)

            def load():
                r.tracecall('load', r.rr(3))
                r.wr(r.rr(4), 80)
                r.wr(r.rr(5), cached)
                return DATA

            r.at(REPOSITORY, load)
            trace(r, 'DWI_alloc', 3, OBJ)
            ctor = '__11CStaticMeshP10StaticMeshb'
            trace(r, ctor, 3, OBJ)
            r.call('InitAnimObject' + ANIM + ARG + 'i', FACTORY, LEVEL, 0)
            self.assertEqual(r.rd(DEF + 4), OBJ if helmet else 0)
            self.assertEqual(r.rf(DEF + 16), (3, -4, 7))
            self.assertEqual(r.rf(DEF + 44, 1), (2,))
            if helmet:
                self.assertIn(('load', TEXT + {1: 16, 2: 48}.get(which, 0)), r.trace)
                self.assertIn((ctor, OBJ, DATA, 1 - cached), r.trace)
            return r.trace, memory(r, DEF, 96)

        for case in [(False, 0, 0), (True, 0, 1), (True, 1, 1), (True, 2, 0), (True, 3, 0)]:
            with self.subTest(case=case):
                self.check('AnimFactoryInit', run, *case)
