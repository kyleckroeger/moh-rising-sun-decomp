"""Isolated PowerPC tests of matrix task creation and triangle selection."""

import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

CHAR = "Q34EALA9Character"
MATRIX = CHAR + "11MatrixBlend"
OPERATOR = CHAR + "19MatrixBlendOperator"
OBJ, OP, PTR, DATA, VT, SKEL, MASK, POSE = (0x10100000 + 0x10000 * i for i in range(8))
ROW, COLUMN = DATA + 16, DATA + 32
ROOT = ppc.ROOT / "build/reconstruction/units"


def select(r, case):
    query, indices, want = case
    choreo, client = DATA + 256, DATA + 512
    r.wr(OBJ + 52, OP, ROW, COLUMN, -1, -1, -1, 4)
    for i, point in enumerate([(0, 0), (1, 0), (0, 1), (1, 1)]):
        r.wf(OBJ + 80 + 12 * i, *point)
    r.wr(OP + 20, len(indices))
    for i, triangle in enumerate(indices):
        r.wr(OP + 24 + 12 * i, *triangle)
    r.wr(choreo + 4, VT)
    r.wr(client, VT + 256)
    r.wr(SKEL, PTR)
    r.wr(PTR + 12, SKEL + 256)
    r.at("Current__" + CHAR + "13Choreographer", lambda: choreo)
    r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)) or r.rr(3))
    r.slot(VT, 56, lambda: client)
    r.slot(VT, 80, lambda: MASK)
    r.slot(VT + 256, 16, lambda: SKEL)
    r.slot(VT + 256, 72, lambda: r.fw(1, query[(ROW, COLUMN).index(r.rr(4))]))
    r.at("PerformBlend__" + MATRIX + "ffffPf",
         lambda: r.trace.append(("blend", r.rr(4), *(r.fr(i) for i in range(1, 5)))))
    r.at("GetStillPose__CQ28EAGLAnim8SkeletonPfPCQ28EAGLAnim8BoneMask",
         lambda: r.trace.append(("still", r.rr(3), r.rr(4), r.rr(5))))
    r.at("DebugMsg__FPCce", lambda: r.trace.append(("debug", r.text(r.rr(3)))))
    r.fw(1, 0.0625)
    r.call("EvalPose__" + MATRIX + "fPf", OBJ, POSE if query is not None else 0)
    chosen = tuple(r.rd(OBJ + 64 + i * 4) for i in range(3))
    if want:
        index, weights = want
        assert chosen == indices[index]
        assert r.trace == [("blend", POSE, *weights, 0.0625)]
    else:
        assert chosen == (0xffffffff,) * 3
        if query is not None:
            assert r.trace[0] == ("still", SKEL + 256, POSE, MASK)
            assert [t[0] for t in r.trace[1:]] == ["debug", "debug"]
        else:
            assert not r.trace
    return chosen, r.trace


def create(r, count):
    state, parent, args, vec = DATA + 128, DATA + 256, DATA + 512, DATA + 768
    r.wr(OP + 4, ROW, 0, COLUMN, 0)
    r.wr(OBJ, 1)
    for i in range(count):
        item, operation, task = DATA + 1024 + i * 256, DATA + 4096 + i * 256, DATA + 8192 + i * 256
        r.wr(args + 4 * i, item)
        r.wr(item, VT, operation)
        r.wf(item + 8, i + 0.25, i + 0.5)
        r.wr(operation, VT + 128, task)
        r.wr(task, 1)

    def evaluate():
        assert (r.rr(5), r.rr(6), r.rr(7)) == (state, 5, parent)
        task = r.rd(r.rr(4) + 4)
        r.trace.append(("eval", task))
        r.wr(task, r.rd(task) + 1)
        r.wr(r.rr(3), task)

    def make():
        assert tuple(r.rr(i) for i in range(4, 11)) == (state, 5, parent, ROW, COLUMN, OP, count)
        entries = r.rd(r.rr(1) + 8)
        assert entries == vec
        for i in range(count):
            task = DATA + 8192 + i * 256
            assert r.rf(entries + i * 12, 2) == (i + 0.25, i + 0.5)
            assert r.rd(entries + i * 12 + 8) == task
            assert r.rd(task) == 2
        r.wr(r.rr(3), OBJ)

    r.slot(VT, 56, lambda: r.rr(3))
    r.slot(VT + 128, 40, evaluate)
    r.at("__builtin_new", lambda: r.trace.append(("new", r.rr(3))) or vec)
    r.at("__builtin_delete", lambda: r.trace.append(("delete", r.rr(3))))
    r.at(next(n for n in ppc.symbols if n.startswith("Create__" + MATRIX)), make)
    entry = next(n for n in ppc.symbols if n.startswith("Eval__" + OPERATOR))
    r.call(entry, PTR, OP, state, 5, parent, count, args)
    assert r.rd(PTR) == OBJ and r.rd(OBJ) == 1
    assert all(r.rd(DATA + 8192 + i * 256) == 1 for i in range(count))
    evaluations = [("eval", DATA + 8192 + i * 256) for i in range(count)]
    assert r.trace == [("new", 12 * count)] + evaluations + [("delete", vec)]
    return r.trace


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class MatrixBlendTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def paired(self, name, fn, cases):
        unit = ROOT / ("ai_MatrixBlend" + name)
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_operator(self):
        self.paired("Operator", create, [1, 3, 7])

    def test_triangles(self):
        triangles = [(0, 1, 2), (3, 2, 1)]
        self.paired("Eval", select, [
            ((0.25, 0.25), triangles, (0, (0.5, 0.25, 0.25))),
            ((0.75, 0.75), triangles, (1, (0.5, 0.25, 0.25))),
            ((0.25, 0.5), [(0, 2, 1)], (0, (0.25, 0.5, 0.25))),
            ((0.0, 0.5), [(0, 2, 1)], (0, (0.5, 0.5, 0.0))),
            ((2.0, 2.0), triangles, None),
            ((0, 0), [], None),
            (None, triangles, None),
        ])
