"""Isolated GR8E69 script checks against native PowerPC builds with stubbed callees."""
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
