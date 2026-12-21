"""Isolated original/native GR8E69 checks for firing and thrown bullet setup.

Unicorn runs the PowerPC functions. Scene, scripting, sound, random numbers,
particle factories and matrix calls are deterministic stubs.
"""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, VT, OWNER, OTHER, PROPS, FX, LIGHT, SCRIPT, POS, DIR, BULLET, PLAYER, BODY, BOT, POOL = [
    0x10100000 + n * 0x10000 for n in range(15)
]


def effects(r, create):
    r.wr(FX, VT)
    r.wr(LIGHT, VT)
    r.slot(VT, 568, lambda: r.tracecall('transform', r.rr(3)))
    r.slot(VT, 832, lambda: FX if create == 'trail' else 0)
    r.slot(VT, 24, lambda: r.tracecall('destroy', r.rr(3)))
    trace(r, 'Create__10CPSManagerUib15eParticleSystem', 3, FX if create else 0)
    trace(r, 'Create__6CLightUi', 1, LIGHT if create else 0)
    r.at('SetSystemInitialVelocity__15CParticleSystemRC8CVector3',
         lambda: r.tracecall('trail', r.rf(r.rr(4))))
    r.at('SetParticleLifetime__15CParticleSystemf', lambda: r.tracecall('life', r.fr(1)))
    trace(r, 'SetLocalToWorld__15CParticleSystemRC7CMatrix', 1)

    def crc():
        name = r.text(r.rr(3))
        r.tracecall('crc', name)
        return len(name)

    r.at('GetStringCRC__FPCc', crc)


