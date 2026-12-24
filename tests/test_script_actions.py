"""Isolated GR8E69 script checks against native PowerPC builds with stubbed callees."""
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

NODE, VT, OWNER, GAME, ITEM, DATA, TARGET, PROP = [0x10100000 + i * 0x10000 for i in range(8)]


def bits(value):
    return struct.unpack('>I', struct.pack('>f', value))[0]


def soldier(r):
    r.wr(OWNER + 32, GAME)
    r.wr(GAME, VT)
    r.wr(NODE, VT)
    r.slot(VT, 40, lambda: NODE if r.rr(3) == GAME else PROP)
    r.slot(VT, 352, lambda: NODE)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class ScriptActions(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case):
        path = native('script_' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(case(Run()), case(Run(path)))

    def test_projectile_pitch_and_overrides(self):
        def run(r):
            r.wr(ITEM, VT)
            r.wr(OWNER + 8, GAME)
            r.wr(TARGET + 8, DATA)
            r.wf(PROP + 8, 20)
            r.wr(PROP + 12, (5 << 16) | projectile)
            r.at('AssetCRC__FPc', lambda: r.rr(3) + 1)
            r.at('GetWeaponPropertiesByCRC__14CWeaponFactoryiPi', lambda: PROP)
            r.at('GetPosition__C13TriggerObjectR8CVector3',
                 lambda: r.wf(r.rr(4), *(origin if r.rr(3) == GAME else destination)))
            r.at('sqrtf', lambda: r.fw(1, math.sqrt(r.fr(1))))
            for symbol, fn in [('sinf', math.sin), ('cosf', math.cos), ('tan', math.tan)]:
                def trig(op=fn, name=symbol):
                    r.tracecall(name, r.fr(1))
                    r.fw(1, op(r.fr(1)))
                r.at(symbol, trig)
            r.at('AdjustAim__FR8CVector3f', lambda: r.tracecall('aim', r.rf(r.rr(3)), r.fr(1)))

            def shoot():
                r.tracecall('shot', r.rr(4), r.rr(5), r.rf(r.rr(6)), r.rf(r.rr(7)),
                            r.fr(1), r.rr(8), r.fr(2), r.rr(9))
                return ITEM

            r.at('CreateBullet__14CBulletFactoryibRC8CVector3T3f7EClsnIdfP10ISceneNode', shoot)
            r.slot(VT, 800, lambda: r.tracecall('damage', r.fr(1)))
            r.slot(VT, 808, lambda: r.tracecall('radius', r.fr(1)))
            r.slot(VT, 816, lambda: r.tracecall('effect', r.rr(4), r.rr(5)))
            origin = (1, 2, 3)
            for angle, destination in [(-1, (7, 10, 3)), (45, (7, 10, 3)), (30, (7, 10, 3)),
                                       (20, (7, 10, 30))]:
                stack, slots = r.script([DATA, bits(2), 1, bits(8), bits(9), OWNER, TARGET, 0,
                                         bits(angle), 1, 10, 11, 12, 13])
                r.call('BIFunc_FireProjectile__FPPiPv', stack, NODE)
                self.assertEqual(r.rd(stack), slots)
            self.assertEqual([c[0] for c in r.trace if c[0] in ('sinf', 'cosf', 'tan')],
                             ['cosf', 'sinf', 'tan', 'tan'])
            shots = [c for c in r.trace if c[0] == 'shot']
            self.assertEqual(len(shots), 3)
            self.assertEqual(shots[0], ('shot', 5, projectile, origin, (6, 8, 0), 20,
                                        4 if projectile else 18, 512, NODE))
            self.assertEqual(shots[1][7], shots[2][7])
            self.assertAlmostEqual(shots[1][4][2], 10, places=4)
            self.assertAlmostEqual(shots[2][4][2], 10 / math.sqrt(3), places=4)
            self.assertEqual(r.trace[-6:], [('damage', 8), ('radius', 9)] +
                             [('effect', 11 + i, i) for i in range(4)])
            return r.trace

        for projectile in (0, 1):
            self.check('fire_projectile', run)

    def test_shot_at_path_from_attachment(self):
        def run(r):
            soldier(r)
            r.slot(VT, 288, lambda: PROP)
            r.wr(PROP + 76, DATA)
            r.wr(DATA, ITEM)
            r.wr(ITEM + 48, 2)
            r.wr(ITEM + 80 + 64, 6)
            r.wr(ITEM + 160 + 64, 77)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.slot(VT, 152, lambda: r.tracecall('matrix', r.rr(3)))
            r.at('__as__7CMatrixRC7CMatrix', lambda: r.rr(3))

            def multiply():
                self.assertEqual(r.rr(4), ITEM + 160)
                r.wf(r.rr(3) + 48, 3, 5, 7)

            r.at('Multiply__7CMatrixRC7CMatrixT1', multiply)
            r.at('AssetCRC__FPc', lambda: 17)
            r.at('GetWeaponPropertiesByCRC__14CWeaponFactoryiPi', lambda: 0)
            r.at('EvaluatePointOnPath__FifR8CVector3', lambda: r.wf(r.rr(4), 7, 10, 13))
            r.at('AdjustAim__FR8CVector3f', lambda: r.tracecall('aim', r.rf(r.rr(3)), r.fr(1)))
            r.at('CreateBullet__14CBulletFactoryibRC8CVector3T3f7EClsnIdfP10ISceneNode',
                 lambda: r.tracecall('shot', r.rf(r.rr(6)), r.rr(4), r.rr(5), r.fr(1), r.fr(2)))
            stack, slots = r.script([DATA, bits(0.25), OWNER, 42, bits(0.5), 77])
            r.call('BIFunc_FireProjectileAtPath__FPPiPv', stack, NODE)
            self.assertEqual(r.rd(stack), slots)
            self.assertEqual(r.trace, [('matrix', NODE), ('aim', (4, 5, 6), 0.25),
                                       ('shot', (3, 5, 7), 0, 1, 5, 1)])
            return r.trace

        self.check('fire_projectile_at_path', run)

    def test_explosion_at_attach_point(self):
        def run(r):
            soldier(r)
            r.slot(VT, 288, lambda: PROP)
            r.wr(PROP + 76, DATA)
            r.wr(DATA, ITEM)
            r.wr(ITEM + 48, 2)
            r.wr(ITEM + 80 + 64, 6)
            r.wr(ITEM + 160 + 64, 77)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.slot(VT, 152, lambda: r.tracecall('matrix', r.rr(3)))
            r.at('__as__7CMatrixRC7CMatrix', lambda: r.rr(3))

            def multiply():
                r.tracecall('attachment', r.rr(4))
                r.wf(r.rr(3) + 48, 3, 5, 7)

            def explode():
                r.tracecall('explode', r.rf(r.rr(5)), r.fr(1), r.fr(2), r.fr(3),
                            r.rr(6), r.rr(7), r.rr(8), r.rr(9))

            r.at('Multiply__7CMatrixRC7CMatrixT1', multiply)
            r.at('__10CExplosionR6CSceneRC8CVector3fff17EScriptBulletTypeP10ISceneNodebT8', explode)
            r.at('_._10CExplosion', lambda: r.tracecall('destroy'))
            stack, slots = r.script([0xffffffff, bits(2), bits(4), bits(8), attachment, OWNER])
            r.call('BIFunc_CreateExplosionAtAttachPoint__FPPiPv', stack, NODE)
            self.assertEqual(r.rd(stack), slots)
            self.assertEqual(r.trace, [('matrix', NODE), ('attachment', ITEM + offset),
                                       ('explode', (3, 5, 7), 2, 4, 8, 21, 0, 1, 1), ('destroy',)])
            return r.trace

        # A miss passes the address just beyond the array to Multiply.
        for attachment, offset in [(6, 80), (77, 160), (90, 240)]:
            with self.subTest(attachment=attachment):
                self.check('explosion_at_attach_point', run)

    def test_impact_visitor(self):
        def run(r):
            soldier(r)
            r.wr(addr('g_bInMultiplayerMode'), multiplayer)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 1, 2, 3))

            def visit():
                impact, sphere = r.rr(4), r.rr(5)
                self.assertEqual(sphere, impact + 16)
                r.tracecall('visit', r.rf(sphere + 12, 4), r.rf(impact + 48),
                            r.rd(impact + 60), r.rd(impact + 64), r.rf(impact + 72, 1))
                r.wr(impact + 68, closest)
                return 1

            r.at('VisitAllNodesInVolume__6CSceneRQ23dwit8IVisitor1Z10ISceneNodeRC7IVolumeQ210ISceneNode11EVolumeTypeb',
                 visit)
            r.at('DamageClosestObject__7CImpact', lambda: r.tracecall('damage', r.rd(r.rr(3) + 68)))
            r.at('_._7CImpact', lambda: r.tracecall('destroy'))
            args = ([OWNER] if explicit else []) + [bits(v) for v in (4, 5, 6, 7, 8, 9, 10)]
            stack, slots = r.script(args)
            r.call('BIFunc_' + ('Soldier_' if explicit else '') + 'CreateImpact__FPPiPv', stack, NODE)
            self.assertEqual(r.rd(stack), slots)
            radius = 8 if multiplayer and not explicit else 4
            self.assertEqual(r.trace[0], ('visit', (radius, 7, 9, 11), (5, 9, 10), 21, NODE, (9999,)))
            self.assertEqual(r.trace[1:], ([('damage', closest)] if closest else []) + [('destroy',)])
            return r.trace

        for explicit in (False, True):
            for multiplayer, closest in [(1, 0), (0, PROP), (1, PROP)]:
                self.check('soldier_create_impact' if explicit else 'create_impact', run)

    def test_teleport_search_order(self):
        def run(r):
            soldier(r)
            r.at('GetPlayer__C6CScenei', lambda: NODE)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 4, 5, 6))
            r.slot(VT, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.slot(VT, 184, lambda: r.wf(r.rr(4), 1, 0, 0))
            r.slot(VT, 632, lambda: r.tracecall('place', r.rf(r.rr(4))))
            r.at('SetAttached__11CAnimObjectb', lambda: r.tracecall('attach', r.rr(4)))
            r.at('GetCollisionDistLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P15CAIFilterObjectf',
                 lambda: r.fw(1, 10.0))

            def network():
                r.tracecall('try', r.rf(r.rr(3)))
                return len(r.trace) == match

            r.at('IsPointOnNetwork__13AIPathFindingRC8CVector3', network)
            stack, slots = r.script([])
            r.call('BIFunc_EmergencyTeleportToPlayer__FPPiPv', stack, NODE)
            order = [(4, 3, 6.5), (2, 5, 6.5), (6, 5, 6.5), (4, 7, 6.5)]
            self.assertEqual([p for _, p in r.trace[:-2]], order[:match or 4])
            self.assertEqual(r.trace[-2:], [('attach', 0), ('place', order[match - 1] if match else (4, 5, 16))])
            self.assertEqual(r.rd(stack), slots)
            return r.trace

        for match in (0, 1, 2, 3, 4):
            self.check('emergency_teleport', run)

    def test_ground_probe(self):
        def run(r):
            def cast():
                self.assertEqual(r.rf(r.rr(4)), (1, 2, -95))
                self.assertEqual((r.rr(5), r.fr(1)), (0, 100))
                r.fw(1, distance)

            r.at('GetCollisionDistLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P15CAIFilterObjectf', cast)
            r.wf(DATA, 1, 2, 5)
            r.call('FixTeleportLocation__FR8CVector3', DATA)
            self.assertEqual(r.rf(DATA), (1, 2, expected))
            return r.rf(DATA)

        for distance, expected in [(-1, 5), (4, 1.5)]:
            self.check('fix_teleport_location', run)

    def test_force_and_ejection(self):
        def run(r):
            soldier(r)
            r.slot(VT, 192, lambda: r.wf(r.rr(4), 0, 4, 0))
            r.slot(VT, 560, lambda: r.tracecall('push', r.rf(r.rr(4)), r.fr(1)))
            r.at('sqrtf', lambda: r.fw(1, math.sqrt(r.fr(1))))
            r.at('rand', lambda: 125)
            r.at('MathFunRandomReal__Fff', lambda: r.fw(1, 0.625))
            r.at('GetPlayer__C6CScenei', lambda: NODE)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.slot(VT, 152, lambda: r.wf(r.rr(4), 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0))
            for kind in (4, 0, 2):
                stack, slots = r.script([OWNER, kind, NODE, bits(7)])
                r.call('BIFunc_ApplyForceToObject__FPPiPv', stack, NODE)
                self.assertEqual(r.rd(stack), slots)
            stack, slots = r.script([OWNER, bits(9), 0, 0, bits(3)])
            r.call('BIFunc_EjectPlayerFromObject__FPPiPv', stack, NODE)
            self.assertEqual(r.rd(stack), slots + 20)
            self.assertEqual(len(r.trace), 3)
            self.assertAlmostEqual(r.trace[0][1][2], 0.55)
            self.assertEqual(r.trace[1:], [('push', (0, 1, 0.625), 7), ('push', (0, 1, 0), 3)])
            return r.trace

        self.check('apply_force', run)

    def test_relative_bearings(self):
        def run(r):
            soldier(r)
            r.wr(TARGET + 8, PROP)
            r.wf(DATA + 272, 5, 6, 7)
            r.slot(VT, 512, lambda: DATA)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 3, 4, 5))
            r.slot(VT, 184, lambda: r.wf(r.rr(4), 1, 0, 0))
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 8, 9, 10))

            def pan():
                r.tracecall('pan', r.rf(r.rr(3)), r.rf(r.rr(4)), r.rf(r.rr(5)))
                r.fw(1, 4)

            r.at('MathFunGetPanAngleDiffNoRoll__FP8CVector3N20', pan)
            r.at('MathFunNormalizeAngleNegativePiToPi__Ff', lambda: r.fw(1, -2.25))
            stack, slots = r.script([OWNER, TARGET] if between else [OWNER])
            name = 'GetRelativeBearingBetween' if between else 'GetTargetRelativeBearingFor'
            r.call('BIFunc_' + name + '__FPPiPv', stack, 0)
            self.assertEqual(r.rd(stack), slots)
            self.assertEqual(r.rd(slots), bits(-2.25))
            self.assertEqual(r.trace, [('pan', (3, 4, 5), (8, 9, 10) if between else (5, 6, 7), (1, 0, 0))])
            return r.trace

        for between in (False, True):
            self.check('relative_bearing_between' if between else 'target_relative_bearing', run)

    def test_relative_speed(self):
        def run(r):
            r.wr(NODE, VT)
            r.wr(PROP, VT)
            r.slot(VT, 288, lambda: NODE if valid else 0)
            r.slot(VT, 160, lambda: r.wf(r.rr(3), *(first if r.rr(4) == NODE else second)))
            r.at('GetPlayer__C6CScenei', lambda: PROP)
            r.at('sqrtf', lambda: r.fw(1, math.sqrt(r.fr(1))))
            r.at('printf', lambda: r.tracecall('message', r.text(r.rr(3))))
            first, second = (4, 6, 3), (1, 2, 3)
            stack, slots = r.script([])
            r.call('BIFunc_GetSpeedRelativeToPlayer__FPPiPv', stack, NODE)
            self.assertEqual(r.rd(slots), bits(5 if valid else 0))
            self.assertEqual(bool(r.trace), not valid)
            return r.trace

        for valid in (False, True):
            self.check('speed_relative_to_player', run)

    def test_move_point(self):
        def run(r):
            soldier(r)
            r.wf(DATA, 7, 8, 9)
            r.wr(TARGET + 8, ITEM)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 10, 20, 30))
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 2, 3, 4))
            r.at('GetMatrix__C13TriggerObjectR7CMatrix', lambda: r.wf(r.rr(4) + 16, 1, 0, 0))
            r.at('SetMovePoint__F14EMovePointTypeP10ISceneNodeR8CVector3f',
                 lambda: r.tracecall('move', r.rr(3), r.rr(4), r.rf(r.rr(5)), r.fr(1)))
            stack, slots = r.script(([OWNER] if explicit else []) + [kind, target, bits(3.5)])
            prefix = 'BIFunc_Soldier_' if explicit else 'BIFunc_'
            r.call(prefix + 'AISetMovePoint__FPPiPv', stack, NODE)
            self.assertEqual(r.rd(stack), slots)
            self.assertEqual(r.rd(slots), int(bool(target)))
            self.assertEqual(r.trace, [('move', kind if target else 3, NODE, expected, 3.5)])
            return r.trace

        for explicit in (False, True):
            for kind, target, expected in [(6, TARGET, (-1, -3, -4)), (10, TARGET, (0.5, 3, 4)),
                                           (11, DATA, (7, 8, 9)), (7, NODE, (10, 20, 30))]:
                self.check('ai_set_move_point', run)
        explicit, kind, target, expected = False, 4, 0, (10, 20, 30)
        self.check('ai_set_move_point', run)

    def test_grenade_priority(self):
        def run(r):
            soldier(r)
            r.wr(ITEM, TARGET)
            r.wr(TARGET + 4, PROP)
            r.slot(VT, 496, lambda: ITEM)
            r.slot(VT, 248, lambda: OWNER)
            r.slot(VT, 32, lambda: DATA)
            r.at('HasValidTarget__C12CAITargeting', lambda: valid)
            # Seed the native scratch word for the two cases with no attempted shot.
            r.wf(0x10FF0000 - 32, -99)

            def test():
                r.tracecall(round(r.fr(1) * 180 / 3.14159265))
                r.fw(1, 6.25 if len(r.trace) == success else -1)

            r.at('TestGrenadeShot__12CAITargetingf', test)
            choice = r.call('SetUpGrenadeShot__F13EGrenadeThrowP10ISceneNode', mask, NODE)
            self.assertEqual(choice, expected)
            self.assertEqual(r.trace, [(a,) for a in angles])
            self.assertEqual(r.rf(DATA + 176, 1)[0], 6.25 if choice else (-1 if angles else -99))
            return r.trace

        for valid, mask, success, angles, expected in [
                (1, 7, 1, [20], 1), (1, 7, 2, [20, 45], 2), (1, 5, 2, [20, 5], 4),
                (1, 7, 0, [20, 45, 5], 0), (0, 7, 0, [], 0), (1, 0, 0, [], 0)]:
            self.check('setup_grenade_shot', run)

    def test_path_selection(self):
        def run(r):
            r.wr(addr('g_aigAIFilterGlobalObject') + 12, OWNER)
            r.wr(OWNER, 2, DATA)
            r.wr(DATA, ITEM, 7, 3, PROP, 4, 17)
            r.at('Expand__20CAISplinePathSegmentfR8CVector3',
                 lambda: r.tracecall('expand', r.rr(3), r.fr(1), r.rr(4)))
            r.fw(1, fraction)
            r.call('EvaluatePointOnPath__FifR8CVector3', 17, TARGET)
            self.assertEqual(r.trace, [('expand', PROP + index * 80, local, TARGET)])
            return r.trace

        for fraction, index, local in [(0, 0, 0), (0.625, 2, 0.5), (1, 4, 0)]:
            self.check('evaluate_point_on_path', run)

    def test_machine_gun_props(self):
        def run(r):
            soldier(r)
            r.wr(ITEM + 32, TARGET)
            r.wr(TARGET, VT)
            r.wr(PROP, VT)
            r.slot(VT, 288, lambda: PROP)
            r.slot(VT, 800, lambda: r.tracecall('attach', r.rr(4), r.text(r.rr(5)), r.rr(6)))
            r.slot(VT, 808, lambda: r.tracecall('detach', r.text(r.rr(4))))
            for action, args in [('Attach', [OWNER, ITEM, hand, 33]), ('Detach', [OWNER, hand])]:
                stack, slots = r.script(args)
                r.call('BIFunc_' + action + 'MMGProp__FPPiPv', stack, 0)
                self.assertEqual(r.rd(stack), slots)
            self.assertEqual(r.trace, [('attach', PROP, name, 33), ('detach', name)])
            return r.trace

        for hand, name in enumerate(('lt_hand', 'rt_hand')):
            self.check('mmg_props', run)

    def test_drop_or_destroy(self):
        def run(r):
            soldier(r)
            r.wr(PROP, VT)
            r.wr(TARGET + 848, 0x103)

            def detach():
                r.tracecall('detach', r.text(r.rr(4)))
                return PROP

            r.slot(VT, 808, detach)
            r.slot(VT, 776, lambda: TARGET)
            r.slot(VT, 248, lambda: OWNER)
            trace(r, 'Add__6CSceneR10ISceneNodeP10ISceneNode', 3)
            trace(r, 'DelayDestroyObject__FP10BSGO_Basic', 1)
            r.call('DetachFromSoldier__FibP10ISceneNode', slot, drop, NODE)
            self.assertEqual(r.trace[0], ('detach', name))
            self.assertEqual(r.trace[1][1:], (addr('g_scene'), PROP, 0) if drop else (GAME,))
            self.assertEqual(r.rd(TARGET + 848), 0x20000103 if drop else 0x103)
            return r.trace

        for slot, name in enumerate(('lt_hand', 'rt_hand', 'JO_gun', 'JO_prop')):
            for drop in (0, 1):
                self.check('detach_soldier_item', run)

    def test_fog_params(self):
        def run(r):
            fog = addr('g_fog')
            r.wr(OWNER + 8, DATA)
            for index, value in enumerate([60, 101, 224, bits(8), bits(92)], 8):
                r.wr(DATA + 4 * index, ITEM + 16 * index)
                r.wr(ITEM + 16 * index + 8, value)
            trace(r, 'TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_',
                  2, OWNER if resource else 0)
            r.at('Get__Q24EAGL6Device', lambda: GAME)
            r.at('GetCurrentRenderContext__CQ24EAGL6Device', lambda: NODE)
            r.at('SetW__4CFog', lambda: r.tracecall('w', r.rd(fog + 80), r.rd(fog + 88)))
            suffix = '__Q24EAGL26RenderContextExtensionBase'
            r.at('SetFogColour' + suffix + 'GQ24EAGL6Colour',
                 lambda: r.tracecall('colour', r.rr(3), r.rd(r.rr(4))))
            for field in ('Start', 'End'):
                r.at('SetFog' + field + suffix + 'f', lambda f=field: r.tracecall(f, r.fr(1)))
            args = [] if default else [bits(n) for n in (5, 55, red, 15, 17)]
            stack, slots = r.script(args)
            before = memory(r, fog, 92)
            r.call('BIFunc_Set' + ('Default' if default else '') + 'FogParams__FPPiPv', stack, 0)
            self.assertEqual(r.rd(stack), slots)
            if colour is None:
                self.assertEqual(memory(r, fog, 92), before)
                self.assertEqual(len(r.trace), 1)
            else:
                self.assertEqual(r.rd(fog + 68), colour)
                self.assertEqual(r.trace[-5], ('colour', NODE + 16, (colour >> 1) & 0x7F7F7F7F))
                self.assertEqual(r.trace[-3], ('Start', 8 if default else 5))
                self.assertEqual(r.trace[-1], ('End', 92 if default else 55))
            return r.trace, memory(r, fog, 92)

        for default, resource, red, colour in [(0, 0, 50, 0x320F11FF), (0, 0, -1, 0xFF00FFFF),
                                                (0, 1, -1, 0x3C65E0FF), (1, 1, 0, 0x3C65E0FF),
                                                (1, 0, 0, None)]:
            self.check('set_default_fog_params' if default else 'set_fog_params', run)
