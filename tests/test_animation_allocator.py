"""Isolated PowerPC checks for the two animation pools and the overflow path."""

import itertools
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

MANAGER, POOL, OTHER, START, FALLBACK = [0x10100000 + n * 0x10000 for n in range(5)]
POOL_TYPE = "Q256_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa4Pool"
RESET, ALLOC = "Reset__" + POOL_TYPE, "Alloc__" + POOL_TYPE + "Ui"
CONTAINS, FREE = "Contains__C" + POOL_TYPE + "Pv", "Free__" + POOL_TYPE + "Pv"
ALLOCATOR = "Q44EALA9Character9Animation9Allocator"
GLOBAL = "_56_GLOBAL_.N.source_Character_AnimationAllocator.cppQFaaaa.g_pAllocator"


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class AnimationAllocator(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest("Requires GR8E69")
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runners(self, unit):
        path = native("animation_" + unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build animation_" + unit + " first")
        for source in (None, path):
            yield Run(source)

    def test_pool_lifetime(self):
        for r in self.runners("pool_life"):
            def allocate():
                self.assertEqual(r.rr(4), 44)
                self.assertEqual(r.rr(5), 1024)
                return POOL

            def storage():
                self.assertEqual([r.rr(i) for i in range(4, 8)], [160, 64, 16, 0])
                return START

            r.at("DWI_alloc", allocate)
            r.at("MEM_allocalign", storage)
            r.at("MEM_free", lambda: r.tracecall("free", r.rr(3)))
            r.at("__builtin_delete", lambda: r.tracecall("delete", r.rr(3)))
            r.call("Create__" + POOL_TYPE + "Ui", MANAGER, 160)
            self.assertEqual((r.rd(MANAGER), r.rd(POOL)), (POOL, 1))
            self.assertEqual((r.rd(POOL + 16), r.rd(POOL + 40)), (START, 0))
            r.call("_._" + POOL_TYPE, POOL, 3)
            self.assertEqual(r.trace, [("free", START), ("delete", POOL)])

    def test_extent(self):
        for r in self.runners("pool_contains"):
            r.wr(POOL + 8, START, 160)
            for offset in (-1, 0, 1, 159, 160, 161):
                self.assertEqual(r.call(CONTAINS, POOL, START + offset), 0 <= offset <= 160)

    def test_split_and_coalesce(self):
        for unit in ("pool_reset", "pool_alloc", "pool_free"):
            for r in self.runners(unit):
                for generation, order in enumerate(itertools.permutations(range(3)), 1):
                    r.wr(POOL + 8, START, 160)
                    r.call(RESET, POOL)
                    self.assertEqual(r.rd(POOL + 40), generation)
                    blocks = [r.call(ALLOC, POOL, size) for size in (16, 12, 48)]
                    self.assertEqual(blocks, [START + 128, START + 96, START + 16])
                    self.assertEqual(r.rd(POOL + 16), 0)
                    self.assertEqual(r.call(ALLOC, POOL, 1), 0)
                    for index in order:
                        r.call(FREE, POOL, blocks[index])
                    self.assertEqual(r.rd(POOL + 16), START)
                    self.assertEqual([r.rd(START + i) for i in (0, 4, 8, 156)], [160, 0, 0, START])
                    before = memory(r, START, 160)
                    r.call(FREE, POOL, FALLBACK)
                    self.assertEqual(memory(r, START, 160), before)

    def test_free_separated_blocks_then_bridge(self):
        for r in self.runners("pool_free"):
            r.wr(POOL + 8, START, 160)
            r.call(RESET, POOL)
            high, middle, low = [r.call(ALLOC, POOL, size) for size in (16, 12, 48)]
            r.call(FREE, POOL, high)
            r.call(FREE, POOL, low)
            # The still-allocated middle block prevents either merge.
            upper = START + 112
            self.assertEqual(r.rd(POOL + 16), START)
            self.assertEqual([r.rd(START + i) for i in (0, 4, 8, 76)], [80, 0, upper, START])
            self.assertEqual([r.rd(upper + i) for i in (0, 4, 8, 44)], [48, START, 0, upper])
            r.call(FREE, POOL, middle)
            self.assertEqual([r.rd(START + i) for i in (0, 4, 8, 156)], [160, 0, 0, START])

    def test_overflow_and_delete(self):
        for r in self.runners("allocator"):
            r.wr(MANAGER + 4, POOL, OTHER, 0, 0)
            r.wr(POOL + 8, START, 64)
            r.wr(OTHER + 8, START + 256, 64)
            r.at("DWI_alloc", lambda: FALLBACK)
            r.at("DWI_free", lambda: r.tracecall("external", r.rr(3)))
            r.at(FREE, lambda: r.tracecall("pool", r.rr(3), r.rr(4)))
            r.call("Reset__" + ALLOCATOR, MANAGER)
            for expected, overflow in [(START + 16, 0), (START + 272, 1), (FALLBACK, 1)]:
                self.assertEqual(r.call("NewBlockAux__" + ALLOCATOR + "Ui", MANAGER, 32), expected)
                self.assertEqual(r.rd(MANAGER + 12), overflow)
            for resetting in (0, 1):
                r.wr(MANAGER + 16, resetting)
                for ptr in (START + 16, START + 272, FALLBACK):
                    r.call("DeleteBlockAux__" + ALLOCATOR + "Pv", MANAGER, ptr)
            self.assertEqual(r.trace, [("pool", POOL, START + 16), ("pool", OTHER, START + 272),
                                       ("external", FALLBACK), ("external", FALLBACK)])

    def test_recache_only_after_overflow(self):
        for r in self.runners("allocator_update"):
            r.wr(addr(GLOBAL), MANAGER)
            r.wr(MANAGER + 4, POOL, OTHER, 0, 0)
            r.wr(POOL + 8, START, 64)
            r.wr(OTHER + 8, START + 256, 64)
            for action in ("DecacheAll", "EncacheAll"):
                r.at(action + "__Q34EALA9Character9Animation",
                     lambda action=action: r.tracecall(action, r.rd(MANAGER + 16)))
            update = "Update__Q34EALA9Character9Animation"
            r.call(update)
            self.assertFalse(r.trace)
            r.wr(MANAGER + 12, 1)
            r.call(update)
            r.call(update)
            self.assertEqual(r.trace, [("DecacheAll", 1), ("EncacheAll", 0)])
            self.assertEqual([r.rd(p + 40) for p in (POOL, OTHER)], [1, 1])
