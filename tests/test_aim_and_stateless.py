"""Isolated PowerPC comparisons against GR8E69. Uses optional Unicorn and local builds."""
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, MAP, SLOTS, TIMES, OUTPUT, MASK = [0x10100000 + i * 0x10000 for i in range(6)]
AIM = 'Q34EALA9Character11AimModifier'
F3 = '__Q28EAGLAnim13FnStatelessF3fPfPCQ28EAGLAnim8BoneMask'


def aim_lifecycle(r, first, last, tip, delete):
    r.u.mem_write(OBJ, b'\xa5' * 364)
    r.wr(MAP + 8, 6)
    for i, parent in enumerate((-1, 0, 1, 1, 3, 4)):
        r.wr(MAP + 16 + 112 * i + 12, parent)
    for name, operation in [('sinf', math.sin), ('cosf', math.cos)]:
        def trig(name=name, operation=operation):
            r.tracecall(name, r.fr(1))
            r.fw(1, operation(r.fr(1)))
        r.at(name, trig)
    trace(r, 'DWI_free', 1)
    trace(r, '__builtin_delete', 1)
    r.call('__' + AIM + 'PQ44EALA9Character11AimModifier6Client', OBJ, SLOTS)
    states = [memory(r, OBJ, 364)]
    r.fw(1, 2.5)
    r.fw(2, 0.625)
    r.call('Init__' + AIM + 'PCQ28EAGLAnim8Skeletonffiii', OBJ, MAP, first, last, tip)
    states.append(memory(r, OBJ, 364))
    for enabled in (1, 0):
        r.wr(OBJ + 16, 1)
        r.call('SetEnabled__' + AIM + 'b', OBJ, enabled)
        states.append(memory(r, OBJ, 364))
    r.call('_._' + AIM, OBJ, delete)
    states.append(memory(r, OBJ, 364))
    return states, r.trace


def modify_pose(r, enabled, reset, active, step, path_length, count):
    def get_target():
        r.tracecall('target', r.rr(3))
        r.wf(r.rr(4), 2, 4, 1)

    def get_transform():
        r.tracecall('transform', r.rr(3))
        r.wf(r.rr(4), 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, -2, 0, 1)

    # The client returns a world-space point and a translated transform.
    # The original EAGL transform operations execute on both sides.
    r.wr(SLOTS, MAP)
    r.slot(MAP, 16, get_target)
    r.slot(MAP, 8, get_transform)
    r.at('sqrtf', r.sqrt)
    r.at('cosf', lambda: r.fw(1, math.cos(r.fr(1))))
    r.wr(OBJ + 8, enabled, reset, active, 0, 1, 2)
    r.wf(OBJ + 32, 2.5, 1, 0.75, math.cos(0.375), math.sin(0.375), 0.9)
    r.wr(OBJ + 56, SLOTS)
    # Opposite signs exercise both interpolation branches.
    for i, sign in enumerate((1, -1)):
        r.wr(OBJ + 60 + i * 20, 1 - i)
        r.wf(OBJ + 64 + i * 20, 0.6, 0, 0, 0.8 * sign)
    r.wr(OBJ + 220, 0, 1, 2)
    r.wr(OBJ + 316, OBJ + 60, 0, count, 8, 0, -1)
    r.wr(OBJ + 340, OBJ + 220, 0, path_length, 24, 0, -1)
    for i in range(3):
        r.wf(OUTPUT + i * 48, 1, 1, 1, 1, 0, 0, 0, 1, 0.125 * i, 0, 0, 1)
    r.wf(OUTPUT + 2 * 48 + 16, 0, 0, 0.6, 0.8)
    r.fw(1, step)
    r.call('ModifyPose__' + AIM + 'fPf', OBJ, OUTPUT)
    return memory(r, OBJ, 364), memory(r, OUTPUT, 144), r.trace


