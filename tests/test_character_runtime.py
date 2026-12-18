"""Compare isolated GR8E69 character functions with native builds, stubbing external calls."""

import math
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

EXACT = ppc.ROOT / "build/reconstruction/units"
OBJ, DATA, BUF, END, NODE, VT = (0x10010000 + i * 0x10000 for i in range(6))
CHAR = "Q34EALA9Character"
SKEL = CHAR + "8Skeleton"
PART = "Q44EALA9Character8Skeleton9Partition"
CHOREO = CHAR + "13Choreographer"
POSE = CHAR + "10PoseBuffer"
STACK_COUNT, STACK = 0x802c2160, 0x80449d94


def addr(name):
    return ppc.symbols[name]["address"]


def pose_buffers(r, _):
    start = addr("TmpPoseBuffer")
    assert r.call("Output__" + POSE) == addr("OutputPoseBuffer")
    for i in range(3):
        r.call("__" + POSE, OBJ + i * 4)
        assert r.rd(OBJ + i * 4) == start + i * 4096
    r.wr(OBJ + 12, 0xdeadbeef)
    r.call("__" + POSE, OBJ + 12)
    assert r.rd(OBJ + 12) == 0xdeadbeef
    r.call("_._" + POSE, OBJ + 4, 0)
    r.call("__" + POSE, OBJ + 12)
    assert r.rd(OBJ + 12) == start + 4096
    return bytes(r.u.mem_read(addr("PoseBufferUsed"), 12))


def pool(r, name):
    prefix = CHAR + str(len(name)) + name
    expected, = [s["address"] for n, s in ppc.symbols.items()
                 if n.endswith(".g_allocator") and ("_" + name + ".cpp" in n or prefix + "." in n)]
    r.at("Alloc__" + CHAR + "13PoolAllocatorUi",
         lambda: r.tracecall("alloc", r.rr(3), r.rr(4)) or BUF)
    r.at("Free__" + CHAR + "13PoolAllocatorPv", lambda: r.tracecall("free", r.rr(3), r.rr(4)))
    assert r.call("__nw__" + prefix + "Ui", 84) == BUF
    r.call("__dl__" + prefix + "PvUi", BUF, 84)
    assert r.trace == [("alloc", expected, 84), ("free", expected, BUF)]
    return r.trace


def bounds(r, unordered):
    r.wr(OBJ + 52, BUF, 3)
    r.wf(BUF + 48, 3, 6, 9)
    r.wf(BUF + 112, 100, -100, -10)
    r.wf(BUF + 176, -2, 10, math.nan if unordered else 4)
    r.at("IsJointBvExcluded__C" + SKEL + "i",
         lambda: r.tracecall("exclude", r.rr(4)) or int(r.rr(4) == 1))
    r.call("GetBoundingVolume__C" + SKEL + "R6COORD3T1", OBJ, DATA, DATA + 12)
    assert r.trace == [("exclude", 1), ("exclude", 2)]
    result = ppc.normalized(r.rf(DATA, 6))
    assert result == (-2.1, 5.9, 8.9 if unordered else 3.9, 3.1, 10.1, "NaN" if unordered else 9.1)
    return result


def bind(r, old):
    r.wr(END, DATA)
    r.wr(DATA, 2)
    r.wr(DATA + 12, NODE)
    r.wr(NODE + 8, 3)
    for i in range(8):
        r.wr(DATA + 16 + 4 * i, 1 << i)
    if old:
        r.wr(OBJ + 52, BUF + 8)
        r.wr(BUF, 2, 0x1234)
    r.callback(r.rd(addr("_12EAGLInternal.EAGLFree")),
               lambda: r.tracecall("free", r.rr(3), r.rr(4)))
    r.callback(r.rd(addr("_12EAGLInternal.EAGLMalloc")),
               lambda: r.tracecall("alloc", r.rr(3), r.rr(4)) or BUF + 256)
    r.at("SetStillPose__" + SKEL + "PC" + PART,
         lambda: r.tracecall("still", r.rr(3), r.rr(4)))
    r.call("Bind__" + SKEL + "GQ34EALA8Resourcet7Pointer1Z" + CHAR + "12SkeletonData", OBJ, END)
    assert r.trace == ([("free", BUF, 136)] if old else []) + [("alloc", 200, 0), ("still", OBJ, 0)]
    assert r.rd(OBJ) == r.rd(OBJ + 4) == DATA
    assert r.rd(OBJ + 52) == BUF + 264 and r.rd(OBJ + 56) == r.rd(BUF + 256) == 3
    assert r.u.mem_read(OBJ + 8, 32) == r.u.mem_read(DATA + 16, 32)
    return r.trace, r.rd(DATA)


