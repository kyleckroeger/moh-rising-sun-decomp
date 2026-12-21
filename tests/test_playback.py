"""Compare isolated character playback routines on PowerPC with controlled poses."""

import math
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

OBJ, ANIM, PARENT, STATE, CHOREO, CLIENT, SKEL, DATA, EAGL, MASK, POSE, VT = (
    0x10010000 + 0x1000 * i for i in range(12)
)
CHAR = "Q34EALA9Character"
PLAY = CHAR + "8Playback"
TASK = CHAR + "4Task"
ANIMATION = CHAR + "9Animation"
SKELETON = CHAR + "8Skeleton"
SAMPLE = "GetRootTransform__" + ANIMATION + "PfP" + SKELETON + "fR6COORD3R6COORD4"
EVAL = "EvalSQT__" + ANIMATION + "P" + SKELETON + "fPfPCQ28EAGLAnim8BoneMask"
STILL = "GetStillPose__CQ28EAGLAnim8SkeletonPfPCQ28EAGLAnim8BoneMask"
IDENTITY = (0, 0, 0, 1)


def setup(r, mask=0):
    r.wr(OBJ + 44, PARENT + 8)
    r.wr(OBJ + 52, ANIM)
    r.wr(PARENT + 4, VT)
    r.wr(CHOREO + 4, VT + 256)
    r.wr(CLIENT, VT + 512)
    r.wr(SKEL, DATA)
    r.wr(DATA + 12, EAGL)
    r.at("Current__" + CHAR + "13Choreographer", lambda: CHOREO)
    r.slot(VT + 256, 56, lambda: CLIENT)
    r.slot(VT + 256, 80, lambda: mask)
    r.slot(VT + 512, 16, lambda: SKEL)
    r.slot(VT, 104, lambda: r.trace.append(("cycle", r.rr(3))))
    r.slot(VT, 112, lambda: r.trace.append(("duration", r.rr(3), r.fr(1))))
    r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)) or r.rr(3))


def constructor(r, loops):
    setup(r)
    r.wr(STATE, STATE + 0x100)
    r.wr(ANIM, 1)
    r.at("__" + TASK + "P" + CHAR + "5StateUiP" + TASK, lambda: OBJ)
    r.at("GetState__C" + TASK, lambda: STATE + 0x100)

    def cache():
        assert (r.rr(4), r.rr(5)) == (STATE + 0x100, 17)
        r.wr(r.rr(3), ANIM)

    def sample():
        r.trace.append(("sample", r.fr(1)))
        assert r.rr(3) == ANIM and r.rr(5) == SKEL
        r.wf(r.rr(6), r.fr(1), 2, 3)
        r.wf(r.rr(7), 0, 0, 2, 0)

    r.at("Cache__" + CHAR + "5StateUi", cache)
    r.at("GetDuration__" + ANIMATION, lambda: r.fw(1, 2.0))
    r.at(SAMPLE, sample)
    r.fw(1, 0.375)
    ctor = "__" + PLAY + "RQ34EALA8Resourcet7Pointer1Z" + CHAR + "5StateUiP" + TASK + "UiPCcfUi"
    assert r.call(ctor, OBJ, STATE, 4, PARENT, 17, STATE + 128, loops) == OBJ
    assert r.trace == [("duration", PARENT, 2 * loops), ("sample", 0), ("sample", 2)]
    assert r.rd(ANIM) == 1
    assert r.rf(OBJ + 56, 4) == (0.375, 0, 2 * loops, 2)
    assert r.rf(OBJ + 108) == (0, 2, 3)
    assert r.rf(OBJ + 168, 4) == r.rf(OBJ + 184, 4) == (0, 0, -0.5, 0)
    assert r.rf(OBJ + 200, 4) == IDENTITY
    assert r.rf(OBJ + 224, 1) == (0.375,)
    return r.trace, bytes(r.u.mem_read(OBJ, 232))


def rotation(r, sign):
    setup(r)
    r.wf(OBJ + 64, 6, 2)

    def sample():
        r.trace.append(r.fr(1))
        r.wf(r.rr(6), 1, 2, 3)
        if not r.fr(1) or not sign:
            r.wf(r.rr(7), *IDENTITY)
        else:
            r.wf(r.rr(7), 0, 0, sign * 0.6, 0.8)

    r.at(SAMPLE, sample)
    r.at("sqrtf", r.sqrt)
    r.at("atan2f", lambda: r.fw(1, math.atan2(r.fr(1), r.fr(2))))
    r.call("GetTotalRootZAxisRotation__" + PLAY, OBJ)
    assert r.trace == [0, 6]
    assert abs(r.fr(1) - sign * 2 * math.atan2(0.6, 0.8)) < 1e-6
    return r.fr(1)


