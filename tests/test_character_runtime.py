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


def initialize(r, fill):
    r.u.mem_write(OBJ, bytes([fill]) * 52)
    r.at("__builtin_new", lambda: r.tracecall("alloc", r.rr(3)) or END)
    r.wr(OBJ + 8, 0x12345678)
    r.call("__" + CHOREO + "P" + CHAR + "19ChoreographerClient", OBJ, DATA)
    assert r.rd(OBJ + 8) == 0x12345678 and r.rd(OBJ + 12) == DATA
    assert r.u.mem_read(OBJ + 44, 1) == b"\0"
    assert r.rd(OBJ + 36) == END and r.rd(END + 8) == r.rd(END + 12) == END
    assert r.trace == [("alloc", 36)]
    return bytes(r.u.mem_read(OBJ, 52)), bytes(r.u.mem_read(END, 36))


def state_load(r, case):
    name, cached, found = case
    r.string_stubs()
    r.cstring(BUF, name)
    r.wr(addr("g_mapStates") + 4, END)
    if cached:
        r.wr(END + 4, NODE)
        r.wr(NODE + 16, BUF + 512)
        r.cstring(BUF + 512, "idle")
        r.wr(NODE + 32, DATA)
    r.wr(DATA, 2)
    r.wr(DATA + 36, 3)
    r.at("__builtin_delete", lambda: None)
    r.at("__builtin_new", lambda: VT + 1024)
    r.at("strcasecmp", lambda: int(r.text(r.rr(3)).lower() != r.text(r.rr(4)).lower()))

    def copy():
        r.cstring(r.rr(3), r.text(r.rr(4))[:r.rr(5)])
        return r.rr(3)

    def append():
        r.cstring(r.rr(3), r.text(r.rr(3)) + r.text(r.rr(4)))
        return r.rr(3)

    def load():
        r.tracecall("load", r.text(r.rr(3)))
        r.wr(r.rr(4), 1024)
        return DATA if found else 0

    def visit():
        assert r.rr(4) == DATA and r.rr(5) == 52 and r.rr(6) == 4
        r.tracecall("start", r.rd(r.rr(3) + 12) != 0)

    def insert():
        r.tracecall("insert", r.text(r.rd(r.rr(6))))
        r.wr(r.rr(3), NODE)

    r.at("strncpy", copy)
    r.at("strcat", append)
    r.at("TLT_LoadFileFromLevelBigFile__FPCcPi", load)
    # The original STLport string and tree entry points are shared with other caches.
    r.callback(0x8027e2bc, lambda: r.wr(r.rr(3), r.rr(4)))
    r.callback(0x8027e344, lambda: r.wr(r.rr(3), r.rd(r.rr(4))))
    r.callback(0x80280594, insert)
    r.at("start__Q29Serialize2InPvUiUi", visit)
    r.at("__ls__FRQ29Serialize3AnyR" + CHAR + "5State", lambda: r.tracecall("stream", r.rr(4)))
    r.at("finish__Q29Serialize2InPv", lambda: r.tracecall("finish", r.rr(4)))
    r.at("Init__" + CHAR + "5State", lambda: r.tracecall("init", r.rr(3)))
    r.call("Load__" + CHAR + "5StatePCc", OBJ, BUF)
    assert r.rd(OBJ) == (DATA if cached or found else 0)
    expected = [] if cached else [("load", "Idle.aso")]
    if found and not cached:
        expected += [("start", True), ("stream", DATA), ("finish", DATA), ("init", DATA), ("insert", "Idle")]
        assert r.rd(NODE + 32) == DATA
    assert r.trace == expected
    return r.trace, r.rd(DATA)


