"""Compare all three linked effect attachments under the isolated PPC fixture."""

import itertools
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from test_frontend_screens import addr, memory

CHILD, PARENT, VT, OBJECT, HANDLE, MESH, OFFSET, LINKS = range(0x10020000, 0x100a0000, 0x10000)
EFFECTS = [
    ("particlesystem", "15CParticleSystem", 256, 324),
    ("meshparticle", "18MeshParticleSystem", 128, 220),
    ("projector", "10CProjector", 496, 560),
]


def attach(r, symbol, offset, matrix, case, relative):
    key = 0xf0123456
    r.wr(CHILD, VT, 0, LINKS + 8, LINKS, CHILD, 0x11111111)
    r.wr(LINKS, CHILD + 8, 0, 0, CHILD + 8)
    r.wr(CHILD + matrix, 0xdeadbeef)
    r.wr(PARENT, VT + 0x400)
    r.wr(OBJECT + 76, 0 if case == "no_model" else HANDLE)
    r.wr(HANDLE, MESH)
    r.wr(MESH + 48, 0 if case == "empty" else 3)
    for i in range(3):
        r.wr(MESH + 144 + 80 * i, key if i and case == "static" else i)
    r.wr(OBJECT + 188, MESH)
    r.wr(addr("_7CMatrix.s_ClassInit"), int(relative))
    r.u.mem_write(OFFSET, bytes(range(64)))

    def query(kind, value):
        r.tracecall(kind, r.rr(3))
        return value

    def lookup():
        r.tracecall("joint", r.rr(3), r.rr(4))
        return -1 if case == "missing_joint" else 2

    def reset():
        r.tracecall("slot", r.rr(3), r.rr(4))
        r.u.mem_write(r.rr(3), b"\xaa" * 64)

    def copy():
        r.tracecall("copy", r.rr(3), r.rr(4))
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), 64))

    def world():
        r.tracecall("world", r.rr(3))
        r.u.mem_write(r.rr(4), b"\xbb" * 64)

    static = case in ("static", "missing_node", "empty", "no_model")
    r.slot(VT + 0x400, 288, lambda: query("static", OBJECT if static else 0))
    r.slot(VT + 0x400, 336, lambda: query("animated", OBJECT if case != "neither" else 0))
    r.slot(VT + 0x400, 152, world)
    r.slot(VT, 568, lambda: r.tracecall("set", r.rr(3), memory(r, r.rr(4), 64)))
    r.at("FindJoint__CQ34EALA9Character8SkeletonUi", lookup)
    r.at("InitClass__7CMatrix", lambda: r.tracecall("init"))
    r.at("GetSlot__7CMatrixUi", reset)
    r.at("__as__7CMatrixRC7CMatrix", copy)
    r.at("AddObserver__8ISubjectP9IObserver", lambda: r.tracecall("observe", r.rr(3), r.rr(4)))
    r.at("Remove__6CSceneR10ISceneNode", lambda: r.tracecall("remove", r.rr(3), r.rr(4)))
    r.at("Add__6CSceneR10ISceneNodeP10ISceneNode", lambda: r.tracecall("add", r.rr(3), r.rr(4), r.rr(5)))

    result = r.call("Attach__" + symbol + "R10ISceneNodeP7CMatrixUi", CHILD, PARENT,
                    OFFSET if relative else 0, key)
    expected = {"static": MESH + 160, "animated": MESH + 128, "no_model": MESH + 128}
    assert result == 1 and r.rd(CHILD + matrix) == expected.get(case, 0)
    assert memory(r, CHILD + offset, 64) == (bytes(range(64)) if relative else b"\xaa" * 64)
    assert r.rd(LINKS) == LINKS + 8 and r.rd(LINKS + 12) == LINKS
    assert r.rd(CHILD + 20) == PARENT and memory(r, CHILD + 8, 8) == bytes(8)
    assert r.trace[-4:] == [("set", CHILD, b"\xbb" * 64), ("observe", PARENT, CHILD),
                            ("remove", addr("g_scene"), CHILD), ("add", addr("g_scene"), CHILD, PARENT)]
    return r.trace


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class EffectAttachments(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def test_parent_types_and_offsets(self):
        cases = ("static", "missing_node", "empty", "animated", "missing_joint", "no_model", "neither")
        for (unit, symbol, offset, matrix), case, relative in itertools.product(EFFECTS, cases, (False, True)):
            native = ppc.ROOT / "build/reconstruction/units" / (unit + "_attach")
            if not (native / "compiled.elf").exists():
                self.skipTest("Run tools/reconstruct.py first")
            with self.subTest(unit=unit, case=case, relative=relative):
                args = symbol, offset, matrix, case, relative
                self.assertEqual(attach(Run(), *args), attach(Run(native), *args))
