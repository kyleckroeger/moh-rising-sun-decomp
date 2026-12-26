"""Check the GR8E69 collision database initializer with its native pointer helpers."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, memory, native

INIT = 'Init__10CCDBObjectP3CDB'
OBJ, DB = 0x10100000, 0x10110000


def exercise(r, case):
    # Poison the entire object so writes to either fourth vector word are visible.
    r.u.mem_write(OBJ, bytes([0xA5]) * 48)
    if case == 'tree':
        # Two triangles, two differently sized groups and leaves, two branches.
        r.wr(DB + 20, 2, 2, 2, 1, 0x100, 0x140, 0x180, 0x240, 0x280)
        r.wr(DB + 0x100, 0x300, 0x30C, 0x318, 0xCAFE1234)
        r.wr(DB + 0x110, 0x318, 0, 0x324, 0xBABE5678)
        r.wr(DB + 0x140 + 16, 0)
        r.wr(DB + 0x154 + 16, 2, 0x100, 0x110)
        r.wr(DB + 0x180 + 64, 2, 0x140, 0x154)
        r.wr(DB + 0x1CC + 64, 1, 0x154)
        r.wr(DB + 0x240, 1, 0x25C, 0x180)
        r.wr(DB + 0x25C, 1, 0x1CC, 0)
        r.wf(DB + 56, 3.5, 6, 8.25, -0.5, 0.75, 1.125, 0.25, -0.5, -0.75,
             -0.75, -0.375, 0.25, 4, -8, 1.125)
    elif case == 'rounding':
        # The first product rounds differently when added to 2^-24 before rounding.
        a = 1 + 2**-23
        r.wr(DB + 24, 1)
        r.wr(DB + 44, 0x180)
        r.wf(DB + 56, 2 * a, 2, 2, a, 0, 0, 2**-24, 1, 0, 0, 0, 1, 0, 0, 0)
    elif case == 'no_leaves':
        r.wr(DB + 36, 0x100, 0, 0, 0, 0x280)
        r.wf(DB + 56, *range(1, 16))
    r.call(INIT, OBJ, 0 if case == 'null' else DB)
    return memory(r, OBJ, 48), memory(r, DB, 0x340)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class CollisionDatabaseSetup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('geometry_cdbobject')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build geometry_cdbobject first')

    def run_case(self, case):
        r = Run(self.path)
        self.assertEqual(exercise(Run(), case), exercise(r, case))
        self.assertEqual(r.rd(OBJ + 4), 0 if case == 'null' else DB)
        for off in (0, 8, 12, 28, 44):
            self.assertEqual(r.rd(OBJ + off), 0xA5A5A5A5)
        return r

    def test_nested_relocations_and_projected_extents(self):
        r = self.run_case('tree')
        for offset, expected in [
            (36, [0x100, 0x140, 0x180, 0x240, 0x280]),
            (0x100, [0x300, 0x30C, 0x318]),
            (0x110, [0x318, 0, 0x324]),
            (0x168, [0x100, 0x110]),
            (0x1C4, [0x140, 0x154]),
            (0x210, [0x154]),
            (0x244, [0x25C, 0x180]),
            (0x260, [0x1CC, 0]),
        ]:
            self.assertEqual([r.rd(DB + offset + 4 * i) for i in range(len(expected))],
                             [DB + x if x else 0 for x in expected])
        self.assertEqual(r.rd(DB + 0x10C), 0xCAFE1234)
        self.assertEqual(r.rd(DB + 0x11C), 0xBABE5678)
        self.assertEqual(r.rf(OBJ + 16), (-0.71875, -12.359375, -4.125))
        self.assertEqual(r.rf(OBJ + 32), (8.71875, -3.640625, 6.375))

    def test_single_precision_fused_projection(self):
        r = self.run_case('rounding')
        self.assertEqual(r.rd(OBJ + 16), 0xBF800003)
        self.assertEqual(r.rd(OBJ + 32), 0x3F800003)

    def test_empty_paths(self):
        for case in ('null', 'no_leaves'):
            r = self.run_case(case)
            self.assertEqual(r.rf(OBJ + 16), (0, 0, 0))
            self.assertEqual(r.rf(OBJ + 32), (0, 0, 0))
            if case == 'no_leaves':
                self.assertEqual(r.rd(DB + 36), DB + 0x100)
                self.assertEqual(r.rd(DB + 52), DB + 0x280)
                self.assertEqual(r.rd(DB + 44), 0)
