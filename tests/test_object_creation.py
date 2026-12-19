"""Isolated original/native PowerPC checks for objcreate.cpp with stubbed services."""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

TRIGGER, NODE, VT, GO, SCRIPT, CHILD, PROFILE, BOX, WORLD, MESH, VOL_VT = [
    0x10100000 + i * 0x10000 for i in range(11)
]
NEW = '__nw__17BSGO_DestructableUi'
ALLOC = 'AllocateStaticObject__20CStaticObjectFactoryiiP10PickupInfo'
CREATE = 'CreateBSObject__FPCcPP8BSObjectP10BSGO_BasicP13TriggerObjectPPv'
EVENT = 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b'
WEAPON = 'AddWeapon__11CTankObjectii'
PROXIMITY = 'ForceUpdateProximityTriggerStatus__FP10BSGO_Basicb'


def services(r, child=True, shape=0):
    r.wr(NODE, VT)
    r.wr(addr('_7CMatrix.s_ClassInit'), 1)
    r.at('GetMatrix__C13TriggerObjectR7CMatrix', lambda: r.tracecall('matrix', r.rr(3)))
    r.at('GetChildScript__C13TriggerObject', lambda: CHILD if child else 0)
    r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 1, 2, 3))
    r.at('DebugMsg__FPCce', lambda: r.tracecall('debug', r.text(r.rr(3)), r.rr(4), r.rr(5), r.rr(6)))
    trace(r, NEW, 1, GO)
    trace(r, '__nw__9BSGO_TankUi', 1, GO)
    trace(r, 'AddObjectToList__FP10BSGO_BasicPP10BSGO_Basic', 2)
    trace(r, 'Add__6CSceneR10ISceneNodeP10ISceneNode', 3)
    trace(r, 'AddObserver__8ISubjectP9IObserver', 2)
    trace(r, PROXIMITY, 2)
    trace(r, EVENT, 5)
    trace(r, ALLOC, 3, NODE)
    r.slot(VT, 568, lambda: r.tracecall('transform', r.rr(3)))
    r.slot(VT, 712, lambda: r.tracecall('init', r.rr(3)))
    r.slot(VT, 720, lambda: r.tracecall('script', r.rr(4)))
    r.slot(VT, 240, lambda: r.tracecall('collision', r.rr(4)))

    def script():
        r.tracecall('create', *(r.rr(i) for i in range(3, 8)))
        r.wr(r.rr(4), SCRIPT)
        return 1

    def integer():
        key = r.text(r.rr(4))
        r.tracecall('int', key)
        return {'ProximityType': shape, 'HitPoints': 37}[key]

    r.at(CREATE, script)
    r.at('GetInt__C13TriggerObjectPCc', integer)