def transition_time(r, time):
    r.wr(OBJ + 44, DATA + 8)
    r.wr(DATA + 4, VT)
    r.wr(OBJ + 52, END, NODE)
    r.wr(END, 2)
    r.wr(NODE + 4, VT + 256)
    r.wf(OBJ + 60, 0.5, 1.0)
    r.slot(VT, 120, lambda: r.tracecall("promote", r.rd(r.rr(4)), r.rd(OBJ + 68)))
    r.slot(VT + 256, 24, lambda: r.tracecall("evaluate", r.rr(4), r.rd(OBJ + 68)))
    r.at("PerformBlend__" + CHAR + "10TransitionffPf",
         lambda: r.tracecall("blend", r.fr(1), r.fr(2), r.rr(4)))
    r.fw(1, time)
    r.call("EvalPose__" + CHAR + "10TransitionfPf", OBJ, BUF)
    if time == 0.25:
        assert r.trace == [("blend", 0.375, time, BUF)]
        assert r.rd(OBJ + 52) == END
    else:
        assert r.trace == [("evaluate", BUF, 1), ("promote", NODE, 0)]
        assert r.rd(OBJ + 52) == 0 and r.rd(END) == 1
    return r.trace, r.rf(OBJ + 60, 1)


def joint_table(r, name):
    r.string_stubs()
    r.cstring(BUF, name)
    r.wr(OBJ + 8, DATA)
    r.wr(DATA + 8, VT)
    r.wr(OBJ + 68, END)
    r.wr(DATA + 64, 7)
    r.wr(NODE + 32, -1)

    def read_symbol():
        assert r.rr(3) == VT and r.text(r.rr(4)) == "Bone"
        if r.rd(r.rr(5)):
            return 0
        r.wr(r.rr(5), 1)
        r.wr(r.rr(6), BUF)
        return 1

    def resolve():
        assert r.rr(5) == BUF
        r.wr(r.rr(6), DATA + 64)
        return 1

    def insert():
        r.tracecall("insert", r.text(r.rd(r.rr(6))))
        r.wr(r.rr(3), NODE)

    r.callback(0x801eae88, read_symbol)
    r.callback(0x801ea670, resolve)
    r.callback(0x8027e2bc, lambda: r.wr(r.rr(3), r.rr(4)))
    r.callback(0x8027e344, lambda: r.wr(r.rr(3), r.rd(r.rr(4))))
    r.callback(0x8027efa0, insert)
    r.at("__builtin_delete", lambda: None)
    r.at("GatherBvExcludedJoints__" + CHAR + "12SkeletonData", lambda: r.tracecall("exclude"))
    r.call("GatherJoints__" + CHAR + "12SkeletonData", OBJ)
    assert r.rd(NODE + 32) == 7
    assert r.trace == [("insert", name.split(".")[-1]), ("exclude",)]
    return r.trace


def blend(r, case):
    linear, masked = case
    choreo, client, skeleton, source, target, extra = (DATA + i * 256 for i in range(6))
    r.wr(choreo + 4, VT)
    r.wr(client, VT + 128)
    r.wr(skeleton, END)
    r.wr(END + 12, END + 256)
    r.wr(END + 264, 3)
    r.wr(NODE, 5)
    r.at("Current__" + CHOREO, lambda: choreo)
    r.slot(VT, 56, lambda: client)
    r.slot(VT, 80, lambda: NODE if masked else 0)
    r.slot(VT + 128, 16, lambda: skeleton)

    def evaluate_task():
        task, pose = r.rr(3), r.rr(4)
        r.tracecall(task, pose, r.fr(1), r.rd(OBJ + 68))
        if task == extra:
            assert not pose
            return
        for i in range(3):
            if task == source:
                r.wf(pose + i * 48 + 16, 0, 0, 0, 1, 4, 8, 12)
            else:
                r.wf(pose + i * 48 + 16, 0, 0.6, 0, -0.8 if i else 0.8, 0, 0, 0)

    for task in [source, target, extra]:
        r.wr(task + 4, VT + 256)
    r.slot(VT + 256, 24, evaluate_task)
    r.at("sqrtf", r.sqrt)
    r.at("Reparent__" + CHAR + "4TaskP" + CHAR + "4Task",
         lambda: r.tracecall("reparent", r.rr(3), r.rr(4)))
    if linear:
        r.wr(OBJ + 56, 0, 1, 3)
        r.wr(OBJ + 76, source)
        r.wr(OBJ + 88, target)
        r.wr(OBJ + 100, extra)
    else:
        r.wr(OBJ + 52, source, target)
    r.fw(1, 0.25)
    r.fw(2, 0.0625)
    task_type = "11LinearBlend" if linear else "10Transition"
    r.call("PerformBlend__" + CHAR + task_type + "ffPf", OBJ, BUF)
    assert r.trace[0] == ((extra, 0, 0.0625, 0) if linear else ("reparent", source, OBJ))
    assert r.trace[1:] == [(source, BUF, 0.0625, 0),
                           (target, addr("TmpPoseBuffer"), 0.0625, int(not linear))]
    assert r.rf(BUF + 32) == (1, 2, 3)
    assert r.rf(BUF + 80) == ((4, 8, 12) if masked else (1, 2, 3))
    assert r.rf(BUF + 128) == (1, 2, 3)
    return r.trace, ppc.normalized(r.rf(BUF, 36))


