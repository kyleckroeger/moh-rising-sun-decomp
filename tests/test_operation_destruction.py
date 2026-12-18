"""Isolated original/native operation lifetimes with free and delete stubbed."""
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

BUILD = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
OBJ, CHILD, VT = 0x10020000, 0x10030000, 0x10040000
TAG = "Q34EALA9Character"
NESTED = "Q44EALA9Character9Operation"
OPERATOR, OPERAND = NESTED + "8Operator", NESTED + "7Operand"


@unittest.skipIf(ppc.Uc is None, "Unicorn unavailable")
class OperationDestruction(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest("Pinned original unavailable")
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        directory = BUILD / ("ai_" + unit)
        if not (directory / "compiled.elf").exists():
            self.skipTest(f"Build {unit} first")
        yield Run()
        yield Run(directory)

    def test_defaults(self):
        for r in self.runs("OperationBase"):
            self.assertEqual(r.call("GetDefaultPose__" + TAG + "9Operation", OBJ), 0)
            self.assertEqual(r.call("IsAuthoredTransition__" + TAG + "9OperationUiUi", OBJ, 1, 2), 0)

    def exercise(self, unit, tag, base, offsets=()):
        for r in self.runs(unit):
            events = []
            r.at("free", lambda: events.append(("free", r.rr(3))))
            r.at("__dl__12SerializablePv", lambda: events.append(("delete", r.rr(3))))
            r.slot(VT, 32, lambda: events.append(("child", r.rr(3), r.rr(4))))
            r.wr(CHILD, VT)
            for mask in range(1 << (len(offsets) + int(base == OPERAND))):
                for flag in range(4):
                    with self.subTest(tag=tag, mask=mask, flag=flag):
                        events.clear()
                        words = [0x12340000 + i for i in range(12)]
                        expected = []
                        for index, offset in enumerate(offsets):
                            value = CHILD + offset if (mask >> index) & 1 else 0
                            if value:
                                expected.append(("free", value))
                            words[offset // 4] = value
                        if base == OPERAND:
                            words[1] = CHILD if mask else 0
                            if mask:
                                expected.append(("child", CHILD, 3))
                        r.wr(OBJ, *words)
                        r.call("_._" + tag, OBJ, flag)
                        if flag & 1:
                            expected.append(("delete", OBJ))
                        words[0] = ppc.symbols["_vt." + base]["address"]
                        for offset in offsets:
                            words[offset // 4:offset // 4 + 2] = [0, 0]
                        if base == OPERAND:
                            words[1] = 0
                        self.assertEqual(events, expected)
                        self.assertEqual([r.rd(OBJ + 4 * i) for i in range(len(words))], words)

    def test_operations(self):
        base = TAG + "9Operation"
        self.exercise("OperationBase", base, base)
        for name, offsets in [("AnimationOperation", (20,)), ("MessageOperation", ()),
                              ("TransitionOperation", (12,))]:
            self.exercise("OperationDestructors", TAG + str(len(name)) + name, base, offsets)

    def test_operators(self):
        self.exercise("OperatorDestructor", OPERATOR, OPERATOR)
        for kind, offsets in [("Sequence", ()), ("Random", ()), ("Selection", (4,)),
                              ("MatrixBlend", (12, 4)), ("LinearBlend", (4,)), ("Turn", (4,)),
                              ("Script", ()), ("AuthoredTransition", ())]:
            name = kind + "Operator"
            self.exercise("OperationDestructors", TAG + str(len(name)) + name, OPERATOR, offsets)

    def test_operands(self):
        for kind in ("Simple", "Weighted", "MatrixBlend", "Turn"):
            name = kind + "Operand"
            self.exercise("OperationDestructors", TAG + str(len(name)) + name, OPERAND)