def box_setup(r):
    boxes = iter((BOX, WORLD))
    r.wr(NODE + 76, MESH)
    r.at('AllocateBoxVolume__Fv', lambda: next(boxes))
    r.at('sqrtf', lambda: r.fw(1, math.sqrt(r.fr(1))))

    def basis():
        r.wf(r.rr(4), 2, 0, 0)
        r.wf(r.rr(5), 0, 3, 0)
        r.wf(r.rr(6), 0, 0, 4)

    r.at('GetBasis__C11CStaticMeshR8CVector3N21', basis)
    r.at('GetCenter__C11CStaticMeshR8CVector3', lambda: r.wf(r.rr(4), 7, 8, 9))
    for scope in ('Local', 'World'):
        trace(r, 'Set' + scope + 'BoundingVolume__13CStaticObjectQ210ISceneNode11EVolumeTypeP7IVolume', 3)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class ObjectCreation(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, run, *args):
        path = native('scene_ObjCreate' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        original = run(Run(), *args)
        self.assertEqual(original, run(Run(path), *args))
        return original

    def test_spawn_queue(self):
        def run(r, head, tail):
            queue = addr('g_pGermanCreationQueue')
            end = addr('g_iGermanCreationQueueTailIndex')
            spawned = addr('g_iNumberOfEnemiesSpawned')
            count = addr('g_iNumGermansQueuedThisFrame')
            r.wr(addr('g_iGermanCreationQueueHeadIndex'), head)
            r.wr(end, tail)
            r.wr(spawned, 20)
            r.wr(count, 4)
            r.call('QueueCreateGerman__FP13TriggerObjectii', TRIGGER, 89, 91)
            entry = [r.rd(queue + 16 * tail + n) for n in range(0, 16, 4)]
            return r.rd(end), r.rd(spawned), r.rd(count), entry

        for head, tail in ((0, 1), (4, 14), (5, 4), (0, 14)):
            after = (tail + 1) % 15
            full = head == after
            self.assertEqual(self.check('QueueGerman', run, head, tail),
                             (tail if full else after, 20 - full, 5,
                              [0, 0xFFFFFFFF, 0, 0] if full else [TRIGGER, 89, 91, 0]))

    def test_player(self):
        def run(r, multi):
            services(r)
            r.wr(addr('g_pPlayers') + 4, NODE)
            r.wr(addr('g_bInMultiplayerMode'), multi)
            r.wr(addr('g_GameSettings'), PROFILE)
            r.u.mem_write(PROFILE + 0x32020 + 2 * 20 + 4 + 13, b'\x55')
            r.slot(VT, 704, lambda: 2)
            r.slot(VT, 712, lambda: r.tracecall('script', r.rr(4)))
            trace(r, 'InitAI__13CPlayerObject', 1)
            go = NODE + 0x10E0
            r.u.mem_write(go, bytes([0xCC]) * 76)
            result = r.call('CreatePlayer__FP13TriggerObjecti', TRIGGER, 1)
            return result, r.trace, r.rf(go + 20, 1)[0], r.rd(go + 56), memory(r, go + 60, 16)

        for multi in (0, 1):
            go, calls, health, node, proximity = self.check('Player', run, multi)
            self.assertEqual((go, health, node, proximity), (NODE + 0x10E0, 85 if multi else 37, NODE, bytes(16)))
            self.assertIn(('create', CHILD, go + 8, go, TRIGGER, go + 32), calls)
            self.assertIn((EVENT, SCRIPT, 41, 0, 0, multi), calls)

    def test_thrown(self):
        def run(r, allocated, trigger, child):
            services(r, child)
            trace(r, ALLOC, 3, NODE if allocated else 0)
            r.slot(VT, 768, lambda: NODE)
            result = r.call('CreateSpecialThrownObject__FP13TriggerObjectii', trigger, 51, 99)
            return result, r.trace, r.rd(GO + 52)

        for allocated, trigger, child in [(0, TRIGGER, 1), (1, 0, 1), (1, TRIGGER, 0), (1, TRIGGER, 1)]:
            result, calls, subject = self.check('Thrown', run, allocated, trigger, child)
            attached = bool(allocated and trigger and child)
            self.assertEqual(result, NODE if allocated else 0)
            self.assertEqual(('collision', 18) in calls, allocated)
            self.assertEqual((EVENT, SCRIPT, 41, 99, 0, 0) in calls, attached)
            self.assertEqual(subject, NODE if attached else 0)

    def test_collision_volume(self):
        def run(r, shape, child):
            services(r, child, shape)
            trace(r, 'GetFreeElement__35BSUtilObjectInstanceMemoryAllocatorb', 2, NODE)
            trace(r, '__16CCollisionVolume', 1, NODE)
            trace(r, 'AllocateBoxVolume__Fv', 0, BOX)
            trace(r, 'AllocateSphereVolume__Fv', 0, BOX)
            r.wr(BOX, VOL_VT)
            r.slot(VOL_VT, 152, lambda: r.tracecall('radius', r.fr(1)))
            r.slot(VOL_VT, 24, lambda: r.tracecall('transform_shape', r.rr(3), r.rr(4)))
            r.slot(VT, 544, lambda: r.tracecall('script', r.rr(4)))
            r.at('GetFloat__C13TriggerObjectPCc', lambda: r.fw(1, {
                'Proximity1': 6, 'Proximity2': 10, 'Proximity3': -8
            }[r.text(r.rr(4))]))
            r.at('Init__16CCollisionVolumeP7IVolumeP7CMatrix7EClsnId',
                 lambda: r.tracecall('volume', r.rr(3), r.rr(4), r.rr(6)))
            result = r.call('CreateCollisionVolume__FP13TriggerObjecti', TRIGGER, 12)
            return result, r.trace, r.rf(BOX + 4), r.rf(GO + 20, 1), memory(r, BOX, 80)

        for shape, child in [(0, True), (2, True), (1, False)]:
            go, calls, dimensions, health, _ = self.check('CollisionVolume', run, shape, child)
            self.assertEqual((go, health), (GO, (37,)))
            self.assertIn(('volume', NODE, 0 if shape == 1 else BOX, 12), calls)
            self.assertEqual(('radius', 6) in calls, shape == 0)
            if shape == 2:
                self.assertEqual(dimensions, (3, 4, 5))
            self.assertEqual(sum(c[0] == 'debug' for c in calls), 0 if child else 10)
            self.assertEqual((EVENT, SCRIPT, 41, 12, 0, 0) in calls, child)

    def test_hierarchy(self):
        def run(r, tank):
            services(r)
            box_setup(r)
            r.slot(VT, 304, lambda: NODE)
            r.slot(VT, 784, lambda: NODE if tank else 0)
            r.slot(VT, 880, lambda: r.tracecall('tank_ai'))
            trace(r, 'GetSlot__7CMatrixUi', 2)
            trace(r, 'Init__11CHierObjectP11CHierObjectiiiR8CVector3', 5)
            r.at('GetCRC__C13TriggerObjectPCc', lambda: 100 + int(r.text(r.rr(4))[-1]))
            trace(r, WEAPON, 3)
            result = r.call('CreateRootHierObject__FP13TriggerObjectiii', TRIGGER, 44, 66, 88)
            return result, r.trace, memory(r, BOX, 80), memory(r, WORLD, 80), r.rd(GO + 248)

        for tank in (True, False):
            go, calls, local, world, subject = self.check('RootHier', run, tank)
            self.assertEqual((go, subject), (GO, NODE))
            self.assertEqual(local, world)
            self.assertIn((ALLOC, 88, 0, 0), calls)
            self.assertIn((PROXIMITY, GO, 1), calls)
            self.assertEqual([c for c in calls if c[0] == WEAPON],
                             [(WEAPON, NODE, i, 101 + i) for i in range(3)] if tank else [])
            self.assertEqual(('tank_ai',) in calls, tank)

    def test_destructable(self):
        def run(r, kind, child, field):
            services(r, child)
            box_setup(r)

            def crc():
                name = r.text(r.rr(3))
                r.tracecall('crc', name)
                return {'Large': 54, 'Medium': 55, 'Small': 56}[name.split('_')[-1]]

            r.at('GetStringCRC__FPCc', crc)
            r.at('HasField__C13TriggerObjectPCc', lambda: int(field))
            name = 'CreateDestructable__FP13TriggerObjectii'
            # Initialize the three function-local CRCs on a rejected type.
            first = r.call(name, TRIGGER, 42, 54)
            result = r.call(name, TRIGGER, 42, kind)
            return first, result, r.trace, r.rf(GO + 20, 1)[0], r.rf(WORLD + 4)

        for kind, child, field in [(55, 1, 1), (56, 1, 1), (57, 1, 1), (57, 0, 0)]:
            first, go, calls, health, dimensions = self.check('Destructable', run, kind, child, field)
            self.assertEqual(first, 0)
            self.assertEqual(sum(c[0] == 'crc' for c in calls), 3)
            if kind != 57:
                self.assertEqual((go, len(calls)), (0, 3))
            else:
                self.assertEqual((go, health, dimensions), (GO, 37 if field else 1, (2, 3, 4)))
                self.assertIn((PROXIMITY, GO, 1), calls)
                self.assertEqual((EVENT, SCRIPT, 41, 42, 0, 1) in calls, child)
                self.assertEqual(sum(c[0] == 'debug' for c in calls), 0 if child else 10)


if __name__ == '__main__':
    unittest.main()