def matrix_blend(r, masked):
    choreo, client, skeleton, first, second, third, inactive = (DATA + i * 256 for i in range(7))
    r.wr(choreo + 4, VT)
    r.wr(client, VT + 128)
    r.wr(skeleton, END)
    r.wr(END + 12, END + 256)
    r.wr(END + 264, 3)
    r.wr(NODE, 5)
    r.at("Current__" + CHOREO, lambda: choreo)
    r.slot(VT, 56, lambda: client)
    r.slot(VT, 80, lambda: NODE if masked else 0)
    r.slot(VT + 128, 16, lambda: skeleton)
    r.at("sqrtf", r.sqrt)

    def evaluate_task():
        task, pose = r.rr(3), r.rr(4)
        r.tracecall(task, pose, r.fr(1))
        if task == inactive:
            assert not pose
            return
        for i in range(3):
            if task == first:
                r.wf(pose + i * 48 + 16, 0, 0, 0, 1, 4, 8, 12)
            elif task == second:
                r.wf(pose + i * 48 + 16, 0, 0.6, 0, -0.8 if i else 0.8, 0, 0, 0)
            else:
                r.wf(pose + i * 48 + 16, 0.6, 0, 0, 0.8, 9, 10, 11)

    r.wr(OBJ + 64, 0, 1, 2, 4)
    for i, task in enumerate([first, second, third, inactive]):
        r.wr(task + 4, VT + 256)
        r.wr(OBJ + 88 + i * 12, task)
    r.slot(VT + 256, 24, evaluate_task)
    for i, weight in enumerate([0.25, 0.25, 0.5, 0.0625], 1):
        r.fw(i, weight)
    r.call("PerformBlend__" + CHAR + "11MatrixBlendffffPf", OBJ, BUF)
    tmp = addr("TmpPoseBuffer")
    assert r.trace == [(inactive, 0, 0.0625), (first, BUF, 0.0625),
                       (second, tmp, 0.0625), (third, tmp, 0.0625)]
    for i in range(3):
        assert r.rf(BUF + i * 48 + 32) == (4, 8, 12)
        q = r.rf(BUF + i * 48 + 16, 4)
        if masked and i == 1:
            assert q == (0, 0, 0, 1)
        else:
            assert q[0] > 0 and (q[1] < 0 if i else q[1] > 0)
            assert abs(sum(x * x for x in q) - 1) < 1e-5
    return r.trace, ppc.normalized(r.rf(BUF, 36))