def ranges(r, _):
    r.wr(OBJ + 12, DATA)
    r.call("__Q29Serialize2InPcUi", OBJ, BUF, 128)
    assert r.rd(OBJ + 12) == DATA
    # A single descending-map node covers [base + 16, base + 24).
    r.wr(DATA + 4, END)
    r.wr(END + 4, NODE)
    r.wr(NODE + 8, 0, 0, BUF + 16, 8)
    result = []
    for offset in [0, 15, 16, 23, 24, 128]:
        r.wr(VT, 0x1234)
        result.append(r.call("serialize_ptr__Q29Serialize2InPvT1", OBJ, VT, offset))
        assert r.rd(VT) == (BUF + offset if offset else 0x1234)
    assert result == [0, 1, 0, 0, 1, 1]
    return result


def hash_name(r, name):
    def signed(v):
        return ((v + 0x80000000) & 0xffffffff) - 0x80000000

    value = 0
    for byte in name:
        value += byte if byte < 128 else byte - 256
        value = signed(value + (value << 10))
        value ^= value >> 6
    value = signed(value + (value << 3))
    value ^= value >> 11
    r.u.mem_write(BUF, name + b"\0")
    result = r.call("HashClassName__FPCc", BUF)
    assert result == (value + (value << 15)) & 0xffffffff
    return result


def authored(r, name):
    r.wr(STACK_COUNT, 1)
    r.wr(STACK, END)
    r.wr(OBJ + 28, NODE)
    r.wr(NODE, 2)

    def load():
        assert r.rd(STACK_COUNT) == 2 and r.rd(STACK + 4) == OBJ
        r.tracecall("load", r.text(r.rr(4)))
        r.wr(DATA, 1)
        r.wr(r.rr(3), DATA)

    r.at("Load__" + CHAR + "5StatePCc", load)
    if name is not None:
        r.cstring(BUF, name)
    r.call("SetAuthoredTransitionState__" + CHOREO + "PCc", OBJ, BUF if name is not None else 0)
    assert r.rd(STACK_COUNT) == 1 and r.rd(STACK) == END
    assert r.rd(NODE) == 1 and r.rd(OBJ + 28) == (DATA if name else 0)
    assert r.trace == ([("load", name)] if name else [])
    return r.trace, r.rd(DATA)