def launch(r, kind, soldier, create):
    effects(r, create)
    r.at('sqrtf', r.sqrt)
    trace(r, 'Init__7CBulletb', 2)
    trace(r, 'IncludeCollision__6CSceneRC10ISceneNodeT1', 3)
    trace(r, 'Add__6CSceneR10ISceneNodeP10ISceneNode', 3)
    trace(r, 'AddObserver__8ISubjectP9IObserver', 2)
    trace(r, 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b', 5)
    trace(r, 'GrenadeAlive__24CGrenadeResponseBehaviorP13CThrownBullet', 1)
    trace(r, 'DebugMsg__FPCce', 2)
    for action in ('BuildTrans', 'SetFront', 'SetRight', 'SetUp'):
        r.at(action + '__7CMatrixRC8CVector3', lambda name=action: r.tracecall(name, r.rf(r.rr(4))))
    r.at('Set__9CVolFiberRC8CVector3T1',
         lambda: r.tracecall('fiber', r.rf(r.rr(4)), r.rf(r.rr(5))))
    rolls = iter([0, 1 << 29, 1 << 30])
    r.at('rand', lambda: next(rolls))
    r.wr(OBJ + 224, OTHER)
    r.wr(OBJ + 604, 0xFF123456, 42, 91, 92, 93, 94)
    r.wr(OWNER, VT)
    r.wr(SCRIPT, VT, 0, OTHER)
    r.slot(VT, 352, lambda: OWNER if soldier else 0)
    r.slot(VT, 40, lambda: OWNER)
    r.wr(addr('g_pGermanList'), SCRIPT)
    r.wr(addr('g_bIsRubberGrenadeCheatEnabled'), kind == 1)
    r.wr(addr('g_cheats') + 28, kind == 2)
    r.wf(PROPS + 4, 2)
    r.wf(PROPS + 84, 0.5, 0.75)
    r.u.mem_write(PROPS + 100, struct.pack('>hB', 120, kind != 4))
    r.wf(POS, 10, 20, 30)
    r.wf(DIR, 0, 2, 0)
    r.fw(1, 4)
    r.fw(2, 256)
    r.call('Init__13CThrownBullet18EThrownBulletTypesP29ThrownBulletProperties_struct'
           'RC8CVector3T3f7EClsnIdfP10ISceneNodeb', OBJ, kind, PROPS, POS, DIR, 37, OWNER, True)
    return (r.trace, r.rf(OBJ + 320), r.rf(OBJ + 400), r.rf(PROPS + 84, 2),
            [r.rd(OBJ + off) for off in (64, 224, 268, 596, 600, 604, 608, 612, 616, 620, 624)],
            memory(r, OBJ, 628))


def shoot(r, case):
    effects(r, 'trail')
    r.at('sqrtf', r.sqrt)
    r.wr(addr('_7CMatrix.s_ClassInit'), 1)
    r.wr(addr('g_bEnableRealisticBulletMomentum'), case == 'moving')
    r.wr(addr('g_bInMultiplayerMode'), case in ('bot', 'player'))
    r.wr(addr('g_bCoopMultiplayer'), 0)
    r.wr(addr('g_pBulletFactory'), POOL)
    r.wr(addr('g_cheats') + 4, case == 'moving')
    r.wr(OBJ + 768, PROPS)
    crc = {'tank': 0x2B31AA85, 'effect': 0x2FBF9E01}.get(case, 0)
    r.wr(OBJ + 776, crc, 5)
    r.wf(OBJ + 784, 1.25)
    r.wf(OBJ + 792, 512)
    r.wr(OBJ + 796, 8, 21)
    r.wf(OBJ + 804, 6)
    r.wf(OBJ + 816, 0, 1, 0)
    r.wf(OBJ + 832, 4, 5, 6)
    r.wr(OBJ + 848, 0x01000000 if case == 'player' else 0)
    r.wr(OBJ + 872, 0x1234)
    r.wf(OBJ + 876, 2)
    r.wr(OBJ + 880, OWNER)
    r.wr(OWNER, VT)
    r.wr(PLAYER, VT)
    r.wr(BULLET, VT)
    r.wr(PLAYER + 4420, BODY)
    r.wr(BOT + 7924, 1)
    r.u.mem_write(PROPS + 4, struct.pack('>hhfhhh', 8, 3, 1.5, 1, case not in ('player', 'bot'),
                                        2 if case == 'moving' else 1))
    r.wf(PROPS + 92, 0.125)
    r.wr(PROPS + 96, 13 << 16)
    r.wf(PROPS + 100, 150)
    r.slot(VT, 368, lambda: PLAYER if case == 'player' else 0)
    r.slot(VT, 480, lambda: BOT if case == 'bot' else 0)
    r.slot(VT, 272, lambda: OWNER)
    r.slot(VT, 304, lambda: OWNER if case == 'tank' else 0)
    r.slot(VT, 784, lambda: OWNER)
    r.slot(VT, 256, lambda: r.tracecall('trigger', r.rr(4)))
    r.slot(VT, 760, lambda: BULLET)
    r.slot(VT, 160, lambda: r.wf(r.rr(3), 4, 0, 0))
    r.slot(VT, 168, lambda: r.wf(r.rr(4), {OWNER: 5, PLAYER: 2, BULLET: 9}[r.rr(3)], 0, 0))

    def rotate():
        r.tracecall('rotation', r.fr(1))
        for i in range(4):
            r.wf(r.rr(3) + i * 16, *(int(i == j) for j in range(4)))

    def create():
        r.tracecall('create', r.rr(4), r.rr(5), r.rf(r.rr(6)), r.rf(r.rr(7)),
                    r.fr(1), r.rr(8), r.fr(2), r.rr(9))
        return 0 if case == 'empty' else BULLET

    def gunshot():
        event = r.rr(3)
        r.tracecall('shot', r.rd(event + 56), r.rd(event + 60), r.rf(event + 40, 1)[0],
                    r.rd(event + 68), r.rd(event + 72), r.rd(event + 76))

    r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 0))
    r.at('BuildRot__7CMatrixRC8CVector3f', rotate)
    trace(r, 'Rotate__7CMatrixRC8CVector3f')
    trace(r, 'SetPos__7CMatrixRC8CVector3')
    trace(r, 'SetFront__7CMatrixRC8CVector3')
    trace(r, 'GetPlayer__C6CScenei', 2, PLAYER)
    trace(r, 'GetAzimuth__FRC8CVector3PC13CPlayerObject', 0, 45)
    trace(r, 'ExcludeCollision__6CSceneRC10ISceneNodeT1i', 4)
    trace(r, 'SetPosition__20PositionSoundEmitterRC8CVector3')
    trace(r, 'SendEvent__15SoundAliasEvent')
    r.at('SendEvent__17GunshotSoundEvent', gunshot)
    r.at('SetDetonationTime__13CThrownBulletf', lambda: r.tracecall('fuse', r.fr(1)))
    r.at('CreateBullet__14CBulletFactoryibRC8CVector3T3f7EClsnIdfP10ISceneNode', create)
    r.at('MakeNoise__FP10ISceneNodeifi', lambda: r.tracecall('noise', r.fr(1)))
    r.call('FireBullet__7CWeapon', OBJ)
    return r.trace, r.rd(OBJ + 780), r.rf(OBJ + 784, 1)[0], r.rd(OBJ + 848)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC comparisons')
