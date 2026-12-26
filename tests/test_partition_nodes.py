"""GR8E69 partition serialization. Stream and Serializable pointer calls are stubs."""
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

ROOT = Path(__file__).resolve().parents[1]
OBJ, STREAM, VT = 0x10020000, 0x10030000, 0x10040000
TABLE, GROUP = 0x10050000, 0x10060000


@unittest.skipIf(ppc.Uc is None, "Unicorn unavailable")
class PartitionNodes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest("Pinned original unavailable")
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}
        cls.unit = ROOT / "build/reconstruction/units/geometry_compartment"
        if not (cls.unit / "compiled.elf").exists():
            raise unittest.SkipTest("Build geometry_compartment first")

    def test_restore_and_identity(self):
        for name, size in (("PartitionNode", 72), ("BranchNode", 80), ("LeafNode", 80)):
            tag = str(len(name)) + name
            for source in (None, self.unit):
                with self.subTest(name=name, source=source):
                    r = Run(source)
                    r.u.mem_write(OBJ, b"\xA7" * (size + 4))
                    r.call("Restore__t20RegisterSerializable1Z" + tag + "P12Serializable", STREAM, OBJ)
                    self.assertEqual(r.rd(OBJ), ppc.symbols["_vt." + tag]["address"])
                    self.assertEqual(r.u.mem_read(OBJ + 4, size), b"\xA7" * size)
                    self.assertEqual(r.text(r.call("ClassName__C" + tag, OBJ)), name)
                    self.assertEqual(r.call("SizeOf__C" + tag, OBJ), size)

    def trace(self, r, tag, accepted):
        events = []
        r.wr(STREAM, VT)
        r.wr(OBJ + 72, TABLE, 0)
        r.wr(TABLE, 2, GROUP, 0)
        r.wr(GROUP, 2)

        def pointer():
            slot, value = r.rr(4), r.rr(5)
            events.append(("pointer", slot, value))
            return int(value in accepted)

        def child():
            events.append(("child", r.rr(4)))
            return STREAM

        r.at("__ls__FRQ29Serialize3AnyRP12Serializable", child)
        r.slot(VT, 16, lambda: events.append(("word", r.rr(4), r.rr(5), r.rr(6))))
        r.slot(VT, 24, pointer)
        r.slot(VT, 32, lambda: events.append(("start", r.rr(4), r.rr(5), r.rr(6))))
        r.slot(VT, 40, lambda: events.append(("finish", r.rr(4))))
        r.call("Serialize__" + tag + "RQ29Serialize3Any", OBJ, STREAM)
        return events

    def check(self, tag, accepted, extra):
        base = [("word", OBJ + offset, 4, 1) for offset in range(4, 72, 4)]
        for source in (None, self.unit):
            with self.subTest(node=tag, accepted=accepted, source=source):
                self.assertEqual(self.trace(Run(source), tag, accepted), base + extra)

    def test_common_and_branch_fields(self):
        self.check("13PartitionNode", (), [])
        self.check("10BranchNode", (), [("child", OBJ + 72), ("child", OBJ + 76)])

    def test_leaf_paths(self):
        head = [("pointer", OBJ + 72, TABLE)]
        tail = [("word", OBJ + 76, 4, 1)]
        self.check("8LeafNode", (), head + tail)
        head += [("start", TABLE, 12, 4), ("word", TABLE, 4, 1), ("pointer", TABLE + 4, GROUP)]
        tail = [("pointer", TABLE + 8, 0), ("finish", TABLE)] + tail
        self.check("8LeafNode", (TABLE,), head + tail)
        nested = [("start", GROUP, 44, 4)]
        nested += [("word", GROUP + offset, 4, 1) for offset in range(0, 44, 4)]
        nested.append(("finish", GROUP))
        self.check("8LeafNode", (TABLE, GROUP), head + nested + tail)