def sample_pose(r, case):
    data, time = case
    setup(r)
    if not data:
        r.wr(SKEL, 0)

    def evaluate():
        assert r.rr(4) == SKEL and r.rr(5) == POSE
        assert r.rf(POSE + 32) == (0, 0, 0)
        assert bytes(r.u.mem_read(r.rr(6), 32)) == b"\xff" * 32
        r.trace.append(("eval", r.fr(1)))
        r.wf(POSE + 16, 0, 0, 0, 1, r.fr(1), 2, 3)

    r.at(STILL, lambda: r.trace.append(("still", r.rr(3))))
    r.at(EVAL, evaluate)
    r.fw(1, time)
    r.call(SAMPLE, ANIM, POSE, SKEL, POSE + 128, POSE + 144)
    assert r.trace == [("still", EAGL if data else 0), ("eval", time)]
    assert r.rf(POSE + 128) == (time, 2, 3)
    assert r.rf(POSE + 144, 4) == IDENTITY
    return r.trace


def eval_pose(r, case):
    start, phase, step, enabled, output = case
    setup(r, MASK if enabled is not None else 0)
    r.wr(MASK, int(bool(enabled)))
    r.wf(OBJ + 56, start, phase, 6, 2)
    r.wf(OBJ + 84, 1, 1, 1, 9, 6, 4, 5, 4, 2)
    for off in [120, 136, 152, 168, 184, 200]:
        r.wf(OBJ + off, *IDENTITY)

    def evaluate():
        r.trace.append(("eval", r.fr(1)))
        assert (r.rr(3), r.rr(4), r.rr(5)) == (ANIM, SKEL, POSE)
        r.wf(POSE + 16, 0, 0.6, 0, 0.8, 7, 8, 9)

    r.at(STILL, lambda: r.trace.append(("still", r.rr(3))))
    r.at(EVAL, evaluate)
    r.at("HandleOpcodes__" + PLAY, lambda: r.trace.append(("opcodes", r.rf(OBJ + 60, 1)[0])))
    r.fw(1, step)
    r.call("EvalPose__" + PLAY + "fPf", OBJ, POSE if output else 0)
    elapsed = min(start + step, 6)
    now = 2 if elapsed == 6 else phase + step
    while now > 2:
        now -= 2
    assert r.rf(OBJ + 56, 2) == (elapsed, now)
    expected = []
    if output:
        expected.extend([("still", EAGL), ("eval", now)])
        if enabled is not False and now < phase:
            expected.append(("cycle", PARENT))
            assert r.rf(POSE + 32) == (10, 9, 10)
        elif enabled is not False:
            assert r.rf(POSE + 32) == (2, 4, 7)
        else:
            assert r.rf(POSE + 32) == (7, 8, 9)
        assert r.rf(OBJ + 108) == (7, 8, 9)
    else:
        assert r.rf(OBJ + 108) == (5, 4, 2)
    expected.append(("opcodes", phase))
    assert r.trace == expected
    return r.trace, bytes(r.u.mem_read(OBJ, 232)), bytes(r.u.mem_read(POSE, 48))


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class PlaybackTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def paired(self, unit, fn, cases, partial=False):
        path = ppc.BASE / ("compare_ai_" + unit) if partial else (
            ppc.ROOT / "build/reconstruction/units" / ("ai_" + unit)
        )
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + path.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(path), case))

    def test_constructor(self):
        self.paired("PlaybackCtor", constructor, [0, 1, 3])

    def test_rotation(self):
        self.paired("PlaybackRotation", rotation, [-1, 0, 1])

    def test_sampling(self):
        self.paired("AnimationRoot", sample_pose, [(True, 0), (True, 0.75), (False, 2)], partial=True)

    def test_eval_pose(self):
        self.paired("PlaybackEval", eval_pose, [
            (0, 0, 0.25, None, True),
            (1.75, 1.75, 0.5, True, True),
            (1.75, 1.75, 0.5, False, True),
            (1.75, 1.75, 0.5, True, False),
            (0.75, 0.75, 4.5, True, True),
            (5.5, 1.5, 1.0, True, True),
        ], partial=True)