class WeaponLaunch(unittest.TestCase):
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
        actual = body(Run(), *args)
        self.assertEqual(actual, body(Run(native(unit)), *args))
        return actual

    def test_power_spin_and_effects(self):
        for kind in range(12):
            with self.subTest(kind=kind):
                soldier = kind in (0, 1, 8)
                create = 'wrong_type' if kind == 6 else 'trail'
                calls, velocity, spin, material, state, _ = self.check(
                    'bullets_ThrownBulletInit', launch, kind, soldier, create)
                self.assertEqual(state[:3], [37, OWNER, OBJ])
                self.assertEqual(state[6], 0)
                self.assertEqual(state[5] & 0xFFFFFF, 0x123456)
                self.assertEqual(bool(state[5] & 0x08000000), kind == 4)
                self.assertEqual(bool(state[5] & 0x20000000), kind not in (0, 4, 6, 8, 10))
                speed = 2 if kind == 0 else 4 if soldier else 4.4
                self.assertAlmostEqual(velocity[1], speed, places=5)
                self.assertEqual(material, (0, 1) if kind in (1, 2) else (0.5, 0.75))
                self.assertEqual(('BSObjectTriggerEvent__FP8BSObjectUsPvT0b', OTHER, 250, OBJ, 0, 1)
                                 in calls, soldier)
                self.assertEqual(('GrenadeAlive__24CGrenadeResponseBehaviorP13CThrownBullet', OBJ)
                                 in calls, kind in (1, 2))
                if kind == 4:
                    self.assertAlmostEqual(spin[2], -0.6981318)
                if kind == 5:
                    self.assertEqual(state[7:], [len('smoke_grenade'), 92, 93, 94])
                if kind == 6:
                    self.assertIn(('destroy', FX), calls)
                    self.assertEqual(state[4], 0)
                if kind == 9:
                    self.assertEqual(state[3:5], [0, FX])
                    self.assertAlmostEqual(next(k[1] for k in calls if k[0] == 'life'), 0.6)
                if kind in (10, 11):
                    self.assertEqual(state[3:5], [LIGHT, FX])
                    self.assertEqual(state[10], 94)

    def test_fire_paths(self):
        for case in ('player', 'moving', 'bot', 'effect', 'empty', 'tank'):
            with self.subTest(case=case):
                calls, ammo, timer, flags = self.check('weapons_WeaponFireBullet', shoot, case)
                self.assertEqual(timer, 4.25)
                early = case in ('effect', 'empty')
                self.assertEqual(ammo, 5 if early or case == 'moving' else 4)
                self.assertEqual(('noise', 150) in calls, not early)
                self.assertEqual(bool(flags & 0x40000000), not early)
                shots = [v for v in calls if v[0] == 'create']
                if case == 'effect':
                    self.assertFalse(shots)
                    self.assertIn(('transform', FX), calls)
                if case == 'player':
                    self.assertIn(('trigger', 24), calls)
                    self.assertIn(('fuse', 6), calls)
                    self.assertEqual(shots[0][6], 30)
                    self.assertIn(('ExcludeCollision__6CSceneRC10ISceneNodeT1i', addr('g_scene'),
                                   BODY, BULLET, 0xFFFFFFFF), calls)
                if case == 'moving':
                    self.assertEqual(len(shots), 2)
                    self.assertEqual(shots[0][5], 5)
                    self.assertAlmostEqual(shots[0][4][0], 0.8)
                    self.assertIn(('shot', 0, 13, 3, 7, 5, 8), calls)
                if case == 'bot':
                    self.assertAlmostEqual(shots[0][4][2] / shots[0][4][1], 1.428, places=5)
                if case == 'tank':
                    self.assertIn(('crc', 'WpnFire_TankTurret'), calls)
                    self.assertIn(('SendEvent__15SoundAliasEvent',), calls)
