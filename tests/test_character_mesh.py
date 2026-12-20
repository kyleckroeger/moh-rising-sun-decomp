"""Isolated GR8E69 mesh checks with stubbed loader, allocator and renderer."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native

MESH, MODEL, GEOM, SHAPES, NODE, NAME, KEY, GROUP, CONTEXT, VIEW, LOADER, DYNAMIC = [
    0x10100000 + n * 0x10000 for n in range(12)
]
TYPE = "Q34EALA9Character4Mesh"


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class CharacterMesh(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest("Requires GR8E69")
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runners(self, unit):
        path = native("mesh_character_" + unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build mesh_character_" + unit + " first")
        for source in (None, path):
            yield Run(source)

    def test_create_and_load(self):
        for r in self.runners("ctor"):
            headers = iter((SHAPES, GEOM))

            def load():
                r.wr(r.rr(3), LOADER)
                r.wr(LOADER, 1, 0, DYNAMIC)

            def lookup():
                self.assertEqual(r.rr(3), DYNAMIC)
                self.assertEqual(r.text(r.rr(4)), "Model")
                self.assertEqual(r.rd(r.rr(5)), 0)
                r.wr(r.rr(6) + 8, MODEL)
                return 1

            r.at("__builtin_new", lambda: next(headers))
            r.at("LoadFromFile__Q24EALA10EAGLLoaderPCcb", load)
            r.at("AddDynamicLoaderToRelease__18CAnimObjectFactoryPQ24EAGL13DynamicLoader",
                 lambda: r.tracecall(r.rr(3), r.rr(4)))
            r.at("GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol", lookup)
            r.call("__" + TYPE + "PCcb", MESH, NAME, 1)
            self.assertEqual(r.trace, [(addr("g_AnimObjFactory"), DYNAMIC)])
            self.assertEqual([r.rd(MESH + i) for i in (8, 12, 20, 36, 48)], [LOADER, MODEL, SHAPES, GEOM, 1])
            self.assertEqual(r.rd(LOADER), 1)

    def test_names(self):
        for r in self.runners("show"):
            def compare():
                a, b = [r.text(r.rr(i)).lower() for i in (3, 4)]
                return (a > b) - (a < b)

            r.at("strcasecmp", compare)
            r.wr(MESH + 36, GEOM)
            r.wr(GEOM + 4, NODE)
            r.wr(NODE + 16, NAME)
            r.cstring(NAME, "Helmet")
            for method, key, hidden in (("Hide", "helmet", 1), ("Show", "Boot", 1), ("Show", "HELMET", 0)):
                r.cstring(KEY, key)
                r.call(method + "__" + TYPE + "PCc", MESH, KEY)
                self.assertEqual(r.rd(NODE + 28), hidden)

    def test_draw_passes(self):
        for r in self.runners("draw"):
            r.at("_M_increment__Q24_STLt10_Rb_global1ZbPQ24_STL18_Rb_tree_node_base", lambda: GEOM)
            r.at("Draw__Q24EAGL5ModelRC7MATRIX4", lambda: r.tracecall(r.rr(3), r.rr(4)))
            draw = "Draw__" + TYPE + "R12CDrawContextb"
            r.call(draw, MESH, CONTEXT, 1)
            self.assertFalse(r.trace)
            r.wr(MESH + 12, MODEL)
            r.wr(MESH + 20, SHAPES)
            r.wr(MESH + 36, GEOM)
            r.wr(GEOM + 8, NODE)
            r.wr(SHAPES + 8, SHAPES)
            r.wr(CONTEXT + 192, VIEW)
            for first, hidden, requested, expected in ((1, 0, 1, 1), (1, 0, 0, 0), (0, 0, 0, 1), (1, 1, 1, 0)):
                r.wr(NODE + 20, GROUP, first, hidden)
                r.call(draw, MESH, CONTEXT, requested)
                self.assertEqual(r.rd(GROUP), expected)
            self.assertEqual(r.trace, [(MODEL, VIEW)] * 4)