def evaluate(r, case):
    enabled, weight, expected = case
    client, skeleton, task, modifier = DATA, DATA + 256, DATA + 512, DATA + 768
    r.wr(OBJ + 4, VT)
    r.wr(OBJ + 24, modifier)
    r.wr(OBJ + 36, END)
    r.wr(END + 4, NODE, NODE, NODE)
    r.wr(NODE, 1, END, 0, 0, 0, task, 0, enabled)
    r.wf(NODE + 32, weight)
    r.wr(client, VT + 128)
    r.wr(skeleton + 56, 3)
    r.wr(skeleton + 8, 5)  # Select bones 0 and 2 on the whole-body partition.
    r.wr(task, 1, VT + 256)
    r.wr(modifier, 0, VT + 384)
    for i in range(3):
        r.wf(BUF + 48 * i + 16, 0, 0, 0, 1, 4 * i, 0, 0)

    def run_task():
        assert r.rd(OBJ + 48) == task and r.rd(task) == 2
        r.tracecall("evaluate", r.rr(4), r.fr(1))
        for i in range(3):
            r.wf(BUF + 48 * i + 16, 0, 0, 0, 1, 20, 0, 0)

    def copy():
        r.u.mem_write(r.rr(3), bytes(r.u.mem_read(r.rr(4), r.rr(5))))
        return r.rr(3)

    r.slot(VT, 56, lambda: client)
    r.slot(VT + 128, 16, lambda: skeleton)
    r.slot(VT + 128, 64, lambda: r.tracecall("update", r.rf(r.rr(4), 1)[0]))
    r.slot(VT + 256, 24, run_task)
    r.slot(VT + 384, 16, lambda: r.tracecall("modify", r.rr(4)))
    r.at("memcpy", copy)
    r.at("sqrtf", r.sqrt)
    r.at("Output__" + POSE, lambda: BUF)
    r.at("ApplyMotion__" + CHOREO, lambda: r.tracecall("apply"))
    r.at("StorePose__" + SKEL + "Pf", lambda: r.tracecall("store", r.rr(3), r.rr(4)))
    r.fw(1, 0.03125)
    r.call("EvalPose__" + CHOREO + "f", OBJ)
    assert r.rd(OBJ + 48) == 0 and r.rd(task) == 1 and r.rd(STACK_COUNT) == 0
    assert r.rf(NODE + 32, 1)[0] == expected
    assert r.trace == ([("evaluate", BUF, 0.03125), ("modify", BUF),
                        ("apply",), ("store", skeleton, BUF)] if expected else []) + [("update", 0.03125)]
    if 0 < expected < 1:
        # Both the save and the blend use records 0 and 1 despite the gap in the mask.
        assert r.rf(BUF + 80, 1)[0] == 4 + (20 - 4) * (1 - expected)
        assert r.rf(BUF + 128, 1)[0] == 20
    return r.trace, bytes(r.u.mem_read(BUF, 144))


def initialize(r, _):
    r.at("__builtin_new", lambda: r.tracecall("alloc", r.rr(3)) or END)
    r.wr(OBJ + 8, 0x12345678)
    r.call("__" + CHOREO + "P" + CHAR + "19ChoreographerClient", OBJ, DATA)
    assert r.rd(OBJ + 8) == 0x12345678 and r.rd(OBJ + 12) == DATA
    assert r.rd(OBJ + 36) == END and r.rd(END + 8) == r.rd(END + 12) == END
    assert r.trace == [("alloc", 36)]
    return bytes(r.u.mem_read(OBJ, 52)), bytes(r.u.mem_read(END, 36))


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class CharacterRuntime(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def paired(self, name, fn, cases=(None,), partial=False):
        unit = (ppc.BASE / ("compare_ai_" + name)) if partial else EXACT / ("ai_" + name)
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_pose_buffers(self):
        self.paired("PoseBuffer", pose_buffers)

    def test_pools(self):
        for name in ("StateIterator", "LinearBlend", "Jump", "MatrixBlend", "Message",
                     "Playback", "Sequence", "Sentinel", "Transition", "Turn"):
            self.paired(name + "Pool", pool, [name])

    def test_bounds(self):
        self.paired("SkeletonBounds", bounds, [False, True])

    def test_bind(self):
        self.paired("SkeletonBind", bind, [False, True])

    def test_serialized_ranges(self):
        self.paired("SerializeInput", ranges)

    def test_class_hash(self):
        self.paired("SerializeInput", hash_name, [b"", b"SequenceOperator", b"\xffname\x80"])

    def test_authored(self):
        self.paired("ChoreoState", authored, [None, "", "idle"])

    def test_constructor(self):
        self.paired("ChoreoInit", initialize, partial=True)

    def test_eval(self):
        self.paired("ChoreoEval", evaluate, [(0, 0.125, 0), (1, 0.875, 1),
                                             (1, 0.5, 0.75), (0, 0.5, 0.25)], partial=True)
