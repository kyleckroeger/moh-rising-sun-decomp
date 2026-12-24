"""Isolated GR8E69 soldier and player weapon routines with stubbed external calls."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, VT, WEAPON, AI, DATA, OTHER = [0x10100000 + i * 0x10000 for i in range(6)]


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SoldierEquipment(unittest.TestCase):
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

    def test_bind_head_mesh(self):
        def run(r):
            r.wr(OBJ + 0xF78, old)
            r.wr(DATA, new)
            r.wr(WEAPON, 1, VT)
            r.wr(OTHER, 2, VT)
            r.slot(VT, 8, lambda: r.tracecall('release', r.rr(3), r.rr(4), r.rd(OBJ + 0xF78)))
            r.call('BindHeadMesh__14CSoldierObjectGQ34EALA8Resourcet7Pointer1ZQ34EALA9Character4Mesh',
                   OBJ, DATA)
            self.assertEqual(r.rd(OBJ + 0xF78), new)
            self.assertEqual((r.rd(WEAPON), r.rd(OTHER)), counts)
            self.assertEqual(r.trace, [('release', WEAPON, 3, new)] if old == WEAPON else [])
            return r.trace, memory(r, OBJ + 0xF78, 4)

        for old, new, counts in [(WEAPON, OTHER, (0, 2)), (WEAPON, 0, (0, 2)),
                                 (OTHER, OTHER, (1, 1)), (0, OTHER, (1, 2))]:
            with self.subTest(old=old, new=new):
                self.check('scene_SoldierBindHeadMesh', run)

    def test_fire_current(self):
        def run(r):
            r.wr(OBJ + 0xB88, WEAPON)
            r.wr(OBJ + 0xF20, 1)
            r.wr(OBJ + 0x15A8, AI)
            r.wr(WEAPON + 0x350, reload << 31)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            trace(r, 'DoneReloading__7CWeapon', 1)
            trace(r, 'AddAmo__7CWeapons', 2)
            r.at('HasValidTarget__C12CAITargeting', lambda: valid)
            r.at('GetModifiedTargetPosition__12CAITargetingR8CVector3', lambda: r.wf(r.rr(4), 5, 8, 2))
            trace(r, 'DoBlindFire__12CAITargeting', 1, 1)

            def emitter():
                r.wf(r.rr(4) + 16, 0, 1, 0)
                r.wf(r.rr(4) + 48, 1, 2, 3)

            def fire():
                r.tracecall('fire', r.rr(4), r.rf(r.rr(5)), r.rf(r.rr(6)), r.fr(1), r.rr(7))
                return success

            r.at('GetBulletEmitterMatrix__14CSoldierObjectR7CMatrix', emitter)
            r.at('FireWeapon__14CSoldierObjectiRC8CVector3T2fb', fire)
            r.fw(1, 0.5)
            result = r.call('FireCurrentWeapon__14CSoldierObjectf11EFireMethod', OBJ, method)
            self.assertEqual((result, r.rd(AI + 404)), (success, success))
            expected = []
            if reload:
                expected.extend([('DoneReloading__7CWeapon', WEAPON), ('AddAmo__7CWeapons', WEAPON, 20)])
            if method == 1 and valid:
                expected.append(('DoBlindFire__12CAITargeting', AI + 160))
            expected.append(('fire', 1, (1, 2, 3), (4, 6, -1) if valid else (0, 1, 0),
                             0.5, int(method == 1 and valid)))
            self.assertEqual(r.trace, expected)
            return result, r.trace

        for valid, method, reload, success in [(0, 1, 0, 1), (1, 1, 1, 1), (1, 2, 0, 0)]:
            with self.subTest(valid=valid, method=method):
                self.check('scene_SoldierFireCurrent', run)

    def test_aim_target(self):
        def run(r):
            r.wr(addr('g_bInMultiplayerMode'), multiplayer)
            r.wr(OBJ + 0x15A8, AI)
            r.wf(AI + 192, 11, 12, 13)
            for i in range(3):
                r.wf(OBJ + 208 + 16 * i, i == 0, i == 1, i == 2)
            r.wf(OBJ + 256, 0, 0, 0)
            r.wf(DATA, 0, 0, 0, 17)
            r.at('sqrtf', r.sqrt)
            r.at('GetAdjustedAimTargetPosition__12CAITargetingR8CVector3',
                 lambda: r.wf(r.rr(4), 0, distance, 0))
            r.call('GetAimTarget__C14CSoldierObjectR8CVector3', OBJ, DATA)
            for a, b in zip(r.rf(DATA, 4), (*expected, 17)):
                self.assertAlmostEqual(a, b)
            return memory(r, DATA, 16)

        for multiplayer, distance, expected in [(1, 0, (11, 12, 13)), (0, 0, (-0.15, 0, -0.15)),
                                                (0, 4, (-0.075, 4, -0.075))]:
            with self.subTest(multiplayer=multiplayer, distance=distance):
                self.check('scene_SoldierAimTarget', run)

    def test_switch_weapon(self):
        def run(r):
            r.wr(OBJ, VT)
            r.wr(OBJ + 0x2E0, AI)
            r.wr(OBJ + 0xB84, old, WEAPON)
            r.wr(WEAPON + 0x300, DATA, state)
            r.wr(DATA + 0x60, 1)
            r.wr(addr('g_bInMultiplayerMode'), multiplayer)
            r.slot(VT, 808, lambda: r.tracecall('detach', r.text(r.rr(4))))
            r.slot(VT, 800, lambda: r.tracecall('attach', r.rr(4), r.text(r.rr(5)), r.rr(6)))
            r.at('Update__7CWeaponfb', lambda: r.tracecall('update', r.rr(3), r.fr(1), r.rr(4)))
            r.at('SetBulletEmitter__14CSoldierObjectP13CStaticObjectPc',
                 lambda: r.tracecall('emitter', r.rr(4), r.text(r.rr(5))))
            r.at('UpdateManualUpdateVars__22CAIFilterSoldierObject', lambda: r.tracecall('vars', r.rr(3)))
            transition = 'SetAuthoredTransitionState__Q34EALA9Character13Choreographer'
            r.at(transition + 'PCc', lambda: r.tracecall('clear', r.rr(3), r.rr(4)))
            r.at(transition + 'RQ34EALA8Resourcet7Pointer1ZQ34EALA9Character5State',
                 lambda: r.tracecall('state', r.rr(3), r.rr(4)))
            r.call('SetCurrentWeapon__14CSoldierObjectiib', OBJ, 1, side, both)
            self.assertEqual(r.rd(OBJ + 0xF20), 1)
            expected = []
            if old:
                hand, joint = ('rt_hand', 0xD58A96D3) if not side else ('lt_hand', 0x4C83C769)
                expected.append(('update', old, 1, 0))
                if both:
                    expected.extend([('detach', 'rt_hand'), ('detach', 'lt_hand')])
                else:
                    expected.append(('detach', hand))
                expected.append(('attach', WEAPON, hand, joint))
                if not multiplayer:
                    expected.append(('vars', AI))
                expected.append(('emitter', WEAPON, hand))
                expected.append(('state', OBJ + 84, WEAPON + 772) if state else ('clear', OBJ + 84, 0))
            self.assertEqual(r.trace, expected)
            return r.trace

        for old, side, both, multiplayer, state in [
            (0, 0, 1, 0, 0), (OTHER, 1, 1, 0, 8), (OTHER, 0, 0, 1, 0), (OTHER, -1, 0, 0, 0),
        ]:
            with self.subTest(old=old, side=side):
                self.check('scene_SoldierSetCurrentWeapon', run)

    def test_player_properties(self):
        def run(r):
            r.wr(AI + 8, DATA)
            r.wr(addr('g_bInMultiplayerMode'), multiplayer)
            r.wr(addr('g_pPopUpMessageHandler'), OTHER)
            for i in range(29):
                slot = WEAPON + i * 16
                r.wr(DATA + 4 * i, slot)
                r.wf(slot + 8, 0 if i in (17, 19, 26) else (-3 if i == 21 else i))
            for i, present in [(3, overlay), (4, sight), (6, True), (7, True)]:
                r.wr(WEAPON + i * 16 + 8, OTHER + i * 64 if present else 0)
                r.cstring(OTHER + i * 64, 'field' + str(i))

            def sprite():
                r.tracecall('sprite', r.rr(3), r.text(r.rr(4)), r.rr(5))
                return r.rr(3)

            r.at('__7CSpritePCcQ27CSprite15ESpriteLoadType', sprite)
            trace(r, 'SetAnimFolder__19CPlayerWeaponObjectPCc', 2)
            trace(r, 'GetStringCRC__FPCc', 1, 42)
            trace(r, 'GetStringFromCRC__17CUserMessageTableUi', 2, OTHER + 384 if localized else 0)
            r.at('printf', lambda: r.tracecall('warning', r.text(r.rr(4))))
            r.at('SetWeaponName__19CPlayerWeaponObjectPCc', lambda: r.tracecall('name', r.text(r.rr(4))))
            r.call('InitProperties__19CPlayerWeaponObjectP24LevelFileContentsStruct_', OBJ, AI)
            expected_sprites = []
            if overlay:
                expected_sprites.append(('sprite', OBJ + 0x400, 'field3', 1))
            if sight:
                expected_sprites.append(('sprite', OBJ + 0x400 + 36 * overlay, 'field4', 1))
            self.assertEqual([call for call in r.trace if call[0] == 'sprite'], expected_sprites)
            self.assertEqual(r.rd(OBJ + 0x2F0), OBJ + 0x400 if overlay else 0)
            self.assertEqual(r.rd(OBJ + 0x2F4), OBJ + 0x400 + 36 * overlay if sight else 0)
            self.assertEqual(r.rf(OBJ + 0x360), (1, 18, 1))
            self.assertEqual(r.rf(OBJ + 0x380, 1), (1,))
            scale = 0.75 if multiplayer else 1
            self.assertEqual(r.rf(OBJ + 0x38C), (25 * scale, 24 * scale, scale))
            self.assertEqual(r.trace[-1], ('name', 'field6' if localized else 'ZZZ in .cpp! (dwc)'))
            return r.trace, memory(r, OBJ, 0x400)

        for overlay, sight, multiplayer, localized in [
            (0, 0, 0, 1), (1, 0, 1, 0), (0, 1, 0, 0), (1, 1, 1, 1),
        ]:
            with self.subTest(overlay=overlay, sight=sight):
                self.check('player_weapon_properties', run)

    def test_hopper_partition(self):
        def run(r):
            part = addr('_19CPlayerWeaponObject.m_partitionT11Hopper')
            r.wr(OBJ, VT)
            r.slot(VT, 216, lambda: enabled)
            suffix = 'Q44EALA9Character8Skeleton9Partition'
            r.at('Initialized__C' + suffix, lambda: initialized)
            r.at('Initialize__' + suffix + 'PCQ34EALA9Character8Skeletonib',
                 lambda: r.tracecall('init', r.rr(3), r.rr(4), r.rr(5), r.rr(6)))
            r.at('__apl__' + suffix + 'PCc', lambda: r.tracecall('add', r.text(r.rr(4))))
            r.at('SetState__Q34EALA9Character13ChoreographerPCcPQ24EALA4TaskfPC' + suffix,
                 lambda: r.tracecall('set', r.rr(3), r.rr(4), r.rr(5), r.fr(1), r.rr(6)))
            result = r.call('SetAnimationState__19CPlayerWeaponObjectPCciQ219CPlayerWeaponObject9Partition',
                            OBJ, DATA, 37, alternate)
            expected = []
            if enabled:
                if alternate and not initialized:
                    expected.append(('init', part, OBJ + 0x88, 1, 1))
                    expected.append(('add', 'jo_Hop'))
                    expected.extend(('add', 'jo_Strip' + str(i)) for i in range(1, 7))
                expected.append(('set', OBJ + 84, DATA, OBJ + 0x2C4, 0.25, part if alternate else 0))
            self.assertEqual((result, r.trace), (0, expected))
            self.assertEqual((r.rd(OBJ + 712), r.rd(OBJ + 716)), (37, OBJ) if enabled else (0, 0))
            return r.trace

        for enabled, alternate, initialized in [(0, 1, 0), (1, 0, 0), (1, 1, 0), (1, 1, 1)]:
            with self.subTest(enabled=enabled, alternate=alternate, initialized=initialized):
                self.check('player_weapon_animation', run)
