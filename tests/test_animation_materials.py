"""Original and rebuilt PowerPC animation checks. Matrix callees use traced test doubles."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, PLAYER, WEAPON, DATA, TARGET, BIND = [0x10100000 + i * 0x10000 for i in range(6)]


def install_matrices(r):
    def identity(ptr):
        r.wf(ptr, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)

    def rotation():
        r.tracecall('z', r.fr(1))
        identity(r.rr(3))

    def local_rotation():
        r.tracecall('rotate', r.rf(r.rr(4)), r.fr(1))

    def axis():
        r.tracecall('axis', r.rf(r.rr(4)), r.fr(1))
        identity(r.rr(3))

    def set_pos():
        r.wf(r.rr(3) + 48, *r.rf(r.rr(4)))

    def translate():
        r.tracecall('translate', r.rf(r.rr(4)))
        identity(r.rr(3))
        set_pos()

    def scale():
        factors = r.rf(r.rr(4))
        r.tracecall('scale', factors)
        identity(r.rr(3))
        for i, f in enumerate(factors):
            r.wf(r.rr(3) + 20 * i, f)

    def multiply():
        a, b = (r.rf(r.rr(i), 16) for i in [4, 5])
        r.wf(r.rr(3), *(sum(a[i * 4 + k] * b[k * 4 + j] for k in range(4))
                        for i in range(4) for j in range(4)))

    def assign():
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), 64))
        return r.rr(3)

    r.wr(addr('_7CMatrix.s_ClassInit'), 1)
    r.at('BuildRotZ__7CMatrixf', rotation)
    r.at('Rotate__7CMatrixRC8CVector3f', local_rotation)
    r.at('SetPos__7CMatrixRC8CVector3', set_pos)
    r.at('BuildRot__7CMatrixRC8CVector3f', axis)
    r.at('BuildScale__7CMatrixRC8CVector3', scale)
    r.at('BuildTrans__7CMatrixRC8CVector3', translate)
    r.at('__as__7CMatrixRC7CMatrix', assign)
    r.at('Multiply__7CMatrixRC7CMatrixT1', multiply)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class AnimationMaterials(unittest.TestCase):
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

    def test_constant_bone_offsets(self):
        def offsets(r, channel, keys, bones, power, count):
            r.wr(DATA + 4, keys << 16 | bones << 8 | count)
            r.wr(DATA + 16, power << 24)
            return tuple(r.call(name + '__Q28EAGLAnim' + channel, DATA)
                         for name in ('GetConstBoneIdx', 'GetConstPhysical'))

        for channel, stride in [('10DeltaQFast', 16), ('6DeltaQ', 12)]:
            for keys, bones, power, count in [(0, 3, 2, 1), (8, 1, 2, 3), (10, 3, 2, 2), (5, 2, 0, 3)]:
                length = 1 << power
                full, tail = divmod(keys, length)
                index = DATA + 18 + stride * bones + full * ((bones * (3 + 3 * length) + 1) & ~1)
                if tail:
                    index += bones * (3 + 3 * tail)
                got = self.check('eagl_anim_const_indices', offsets, channel, keys, bones, power, count)
                self.assertEqual(got, (index, (index + count + 1) & ~1))

    def test_character_collision_box(self):
        def volume(r):
            r.wf(DATA, 4, 6, 8, 1, 0, 0, 0, 1, 0, 0, 0, 1, -2, 7, 9)
            r.wr(OBJ + 80, 0x12345678)
            r.call('GetVolumeBox__CQ34EALA9Character12CollisionBox', OBJ, DATA)
            return r.rf(OBJ + 4), r.rf(OBJ + 16, 16), r.rd(OBJ + 80)

        extents, basis, guard = self.check('character_collision_box', volume)
        self.assertEqual(extents, (2, 3, 4))
        self.assertEqual(basis, (1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, -2, 7, 9, 1))
        self.assertEqual(guard, 0x12345678)

    def test_shadow_exit_paths(self):
        def draw(r, enabled):
            r.wr(OBJ + 36, DATA)
            r.slot(DATA, 24, lambda: enabled)
            r.wr(OBJ + 28, 0 if enabled else TARGET)
            r.wr(TARGET + 592, 1)
            r.at('AttachProjector__16CCharacterShadow', lambda: r.tracecall('attach'))
            r.call('Draw__16CCharacterShadowR12CDrawContext', OBJ, WEAPON)
            return r.rd(TARGET + 592), len(r.trace)

        for enabled in (0, 1):
            self.assertEqual(self.check('shadow_draw', draw, enabled), (enabled, enabled))

    def test_excluded_joint_names(self):
        def gather(r):
            r.wr(OBJ + 80, TARGET, TARGET, 0, TARGET + 8)
            r.at('reserve__Q24_STLt6vector2ZiZQ24_STLt9allocator1ZiUi', lambda: None)
            r.at('FindJoint__CQ34EALA9Character12SkeletonDataPCc',
                 lambda: {'JO_gun': 0, 'JO_prop': 9}[r.text(r.rr(4))])
            r.call('GatherBvExcludedJoints__Q34EALA9Character12SkeletonData', OBJ)
            return r.rd(OBJ + 84), r.rd(TARGET)

        self.assertEqual(self.check('skeletondata_cache', gather), (TARGET + 4, 9))

    def test_root_translation(self):
        def apply(r):
            r.wr(OBJ + 4, BIND)
            r.wr(PLAYER, BIND + 256)
            r.slot(BIND, 56, lambda: PLAYER)
            r.slot(BIND + 256, 16, lambda: WEAPON)
            r.slot(BIND + 256, 8, lambda: r.tracecall('move', r.rf(r.rr(4)), r.fr(1)))
            r.at('GetJointIndex__CQ34EALA9Character8SkeletonQ44EALA9Character8Skeleton10TYPE_JOINT',
                 lambda: 1)
            r.at('Output__Q34EALA9Character10PoseBuffer', lambda: DATA)
            r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
            r.at('atan2f', lambda: r.fw(1, 0.0))
            r.at('sqrtf', r.sqrt)
            r.at('sinf', lambda: r.fw(1, 0.0))
            r.at('cosf', lambda: r.fw(1, 1.0))
            r.wf(DATA + 64, 0, 0, 0, 1, 2, 4, 6, 1)
            r.call('ApplyMotion__Q34EALA9Character13Choreographer', OBJ)
            return r.rf(DATA + 64, 8), r.trace

        pose, events = self.check('ai_ChoreoMotion', apply)
        self.assertEqual(pose, (0, 0, 0, 1, 0, 0, 0, 1))
        self.assertEqual(len(events), 1)

    def test_animation_input_keys(self):
        def value(r, key, flag):
            r.string_stubs()
            r.cstring(DATA, key)
            r.wr(OBJ + 5648, PLAYER)
            r.wf(OBJ + 5652, 0.25)
            r.wr(PLAYER + 3396, 0x400000 if flag else 0)
            r.wf(PLAYER + 632, 2)
            r.wr(WEAPON + 768, TARGET)
            r.wr(TARGET + 104, 1 << 16)
            r.at('strcasecmp', lambda: int(r.text(r.rr(3)).lower() != r.text(r.rr(4)).lower()))
            r.at('GetFlocoParams__15CAnimatedPlayerRfRi', lambda: r.wr(r.rr(5), 3))
            r.at('GetCurrentWeapon__C13CPlayerObject', lambda: WEAPON if flag else 0)
            r.at('GetHeading__13CPlayerObject', lambda: r.fw(1, 4.0 if flag else 0.5))
            r.at('MathFunClamp__H1Zf_X01X01X01_X01', lambda: r.fw(1, max(r.fr(2), min(r.fr(3), r.fr(1)))))
            r.call('GetValue__15CAnimatedPlayerPCc', OBJ, DATA)
            return r.fr(1)

        for key, expected in [('MoveType', (3, 3)), ('movetype', (0, 0)), ('posturetype', (1, 0)),
                              ('WeaponType', (1, 0)), ('TurnDir', (0, 1)), ('pitch', (-1, -1)),
                              ('YAW', (-0.63662, -1)), ('Other', (0, 0))]:
            for flag in (0, 1):
                with self.subTest(key=key, flag=flag):
                    actual = self.check('animplayer_value', value, key, flag)
                    self.assertAlmostEqual(actual, expected[flag], places=5)

    def test_aim_vector_and_multiplayer_rotation(self):
        def aim(r, multiplayer, flag):
            install_matrices(r)
            r.wr(OBJ + 5648, PLAYER)
            r.wr(addr('g_bInMultiplayerMode'), multiplayer)
            r.wr(PLAYER + 3396, flag)
            r.wf(PLAYER + 4528, 0.5, 0, -1)
            r.wf(PLAYER + 4560, 10, 20, 30)
            r.wf(PLAYER + 3612, 0.25, 0.5)
            r.wf(PLAYER + 3628, 0.75)
            r.call('GetAimTarget__C15CAnimatedPlayerR8CVector3', OBJ, TARGET)
            return r.trace, r.rf(TARGET)

        for multi, flag in [(0, 0x8000), (1, 0), (1, 0x8000)]:
            calls, result = self.check('animplayer_aim', aim, multi, flag)
            if multi and flag:
                self.assertEqual(calls, [('z', .75), ('rotate', (1, 0, 0), .5), ('axis', (0, 0, 1), -.25)])
                self.assertEqual(result, (10, 30, 30))
            else:
                self.assertEqual((calls, result), ([], (15, 20, 20)))

    def test_attachment_and_volume_release(self):
        def cleanup(r, slot, active, keep):
            r.wr(OBJ + 272, DATA, PLAYER, TARGET, WEAPON)
            r.wr(OBJ + 2976 + 112, BIND)
            r.wr(OBJ + 3064 + 112, active, keep)
            for name in ('FreeAnimatedVolume__FPv', 'FreeBoxVolume__FPv', 'RemoveWeapons__14CSoldierObject',
                         'DeallocateStaticObject__20CStaticObjectFactoryP13CStaticObject'):
                trace(r, name, 1)
            r.at('GetAttachPoint__14CSoldierObjectPCc', lambda: slot)
            r.call('CleanUp__15CAnimatedPlayer', OBJ)
            return r.trace

        for slot, active, keep in [(-1, 1, 0), (1, 0, 0), (1, 1, 1), (1, 1, 0)]:
            calls = self.check('animplayer_cleanup', cleanup, slot, active, keep)
            objects = [PLAYER, WEAPON, DATA, TARGET, OBJ]
            if slot == 1 and active and not keep:
                objects.append(BIND)
            self.assertEqual([row[1] for row in calls], objects)

    def test_material_interpolation_wrap_reverse_and_bindings(self):
        def update(r, mode, reverse, frame, elapsed, count):
            install_matrices(r)
            r.wf(OBJ, 2.0)
            r.wr(OBJ + 4, mode, reverse)
            r.wf(OBJ + 12, frame)
            r.wr(OBJ + 20, BIND)
            r.wr(OBJ + 36, 2)
            r.wf(OBJ + 40, 0, 2, 1, 2, 0, 1, 2, 4, 6, 3, 4, 2, 3, 4)
            r.wr(BIND, DATA, DATA + 4 * count, DATA + 8)
            r.wr(DATA, TARGET, TARGET + 64)
            r.fw(1, elapsed)
            r.call('Update__12MaterialAnimf', OBJ)
            return r.rd(OBJ + 8), r.rf(OBJ + 12, 1)[0], r.trace, memory(r, TARGET, 128)

        for args, state in [
            ((1, 0, .25, .25, 2), (0, .5)), ((1, 0, .75, .5, 2), (0, 0)),
            ((2, 0, .75, .5, 2), (1, 1)), ((2, 1, .75, .5, 2), (1, .25)),
            ((2, 1, .25, .5, 2), (0, 0)), ((3, 0, .5, .5, 2), (0, .5)),
            ((1, 0, .25, .5, 0), (0, .75)),
        ]:
            with self.subTest(args=args):
                reverse, frame, calls, out = self.check('material_anim_update', update, *args)
                self.assertEqual((reverse, frame), state)
                if not args[-1]:
                    self.assertEqual((calls, out), ([], bytes(128)))
                    continue
                t = frame if args[0] != 3 else 0
                self.assertEqual(calls[0], ('z', 2 + 2 * t))
                self.assertEqual(calls[3], ('scale', (1 + 2 * t, 2 + 2 * t, 1)))
                self.assertEqual(calls[4], ('translate', (4 * t, 2 + 4 * t, 0)))
                self.assertEqual(out[:64], out[64:])
                self.assertNotEqual(out, bytes(128))

    def test_pool_constructs_each_channel_in_its_assigned_slot(self):
        symbols = [
            '16FnRawPoseChannel', '17FnRawEventChannel', '18FnRawLinearChannel', '7FnCycle',
            '14FnEventBlender', '7FnGraft', '13FnPoseBlender', '12FnPoseMirror', '12FnRunBlender',
            '13FnTurnBlender', '15FnDeltaLerpChan', '15FnDeltaQuatChan', '13FnKeyLerpChan',
            '13FnKeyQuatChan', '11FnPhaseChan', '17FnCompoundChannel', '14FnRawStateChan',
            '8FnDeltaQ', '12FnDeltaQFast', '14FnDeltaSingleQ', '9FnDeltaF3', '9FnDeltaF1',
            None, None, '18FnCsisEventChannel',
        ]
        external = (8, 9, 17, 18, 19, 20, 21)
        pool = '_Q28EAGLAnim17MemoryPoolManager.'

        def create(r, kind):
            r.wr(addr(pool + 'gMemoryManager'), OBJ)
            r.wr(OBJ, DATA)
            r.u.mem_write(TARGET, b'\xa5' * 176)

            def obtain():
                r.tracecall('allocate', r.rr(3), r.rr(4))
                return TARGET

            r.slot(DATA, 64, obtain)
            for ctor in ['15FnAnimMemoryMap', '11FnDeltaChan'] + [symbols[i] for i in external]:
                trace(r, '__Q28EAGLAnim' + ctor, 1, TARGET)
            name = 'NewFnAnimAux__Q28EAGLAnim17MemoryPoolManagerQ38EAGLAnim10AnimTypeId4Type'
            result = r.call(name, PLAYER, kind)
            size = int.from_bytes(memory(r, addr(pool + 'gFreeListSize') + 2 * kind, 2), 'big')
            return r.trace, result, memory(r, TARGET, 176), size

        for kind, channel in enumerate(symbols):
            with self.subTest(kind=kind):
                calls, result, slot, size = self.check('eagl_anim_MemoryPoolManager', create, kind)
                self.assertEqual(calls[0], ('allocate', OBJ, kind))
                self.assertEqual(result, TARGET)
                self.assertEqual(slot[size:], b'\xa5' * (176 - size))
                if channel is None:
                    self.assertEqual(slot, b'\xa5' * 176)
                elif kind in external:
                    self.assertEqual(calls[1], ('__Q28EAGLAnim' + channel, TARGET))
                else:
                    self.assertEqual(int.from_bytes(slot[:4], 'big'), addr('_vt.Q28EAGLAnim' + channel))
                    self.assertEqual(int.from_bytes(slot[8:12], 'big'), kind)

    def test_shadow_defaults_override_and_cache(self):
        def load(r, override):
            def resource():
                r.tracecall('resource', r.rr(3))
                return PLAYER

            def read():
                r.tracecall('load', r.rr(3))
                return r.rr(3) + 32

            r.at('TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_', resource)
            r.at('TLT_LoadFileFromLevelBigFile__FPCcPi', read)
            r.wr(PLAYER + 8, DATA)
            for field in (30, *range(60, 69)):
                r.wr(DATA + 4 * field, BIND + 16 * field)
                r.wf(BIND + 16 * field + 8, field)
            r.wr(BIND + 16 * 30 + 8, TARGET)
            r.wr(BIND + 16 * 60 + 8, override)
            r.wr(BIND + 16 * 61 + 8, TARGET + 128)
            r.call('InitData__16CCharacterShadow', OBJ)
            r.call('InitData__16CCharacterShadow', OBJ)
            return r.trace, r.rf(addr('g_FadeDistance'), 7), r.rd(addr('g_pImageData'))

        for override in (0, 1):
            calls, fields, image = self.check('shadow_data', load, override)
            self.assertEqual(len(calls), 3 + override)
            self.assertEqual(image, TARGET + 32 + 128 * override)
            self.assertEqual(fields, (62, 63, 64, 66, 65, 67, 68) if override else (30, .5, 3, 1.5, .5, 0, 1))

    def test_shadow_tracks_midpoint_or_falls_back_to_caster(self):
        def attach(r, hip):
            def world():
                r.wf(r.rr(4), 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 10, 11, 12, 1)

            def axis(label):
                return lambda: r.tracecall(label, r.rf(r.rr(4)))

            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.wr(OBJ + 4, PLAYER, hip, 2)
            r.wr(OBJ + 28, TARGET)
            r.wr(PLAYER, BIND)
            r.wr(TARGET, BIND + 0x400)
            r.wr(PLAYER + 188, DATA)
            r.wf(DATA + 64 + 48, 1, 3, -4)
            r.wf(DATA + 128 + 48, 5, 7, -2)
            r.slot(BIND, 152, world)
            r.slot(BIND, 168, lambda: r.wf(r.rr(4), 2, 4, 6))
            r.slot(BIND + 0x400, 568, lambda: r.tracecall('apply', r.rr(3)))
            trace(r, 'InitProjector__16CCharacterShadow', 1)
            r.at('GetSlot__7CMatrixUi', lambda: r.tracecall('slot', r.rr(4)))
            for name in ('Pos', 'Right', 'Front', 'Up'):
                r.at('Set' + name + '__7CMatrixRC8CVector3', axis(name))
            r.call('AttachProjector__16CCharacterShadow', OBJ)
            return r.trace

        for hip in (-1, 0, 1):
            calls = self.check('shadow_attach', attach, hip)
            self.assertEqual(calls[1:], [('slot', 0), ('Pos', (13, 16, 12) if hip > 0 else (2, 4, 9)),
                                         ('Right', (1, 0, 0)), ('Front', (0, 0, -1)),
                                         ('Up', (0, 1, 0)), ('apply', TARGET)])
