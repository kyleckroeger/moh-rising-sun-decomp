"""GR8E69 PowerPC checks for the pose-blender transition paths and deleting destructor."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

EVAL = 'Eval__Q28EAGLAnim13FnPoseBlenderffPf'
SQT = 'EvalSQT__Q28EAGLAnim13FnPoseBlenderfPfPCQ28EAGLAnim8BoneMask'
DTOR = '_._Q28EAGLAnim13FnPoseBlender'
OBJ, SKEL, MASK, OUTPUT, FIRST, SECOND, CHILD, VTABLE = [
    0x10100000 + i * 0x10000 for i in range(8)
]


def transition(r, sqt, time, root, mask=None, fail=None, reset=(1, 1)):
    # Two bones with 12 floats per bone. Keep output and both temporary poses distinct.
    r.wr(OBJ + 12, SKEL, FIRST, SECOND, CHILD, CHILD + 16)
    r.wf(OBJ + 32, 1, 3)
    r.wr(OBJ + 40, root)
    r.wf(OBJ + 128, 4, 8, 12)
    r.wr(OBJ + 140, *reset)
    r.wr(SKEL + 8, 2)
    r.wr(CHILD, VTABLE)
    r.wr(CHILD + 16, VTABLE)
    r.wf(OUTPUT, *([-99] * 24))
    if mask is not None:
        r.wr(MASK, mask)

    def child():
        idx = (r.rr(3) - CHILD) // 16
        out = r.rr(4)
        r.tracecall('child', idx, out, r.fr(1), r.rr(5) if sqt else r.fr(2))
        sign = 1 if idx == 0 else -1
        r.wf(out, *([1, 2, 3, 0, 0, 0, 0, sign, 4 + 4 * idx, 6, 8, 0] * 2))
        return int(idx != fail)

    def extract():
        r.tracecall('extract')
        r.wf(r.rr(4), 0, 0, 0, 1)
        r.wf(r.rr(5), 20, 24, 28, 0)

    r.slot(VTABLE, 56 if sqt else 32, child)
    r.at('GetStillPose__CQ28EAGLAnim8SkeletonPfPCQ28EAGLAnim8BoneMask',
         lambda: r.tracecall('reset', r.rr(3), r.rr(4), r.rr(5)))
    r.at('BuildSQT__Q24EAGL9Transformffffffffff',
         lambda: r.tracecall('build', *(r.fr(i) for i in range(1, 9)), *r.rf(r.rr(1) + 8, 2)))
    r.at('PostMult__Q24EAGL9TransformRCQ24EAGL9Transform',
         lambda: r.tracecall('align', r.rr(4)))
    r.at('ExtractQuatTrans__CQ24EAGL9TransformP6COORD4T1', extract)
    r.at('sqrtf', r.sqrt)
    r.fw(1, time if sqt else time - 0.5)
    r.fw(2, time)
    if sqt:
        result = r.call(SQT, OBJ, OUTPUT, MASK if mask is not None else 0)
    else:
        r.call(EVAL, OBJ, OUTPUT)
        result = None
    return result, r.trace, r.rf(OUTPUT, 24), memory(r, FIRST, 96), memory(r, SECOND, 96)


def destroy(r, flags):
    r.wr(OBJ, VTABLE)
    r.wr(addr('_12EAGLInternal.EAGLFree'), 0x80001000)
    r.hooks[0x80001000] = lambda: r.tracecall('free', r.rr(3), r.rr(4))
    r.call(DTOR, OBJ, flags)
    return r.rd(OBJ), r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class PoseBlender(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('eagl_anim_fn_pose_blender')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build eagl_anim_fn_pose_blender first')

    def check_case(self, *args, **kwargs):
        expected = transition(Run(), *args, **kwargs)
        actual = transition(Run(self.path), *args, **kwargs)
        self.assertEqual(actual, expected)
        return actual[:3]

    def test_endpoints_and_child_failure(self):
        for sqt in (False, True):
            _, calls, _ = self.check_case(sqt, 4, 0)
            self.assertEqual(calls, [('child', 0, OUTPUT, 3, 0) if sqt else ('child', 0, OUTPUT, 2.5, 3)])
            _, calls, out = self.check_case(sqt, 12, 0)
            self.assertIn(('align', OBJ + 64), calls)
            self.assertEqual(out[8:11], (20, 24, 28))
        _, calls, _ = self.check_case(True, 14, 1, mask=1)
        self.assertEqual(calls, [('child', 1, OUTPUT, 11, MASK)])
        for fail, time in [(0, 4), (1, 12), (0, 8), (1, 8)]:
            result, calls, _ = self.check_case(True, time, 0, fail=fail)
            self.assertEqual(result, 0)
            self.assertEqual(calls[-1][:2], ('child', fail))

    def test_rotation_masks_and_root_offsets(self):
        for sqt in (False, True):
            _, calls, out = self.check_case(sqt, 8, -1, reset=(0, 1))
            self.assertEqual(calls[0], ('reset', SKEL, SECOND, 0))
            self.assertEqual(out[4:11], (0, 0, 0, 1, 6, 6, 8))
            _, _, out = self.check_case(sqt, 8, 0)
            self.assertEqual(out[8:11], (12, 15, 18))
            _, _, out = self.check_case(sqt, 8, 1)
            self.assertEqual(out[8:12], (-99, 6, 8, 0))
            self.assertEqual(out[20:23], (-99, -99, -99))
        for root in (-1, 0, 1):
            for mask in range(4):
                result, calls, out = self.check_case(True, 8, root, mask)
                self.assertEqual(result, 1)
                self.assertEqual(out[7], 1 if mask & 1 else -99)
                self.assertEqual(out[19], 1 if mask & 2 else -99)
                self.assertEqual(('align', OBJ + 64) in calls, root >= 0 and bool(mask & (1 << root)))

    def test_delete_flag_and_extent(self):
        for flags in range(4):
            expected = (addr('_vt.Q28EAGLAnim11FnAnimSuper'), [('free', OBJ, 160)] if flags & 1 else [])
            for r in (Run(), Run(self.path)):
                self.assertEqual(destroy(r, flags), expected)
