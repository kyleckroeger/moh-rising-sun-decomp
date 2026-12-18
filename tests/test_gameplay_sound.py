"""Compare original and source-built sound.cpp routines on isolated PowerPC inputs.

Scene queries, event dispatch, matrix inversion and math calls are deterministic
stubs. The tests check the callers, without a mixer or the rest of the game.
"""
import math
import struct
import unittest
from itertools import product

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native

OBJ, VT, PLAYER, PVT, DATA, ANIM = [0x10100000 + i * 0x10000 for i in range(6)]
AZ = 'GetAzimuth__FRC8CVector3PC13CPlayerObject'
ALIAS = 'SendEvent__15SoundAliasEvent'
IMPACT = 'SendEvent__20ProjImpactSoundEvent'


def setup(r, disabled=0):
    r.wr(addr('g_bDisableSound'), disabled)
    r.wr(addr('g_bInMultiplayerMode'), 0)
    r.wr(addr('g_bCoopMultiplayer'), 0)
    r.wr(OBJ, VT)
    r.wr(PLAYER, PVT)
    r.at('sqrtf', r.sqrt)
    r.at('GetPlayer__C6CScenei', lambda: PLAYER)
    r.slot(PVT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
    r.slot(VT, 168, lambda: r.wf(r.rr(4), 3, 4, 0))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC checks')
class GameplaySound(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case, expected):
        directory = native(unit)
        if not (directory / 'compiled.elf').exists():
            self.skipTest('Build the sound units and comparisons first')
        for version in (None, directory):
            with self.subTest(candidate=version is not None):
                self.assertEqual(expected, case(Run(version)))

    def test_script_alias(self):
        def case(r):
            setup(r, disabled)
            r.at('GetStringCRC__FPCc', lambda: 123)
            r.at(ALIAS, lambda: r.rd(r.rr(3) + 36) + 1)
            return r.call('PlayScriptedSoundFromCode__FPc', DATA)

        for disabled in (0, 1):
            self.check('audio_script_azimuth', case, 0xfffffff4 if disabled else 124)

    def test_azimuth_and_distance(self):
        def case(r):
            setup(r, disabled)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.slot(PVT, 152, lambda: None)

            def identity():
                r.wf(r.rr(3), *(float(i % 5 == 0) for i in range(16)))

            r.at('FastInverse__7CMatrixRC7CMatrix', identity)
            def atan2f():
                angle = math.atan2(r.fr(1), r.fr(2))
                r.fw(1, struct.unpack('>f', struct.pack('>f', angle))[0])

            r.at('atan2f', atan2f)
            r.wf(DATA, *position)
            r.wr(DATA + 16, -1)
            r.call('GetAzimuthAndDistance__FRC8CVector3PC13CPlayerObjectPUsT2',
                   DATA, PLAYER, DATA + 16 if angle else 0, DATA + 18 if distance else 0)
            return struct.unpack('>HH', r.u.mem_read(DATA + 16, 4))

        for position, heading in [((0, 0, 7), 0), ((3, 0, 4), 16384), ((-3, 0, 4), 49152)]:
            for disabled, angle, distance in product((0, 1), repeat=3):
                with self.subTest(position=position, disabled=disabled, outputs=(angle, distance)):
                    expected = (heading if angle and not disabled else 65535,
                                int(math.hypot(*position)) if distance and not disabled else 65535)
                    self.check('audio_azimuth_distance', case, expected)

    def test_speed_sources(self):
        def case(r):
            setup(r)
            r.wr(OBJ + 0x12c, state)
            r.wf(OBJ + 0x100, 17)
            r.wf(OBJ + 0x190, 3, 4, 0)
            r.call('GetStaticObjSpeed__FP13CStaticObject', OBJ)
            speed = r.fr(1)
            r.slot(VT, 160, lambda: r.wf(r.rr(3), 4, 4, 3, 1))
            r.slot(PVT, 160, lambda: r.wf(r.rr(3), 1, 0, 3, 1))
            r.call('GetStaticObjSpeedRelativeToPlayer__FP13CStaticObject', OBJ)
            return speed, r.fr(1)

        for state in (0, 1, 2, 0xffffffff):
            self.check('audio_object_speed', case, (5 if state < 2 else 17, 5))

    def test_movement(self):
        def case(r):
            setup(r, disabled)
            r.wr(addr('g_bInMultiplayerMode'), 1)
            r.wf(addr('BOT_RUNSPEED'), 10)
            r.wr(ANIM + 0x1610, PLAYER)
            r.wr(OBJ + 0x2c0, 0xfffe0000)
            r.slot(VT, 384, lambda: ANIM)
            r.slot(PVT, 160, lambda: r.wf(r.rr(3), speed, 0, 15, 1))
            r.at('SetPosition__20PositionSoundEmitterRC8CVector3', lambda: None)
            r.at('MakeNoise__FP10ISceneNodeifi', lambda: r.tracecall('noise', r.rr(4), r.fr(1)))
            r.at('SendEvent__17OpCodesSoundEvent', lambda: r.tracecall(
                'movement', r.rd(r.rr(3) + 48), r.rd(r.rr(3) + 44), r.rd(r.rr(3) + 56)))
            r.call('PlayEnemyMovement__FUsiP11CAnimObject', 0xca00, offset, OBJ)
            return r.trace

        for disabled, speed, offset in product((0, 1), (8, 10), (99, 100, 101, 102)):
            expected = [('noise', 48, 2.0)] if speed > 8 else []
            if not disabled and offset < 102:
                expected.append(('movement', {99: 99, 100: 23, 101: 27}[offset], 0xfffffffe, 0))
            self.check('audio_playback', case, expected)

    def test_animation_and_reload(self):
        def case(r):
            setup(r)
            r.slot(VT, 248, lambda: scripted)
            r.slot(VT, 352, lambda: OBJ if soldier else 0)
            r.at('SetSceneNode__21SceneNodeSoundEmitterP10ISceneNode', lambda: None)
            r.at('_._9IObserver', lambda: None)
            r.at('__27ScriptDialogSoundAliasEvent', lambda: None)
            r.at('SendEvent__27ScriptDialogSoundAliasEvent',
                 lambda: r.tracecall('dialog', r.rd(r.rr(3) + 36)))
            r.at(ALIAS, lambda: r.tracecall('alias', r.rd(r.rr(3) + 36)))
            r.at('SetPosition__20PositionSoundEmitterRC8CVector3', lambda: None)
            r.at('SendEvent__16ReloadSoundEvent',
                 lambda: r.tracecall('reload', r.rd(r.rr(3) + 48), bool(r.rd(r.rr(3)))))
            r.call('PlayAnimTriggeredSound__FiP11CAnimObject', 37, OBJ)
            r.call('PlayReloadSound__FiP11CAnimObject', 9, OBJ)
            return r.trace

        for scripted, soldier in product((0, 1), repeat=2):
            expected = [('dialog' if soldier else 'alias', 37)] if scripted else []
            self.check('audio_playback', case, expected + [('reload', 9, bool(scripted))])

    def test_impacts(self):
        def case(r):
            setup(r)
            r.wf(DATA, 3, 4, 0)
            r.wr(OBJ + 0x260, count)
            r.wr(OBJ + 0xc4, kind)
            r.slot(VT, 776, lambda: r.wf(r.rr(4), speed, 0, 0))
            r.slot(VT, 768, lambda: 0)
            r.slot(VT, 760, lambda: OBJ)
            r.at(AZ, lambda: 900)
            r.at(IMPACT, lambda: r.tracecall('impact', r.rd(r.rr(3) + 60),
                                             r.rd(r.rr(3) + 36), r.rf(r.rr(3) + 40, 1)[0]))
            r.call('PlayImpactSound__FUsUsRC8CVector3b', 11, 7, DATA, local)
            r.call('PlayBackgroundImpactSound__FP7CBulleti', OBJ, 11)
            return r.trace, r.rd(OBJ + 0x260)

        for count, kind, speed, local in product((2, 3), (3, 4), (0, 1), (0, 1)):
            expected = [('impact', 7, 0, 0)] if local else [('impact', 7, 900, 5.5)]
            if speed and count < 3:
                expected.append(('impact', 6 if kind == 4 else 2, 900, 5))
            self.check('audio_playback', case, (expected, count + speed))

    def test_whiz(self):
        def case(r):
            setup(r)
            r.wf(DATA, 3, 4, 0)
            r.wf(DATA + 16, vx, 0, 0)

            def azimuth():
                r.tracecall('az', *(round(v, 4) for v in r.rf(r.rr(3))))
                return len(r.trace) * 32

            r.at(AZ, azimuth)
            r.at('SendEvent__16WhizBySoundEvent', lambda: r.tracecall(
                'whiz', r.rd(r.rr(3) + 60), r.rd(r.rr(3) + 64), r.rf(r.rr(3) + 40, 1)[0]))
            r.call('PlayBulletWhiz__FRC8CVector3T0P13CPlayerObject', DATA, DATA + 16, PLAYER)
            return r.trace

        for vx in (-1, 0, 1):
            self.check('audio_playback', case, [('az', 3, 4, 0), ('az', 3 + 6 * vx, 4, 0), ('whiz', 32, 64, 5)])