def change_state(r, case):
    before, after, available = case
    current, authored, source, target, intermediate, sequence, enter, leave = (
        DATA + i * 256 for i in range(8))
    for item in [current, authored, source, target, intermediate, sequence, enter, leave]:
        r.wr(item, 8)
    r.wr(OBJ + 16, current)
    r.wr(OBJ + 48, before, source)
    r.wr(target + 48, after)
    r.wr(NODE + 4, VT)
    r.at("Current__" + CHOREO, lambda: NODE)
    r.slot(VT, 48, lambda: r.wr(r.rr(3), authored))
    r.callback(0x80084d18, lambda: r.wr(r.rr(3), target))
    r.callback(0x8008dd58, lambda: r.wr(r.rr(3), sequence))

    def find():
        r.tracecall("find", r.rr(5), r.rr(6), r.rr(7))
        r.wr(r.rr(3), intermediate if available else 0)

    def create():
        r.tracecall("create", r.rr(4), r.rd(r.rr(5)), r.rd(r.rr(6)), r.fr(1))
        r.wr(r.rr(3), enter if r.rd(r.rr(5)) == source else leave)

    r.callback(0x800851ac, find)
    r.callback(0x8008e71c, create)
    r.callback(0x8008ddc0, lambda: r.tracecall("add", r.rr(3), r.rd(r.rr(4))))
    r.callback(0x8008fac0, lambda: r.tracecall("reparent", r.rr(3), r.rr(4)))
    r.fw(1, 0.125)
    r.call("Set__" + CHAR + "13StateIteratorUif", OBJ, 4)
    assert r.rd(OBJ + 20) == 4
    lookup = before != after and 99 not in (before, after)
    expected = [("find", sequence, before, after)] if lookup else []
    if lookup and available:
        expected += [("create", sequence, source, intermediate, 0.125),
                     ("create", sequence, intermediate, target, 0.125),
                     ("add", sequence, enter), ("add", sequence, leave),
                     ("reparent", intermediate, enter)]
        assert r.rd(OBJ + 52) == sequence
    else:
        expected += [("create", OBJ, source, target, 0.125)]
        assert r.rd(OBJ + 52) == enter
    assert expected == r.trace
    return r.trace, [r.rd(DATA + i * 256) for i in range(8)]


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
        unit = (ppc.built_unit("ai_" + name)) if partial else EXACT / ("ai_" + name)
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_pose_buffers(self):
        self.paired("PoseBuffer", pose_buffers)

    def test_pools(self):
        for unit in ("StateIteratorPool", "LinearBlendPool", "JumpPool", "MatrixBlendPool", "MessagePool",
                     "PlaybackPool", "SequencePool", "Sentinel", "TransitionPool", "TurnPool"):
            self.paired(unit, pool, [unit.removesuffix("Pool")])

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
        self.paired("ChoreoInit", initialize, [0, 0xa5])

    def test_eval(self):
        self.paired("ChoreoEval", evaluate, [(0, 0.125, 0), (1, 0.875, 1),
                                             (1, 0.5, 0.75), (0, 0.5, 0.25)], partial=True)

    def test_state_files(self):
        self.paired("StateLoad", state_load, [("Idle", False, False), ("path/Idle.aso", True, False),
                                              ("alt\\Idle.xxx", False, True)])

    def test_joint_names(self):
        self.paired("SkeletonDataJoints", joint_table, ["hip", "model.root.knee", "last."])

    def test_transition_time(self):
        self.paired("TransitionPose", transition_time, [0.25, 0.4995, 0.5, 1.0])

    def test_transition_paths(self):
        self.paired("StateIteratorChange", change_state, [(1, 2, True), (1, 2, False), (1, 1, True),
                                                         (1, 99, True), (99, 2, True)], partial=True)

    def test_blend_order_and_mask(self):
        self.paired("LinearBlendPose", blend, [(True, True), (True, False)])
        self.paired("TransitionBlend", blend, [(False, True), (False, False)])

    def test_matrix_blend_order_and_mask(self):
        self.paired("MatrixBlendPose", matrix_blend, [False, True])