def sample(r, entry, time, mask, interpolate=False, sparse=False, fps=False, previous=0):
    r.wr(OBJ + 12, MAP)
    r.u.mem_write(OBJ + 16, struct.pack('>HBBI', previous, fps, 2, 0))
    r.wr(MAP + 8, TIMES if sparse else 0, SLOTS)
    r.u.mem_write(MAP + 16, struct.pack('>HBB', 3, 3, 1))
    r.u.mem_write(SLOTS, struct.pack('>4H', 0, 12, 24, 36))
    r.u.mem_write(TIMES, struct.pack('>2H', 2, 6))
    for i in range(3):
        r.wf(MAP + 24 + i * 32 + 16, 0.125, -(i + 1), 0.25)
    data = MAP + 24 + 3 * 32
    r.u.mem_write(data, struct.pack('>27h', *range(-13, 14)))
    # There are 54 bytes of key data. Skip two padding bytes before constants.
    r.wf(data + 56, 1.5, 2.25, -4.0)
    r.wr(MASK, mask or 0)
    r.u.mem_write(OUTPUT, b'\x55' * 192)
    r.fw(1, time)
    r.fw(2, 0.25)
    params = (interpolate, 1) if entry != 'EvalSQT' else ()
    result = r.call(entry + F3 + ('bif' if params else ''), OBJ, OUTPUT,
                    MASK if mask is not None else 0, *params)
    return result, memory(r, OBJ, 24), memory(r, OUTPUT, 192)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class AimAndStateless(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def linked(self, name, *parts):
        if not all((native(n) / 'compiled.elf').exists() for n in (name, *parts)):
            self.skipTest('Build the animation units and comparisons first')
        r = Run(native(name))
        for part in parts:
            e = ppc.Elf32((native(part) / 'compiled.elf').read_bytes())
            for s in e.sections:
                if s['flags'] & 2 and s['size']:
                    r.u.mem_write(s['address'], bytes(s['size']) if s['type'] == 8 else e.contents(s))
        return r

    def test_aim_joint_order_and_disable(self):
        for case in ((1, 4, 5, 0), (3, 3, -1, 1)):
            with self.subTest(case=case):
                code = self.linked('ai_AimBase', 'ai_AimInit', 'ai_AimDtor', 'ai_AimPose')
                result = aim_lifecycle(code, *case)
                self.assertEqual(aim_lifecycle(Run(), *case), result)
                states, _ = result
                if case[2] == 5:
                    self.assertEqual(struct.unpack_from('>5I', states[1], 220), (0, 1, 3, 4, 5))
                    self.assertEqual(struct.unpack_from('>I4f', states[1], 60), (4, 0, 0, 0, 1))
                self.assertEqual(struct.unpack_from('>3I', states[3], 8), (0, 1, 0))
                self.assertEqual(struct.unpack_from('>f', states[3], 36), (1.0,))

    def test_aim_pose(self):
        cases = [(0, 0, 0, 0.125, 3, 2), (0, 1, 0, 0.125, 3, 2),
                 (0, 1, 0, 0.25, 3, 2), (1, 0, 1, 0.125, 3, 2),
                 (1, 0, 0, 0.125, 3, 2), (1, 0, 0, 0.5, 2, 2),
                 (1, 0, 0, 0.125, 0, 0)]
        for case in cases:
            with self.subTest(case=case):
                enabled, reset, active, step, _, count = case
                result = modify_pose(self.linked('ai_AimModify'), *case)
                self.assertEqual(result, modify_pose(Run(), *case))
                state, pose, log = result
                expected = [('target', SLOTS), ('transform', SLOTS)] if enabled and not active else []
                self.assertEqual(log, expected)
                self.assertEqual(struct.unpack_from('>f', state, 36)[0], 1 - 4 * step if reset else 1)
                if reset and step == 0.25:
                    self.assertEqual(struct.unpack_from('>I', state, 12)[0], 0)
                    for i in range(count):
                        self.assertEqual(struct.unpack_from('>4f', state, 64 + i * 20), (0, 0, 0, 1))
                rotations = [struct.unpack_from('>4f', pose, 16 + i * 48) for i in range(2)]
                for q in rotations:
                    self.assertAlmostEqual(sum(x * x for x in q), 1, places=5)
                changed = any(q != (0, 0, 0, 1) for q in rotations)
                self.assertEqual(changed, bool(count and (enabled or reset)))

    def test_quaternion_key_cache(self):
        def evaluate(r, fast, masked, reverse):
            bins = MAP + (50 if fast else 42)
            ranges = MAP + 256 if fast else MAP + 18
            prev, following = MAP + 320, MAP + 352
            # Two animated bones, two four-key bins. Each bin starts with two
            # six-byte samples, then three pairs of three-byte deltas.
            r.u.mem_write(MAP + 4, struct.pack('>HBBIIBB', 8, 2, 0, 0, SLOTS, 2, 0))
            r.u.mem_write(SLOTS, bytes([0, 1]))
            r.u.mem_write(bins, bytes(range(60)))
            r.wr(OBJ + 12, MAP, ranges, bins, 30, -1, prev, prev)
            if fast:
                r.wf(ranges, *([0.0] * 4 + [0.125] * 4) * 2)
                r.wr(OBJ + 40, -1, following, following, 0, 0, 0)
                kind = '12FnDeltaQFast'
            else:
                r.at('sqrtf', r.sqrt)
                r.u.mem_write(ranges, struct.pack('>12H', *([32768] * 3 + [4096] * 3) * 2))
                r.wr(OBJ + 40, 0, 0)
                kind = '8FnDeltaQ'
            r.wr(OBJ, addr('_vt.Q28EAGLAnim' + kind))
            symbol = 'EvalSQT__Q28EAGLAnim' + kind + 'fPfPCQ28EAGLAnim8BoneMask'
            r.wr(MASK, 1)
            r.wr(addr('_Q28EAGLAnim6FnAnim.gReverseDeltaSumEnabled'), reverse)
            r.u.mem_write(prev, bytes(64))
            samples = []
            # Reuse the same key, advance, rewind, interpolate, consume the
            # next-key cache and finally cross the bin boundary.
            for time in (1, 1, 3, 1, 1.5, 2, 4):
                r.u.mem_write(OUTPUT, b'\x55' * 96)
                r.fw(1, time)
                result = r.call(symbol, OBJ, OUTPUT, MASK if masked else 0)
                samples.append((result, r.rd(OBJ + 28), r.rd(OBJ + 40),
                                memory(r, OUTPUT, 96), memory(r, prev, 64)))
            return samples

        for unit in ('FnDeltaQ', 'FnDeltaQFast'):
            fast = unit == 'FnDeltaQFast'
            for masked in (False, True):
                for reverse in (False, True):
                    with self.subTest(unit=unit, masked=masked, reverse=reverse):
                        args = fast, masked, reverse
                        samples = evaluate(self.linked(unit), *args)
                        self.assertEqual(samples, evaluate(Run(), *args))
                        # Only regular masked evaluation invalidates the previous key.
                        keys = [0xffffffff] * 7 if masked and not fast else [1, 1, 3, 1, 1, 2, 4]
                        self.assertEqual([s[1] for s in samples], keys)
                        self.assertEqual(samples[0], samples[1])
                        self.assertNotEqual(samples[1][3], samples[2][3])
                        if fast:
                            self.assertEqual(samples[4][2], 2)
                        for result, _, _, output, _ in samples:
                            self.assertEqual(result, 1)
                            self.assertEqual(output[64:80] == b'\x55' * 16, masked)

    def test_stateless_vectors(self):
        for entry, suffix, masks in [('EvalSQTfast', 'fast', (None, 5)),
                                     ('EvalSQTMask', 'eval', (0, 1, 2, 5, 7))]:
            original = Run()
            code = self.linked('eagl_anim_fn_stateless_f3_' + suffix)
            for mask in masks:
                for lerp in (False, True):
                    with self.subTest(entry=entry, mask=mask, lerp=lerp):
                        args = entry, 1.25, mask, lerp
                        value = sample(code, *args)
                        self.assertEqual(value, sample(original, *args))
                        if mask == 2:
                            # Skipped slots consume no packed triple. The constant uses mask bit zero.
                            self.assertEqual(value[2][:48], b'\x55' * 48)
                            self.assertEqual(value[2][144:], b'\x55' * 48)
                        if mask is None or mask & 1:
                            self.assertEqual(struct.unpack_from('>3f', value[2], 144), (1.5, 2.25, -4.0))

    def test_stateless_time_selection(self):
        code = self.linked('eagl_anim_fn_stateless_f3_eval')
        original = Run()
        for time, sparse, fps, previous, mask in [
            (0, False, False, 0, None), (0.75, False, True, 0, 7), (2, False, False, 0, 2),
            (0.5, True, False, 2, 5), (4.25, True, False, 0, None), (2, True, False, 2, 3),
            (6, True, False, 0, 7)
        ]:
            with self.subTest(time=time, sparse=sparse, fps=fps, previous=previous, mask=mask):
                args = 'EvalSQT', time, mask, False, sparse, fps, previous
                self.assertEqual(sample(code, *args), sample(original, *args))

    def test_companion_map_binding(self):
        def bind(r):
            r.u.mem_write(MAP - 24, b'\xa5' * 24)
            r.u.mem_write(SLOTS - 24, b'\x5a' * 24)
            r.wr(MAP + 16, SLOTS)
            r.call('InitAnimMemoryMap__Q28EAGLAnim10StatelessQPQ28EAGLAnim13AnimMemoryMap', MAP)
            parent = memory(r, MAP - 24, 44)
            child = memory(r, SLOTS - 24, 24)
            r.call('InitAnimMemoryMap__Q28EAGLAnim11StatelessF3PQ28EAGLAnim13AnimMemoryMap', TIMES)
            return parent, child, memory(r, TIMES - 24, 24)

        code = self.linked('eagl_anim_stateless_q_init', 'eagl_anim_stateless_f3_init')
        actual = bind(code)
        self.assertEqual(actual, bind(Run()))
        self.assertEqual(actual[0][4:24], b'\xa5' * 20)
        self.assertEqual(struct.unpack_from('>I', actual[0], 40), (SLOTS - 24,))
        self.assertEqual(struct.unpack_from('>I', actual[1], 12), (SLOTS,))
        self.assertEqual(actual[1][:4], actual[2][:4])

    def test_pose_mirror_success_and_failure(self):
        def evaluate(r, enabled, success):
            r.wr(OBJ + 12, MAP, TIMES, SLOTS, 1, enabled)
            r.wr(MAP, MASK)
            r.slot(MASK, 56, lambda: r.tracecall('source', r.rr(4), r.rr(5), r.fr(1)) or success)
            trace(r, 'MirrorPose__Q28EAGLAnim8SkeletonPfT1bPCQ28EAGLAnim8BoneMask', 5)
            r.fw(1, 0.75)
            value = r.call('EvalSQT__Q28EAGLAnim12FnPoseMirrorfPfPCQ28EAGLAnim8BoneMask',
                           OBJ, OUTPUT, MASK + 0x100)
            return value, r.trace

        for enabled, success in ((0, 1), (1, 1), (1, 0)):
            actual = evaluate(self.linked('eagl_anim_pose_adapters'), enabled, success)
            self.assertEqual(actual, evaluate(Run(), enabled, success))
            self.assertEqual(actual[0], success)
            self.assertEqual(len(actual[1]), 1 + (enabled and success))

    def test_event_blend_and_graft_call_order(self):
        def evaluate(r, time, mode):
            r.wr(MAP, MASK)
            r.wr(MAP + 128, MASK)
            r.slot(MASK, 32, lambda: r.tracecall('eval', r.rr(3), r.rr(4), r.fr(1), r.fr(2)))
            r.wr(OBJ + 12, MAP, MAP + 128)
            r.wf(OBJ + 20, 1, 2, 3, 5)
            r.wr(OBJ + 40, mode)
            r.fw(1, time - 0.5)
            r.fw(2, time)
            r.call('Eval__Q28EAGLAnim14FnEventBlenderffPf', OBJ, OUTPUT)
            r.wr(OBJ + 12, SLOTS, 2)
            r.wr(SLOTS, MAP + 128, MAP)
            r.call('Eval__Q28EAGLAnim7FnGraftffPf', OBJ, OUTPUT)
            return r.trace

        for time, mode, count in [(3, 2, 1), (4, 0, 1), (4, 1, 1), (4, 2, 2), (5, 2, 1)]:
            r = self.linked('eagl_anim_event_blend_eval', 'eagl_anim_pose_adapters')
            actual = evaluate(r, time, mode)
            self.assertEqual(actual, evaluate(Run(), time, mode))
            self.assertEqual(len(actual), count + 2)
            self.assertEqual([v[1] for v in actual[-2:]], [MAP + 128, MAP])

    def test_pool_pop_and_carve(self):
        def allocate(r):
            prefix = '_Q28EAGLAnim17MemoryPoolManager.'
            cursor = ppc.symbols[prefix + 'gMemoryPoolFree']['address']
            fixed = ppc.symbols[prefix + 'gFreeList']['address'] + 12
            bucket = ppc.symbols[prefix + 'gSizeFreeList']['address'] + 4
            sizes = ppc.symbols[prefix + 'gFreeListSize']['address']
            r.u.mem_write(sizes + 6, struct.pack('>H', 80))
            r.wr(cursor, MAP)
            r.wr(fixed, SLOTS)
            r.wr(bucket, OUTPUT)
            r.wr(SLOTS, 0)
            r.wr(OUTPUT, 0)
            result = []
            for _ in range(2):
                result.append(r.call('NewBlockByIdxAux__Q28EAGLAnim17MemoryPoolManagerUs', OBJ, 3))
                result.append(r.call('NewBlockAux__Q28EAGLAnim17MemoryPoolManagerUi', OBJ, 23))
            return result, r.rd(cursor), r.rd(fixed), r.rd(bucket), r.rd(MAP + 80)

        actual = allocate(self.linked('eagl_anim_pool_new_blocks'))
        self.assertEqual(actual, allocate(Run()))
        self.assertEqual(actual, ([SLOTS, OUTPUT, MAP, MAP + 84], MAP + 116, 0, 0, 1))

    def test_attribute_lookup(self):
        def read(r, key):
            r.wr(MAP, 3, 1 << 16, SLOTS, 37 << 16, TIMES, 0xffff0000, MASK)
            r.wr(OBJ, key << 16)
            r.wr(OUTPUT, 1234)
            name = 'GetAttribute__CQ28EAGLAnim14AttributeBlockGQ28EAGLAnim11AttributeIdRPv'
            return r.call(name, MAP, OBJ, OUTPUT), r.rd(OUTPUT)

        for key, expected in [(1, SLOTS), (37, TIMES), (38, 1234), (65535, MASK)]:
            actual = read(self.linked('eagl_anim_attribute_lookup'), key)
            self.assertEqual(actual, read(Run(), key))
            self.assertEqual(actual[1], expected)

    def test_find_state_skips_equal_timestamp(self):
        def search(r, fields, accept):
            r.wr(OBJ + 12, MAP)
            r.u.mem_write(MAP + 6, struct.pack('>HBB', 3, fields, 8))
            r.wr(MASK, SLOTS)
            r.slot(SLOTS, 8, lambda: r.rd(r.rr(4)) == accept)

            def decode():
                r.tracecall('decode', r.rr(4))
                r.wr(r.rr(5), r.rd(r.rr(4)))

            r.at('Decode__CQ28EAGLAnim14FnRawStateChanPUcT1', decode)
            base = MAP + (12 if fields == 1 else 16)
            for i in range(3):
                r.wf(base + i * 8, float(i))
                r.wr(base + i * 8 + 4, i)
            r.fw(1, 1)
            r.wf(OUTPUT, -1)
            status = r.call('FindTime__Q28EAGLAnim14FnRawStateChanRCQ28EAGLAnim9StateTestfRf',
                            OBJ, MASK, OUTPUT)
            return status, r.rf(OUTPUT, 1), r.trace

        for fields, accept in ((1, 2), (2, 1)):
            actual = search(self.linked('eagl_anim_raw_state_find'), fields, accept)
            self.assertEqual(actual, search(Run(), fields, accept))
            self.assertEqual(actual[1], (2.0,) if accept == 2 else (-1.0,))
            self.assertEqual(len(actual[2]), 1)
