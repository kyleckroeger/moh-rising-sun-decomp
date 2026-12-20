"""Compare GR8E69 firing paths and clip tests on isolated native PowerPC builds."""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native

(NODE, VT, SOURCE, GAME, CHILD, DATA, MESH, PROP, NAME, SHOT, PLAYER, FLASH,
 TARGET, TARGET_GAME, TARGET_NODE) = [0x10100000 + i * 0x10000 for i in range(15)]
IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)
VISIBLE = 'IsPointVisible__C7CCameraRC8CVector3R12CDrawContext'


def fire(r, turret, *, chance=50, aim=False, unrestricted=False, y=8, flash=False, success=True):
    r.wr(SOURCE + 32, GAME)
    r.wr(TARGET + 32, TARGET_GAME)
    for obj in (GAME, NODE, CHILD, TARGET_GAME, TARGET_NODE, SHOT, FLASH, PLAYER):
        r.wr(obj, VT)
    r.slot(VT, 40, lambda: NODE if r.rr(3) == GAME else TARGET_NODE)
    r.slot(VT, 288, lambda: NODE)
    r.slot(VT, 304, lambda: NODE)
    r.slot(VT, 272, lambda: 0)
    r.at('GetSubObject__11CHierObjecti', lambda: CHILD)
    r.wr(NODE + 76, DATA)
    r.wr(CHILD + 76, DATA)
    r.wr(DATA, MESH)
    r.wr(MESH + 48, 2)
    r.wr(MESH + 80 + 64, 0xdeadc0de)
    r.wr(MESH + 160 + 64, 0x1e7e33c8 if turret else 0xe6e804d5)
    r.wf(MESH + 160, *IDENTITY[:12], 1, 2, 3, 1)
    r.wr(addr('_7CMatrix.s_ClassInit'), 1)
    r.slot(VT, 152, lambda: r.wf(r.rr(4), *IDENTITY))
    r.slot(VT, 160, lambda: r.wf(r.rr(3), 3, 4, 0, 1))
    positions = {NODE: (3, 4, 0), PLAYER: (0, 0, 0), SHOT: (0, 6, 0), TARGET_NODE: (1, y, 3)}
    r.slot(VT, 168, lambda: r.wf(r.rr(4), *positions[r.rr(3)]))
    r.wf(addr('g_numTicks'), 1)
    r.at('AssetCRC__FPc', lambda: 123)
    r.at('GetWeaponPropertiesByCRC__14CWeaponFactoryiPi', lambda: PROP)
    r.wf(PROP + 8, 20)
    r.wr(PROP + 12, (5 << 16) | 1)
    r.wf(PROP + 92, 0.25)
    r.wr(PROP + 96, 7 << 16)
    r.wr(addr('g_bFakeBulletsEnabled'), 1)
    r.at('MathFunGetRandomPercent__Fv', lambda: r.rw(4, 50))
    r.at('sqrtf', r.sqrt)
    r.at('acosf', lambda: r.fw(1, math.acos(r.fr(1))))
    r.at('AdjustAim__FR8CVector3f', lambda: r.tracecall('aim', r.rf(r.rr(3)), r.fr(1)))

    def shoot():
        r.tracecall('shot', r.rr(4), r.rr(5), r.rf(r.rr(6)), r.rf(r.rr(7)),
                    r.fr(1), r.rr(8), r.fr(2), r.rr(9))
        return SHOT if success else 0

    r.at('CreateBullet__14CBulletFactoryibRC8CVector3T3f7EClsnIdfP10ISceneNode', shoot)
    r.at('ExcludeCollision__6CSceneRC10ISceneNodeT1i',
         lambda: r.tracecall('exclude', r.rr(4), r.rr(5), r.rr(6)))
    r.at(VISIBLE, lambda: flash)
    r.at('AllocateStaticObject__20CStaticObjectFactoryiiP10PickupInfo', lambda: FLASH)
    r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 0.25))
    r.at('BuildRot__7CMatrixRC8CVector3f', lambda: r.wf(r.rr(3), *IDENTITY))
    r.at('GetSlot__7CMatrixUi', lambda: r.wf(r.rr(3), *IDENTITY))
    r.slot(VT, 568, lambda: r.tracecall('transform', r.rf(r.rr(4) + 48)))
    r.at('Add__6CSceneR10ISceneNodeP10ISceneNode', lambda: r.tracecall('add', r.rr(4)))
    r.at('GetPlayer__C6CScenei', lambda: PLAYER)
    r.at('GetAzimuth__FRC8CVector3PC13CPlayerObject', lambda: 23)
    r.at('SendEvent__17GunshotSoundEvent', lambda: r.tracecall(
        'sound', r.rf(r.rr(3) + 40, 1), r.rd(r.rr(3) + 60), r.rd(r.rr(3) + 68)))
    if turret:
        stack, slots = r.script([2, NAME, SOURCE, 0, aim, TARGET, chance, unrestricted])
        r.call('BIFunc_FireAllTurret01s__FPPiPv', stack, 0)
    else:
        stack, slots = r.script([-1, NAME, SOURCE, 1, chance])
        r.call('BIFunc_FireAllGuns__FPPiPv', stack, 0)
    return r.rd(stack) - slots, r.trace, r.rd(FLASH + 524), r.rf(FLASH + 748, 1)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class ScriptFiring(unittest.TestCase):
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
        expected = ppc.normalized(case(Run()))
        self.assertEqual(expected, ppc.normalized(case(Run(path))))
        return expected

    def test_clip(self):
        def run(r):
            r.wr(NODE + 0x15c, valid)
            r.wf(NODE + 0x110, *IDENTITY[:15], w)
            r.wf(DATA, *point, 7)
            r.wr(MESH + 0x100, *([-1] * 5))
            r.at('UpdateWorldToClip__7CCamera', lambda: r.tracecall('update'))
            result = r.call(VISIBLE, NODE, DATA, MESH)
            return result, r.rd(MESH + 0x100), r.rf(MESH + 0x104, 4), r.trace

        for valid, w, point, bits in [(1, 1, (1, -1, 1), 0), (0, -2, (3, -4, 5), 25),
                                      (1, 1, (-2, 2, -2), 38)]:
            self.assertEqual(self.check('camera_point_visible', run),
                             (int(not bits), bits, (0,) * 4, () if valid else (('update',),)))

    def test_guns(self):
        result = self.check('script_fire_all_guns', lambda r: fire(r, False))
        self.assertEqual(result[:2], (0, (('shot', 5, 1, (1, 2, 3), (0, 1, 0), 25, 4, 512, NODE),
                                         ('exclude', NODE, SHOT, 0xffffffff), ('sound', (5,), 7, 6))))

    def test_flash_even_on_failed_shot(self):
        _, calls, field, timer = self.check('script_fire_all_guns',
                                             lambda r: fire(r, False, flash=True, success=False))
        self.assertEqual(calls[1:3], (('transform', (1, 2, 3)), ('add', FLASH)))
        self.assertEqual((field, timer), (0xffffffff, (-1,)))

    def test_turret(self):
        for aim, unrestricted, y, dy in [(False, False, 8, 1), (True, False, 8, 1),
                                        (True, False, -4, None), (True, True, -4, -6)]:
            pop, calls, _, _ = self.check('script_fire_all_turret',
                lambda r: fire(r, True, aim=aim, unrestricted=unrestricted, y=y))
            self.assertEqual(pop, 0)
            if dy is None:
                self.assertFalse(calls)
            else:
                self.assertEqual(calls[0], ('aim', (0, dy, 0), 0.25))

    def test_chance_rejection_leaves_stack_intact(self):
        for turret, name in [(False, 'guns'), (True, 'turret')]:
            result = self.check('script_fire_all_' + name, lambda r: fire(r, turret, chance=49))
            self.assertEqual(result[:2], (32 if turret else 20, ()))
