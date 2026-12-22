"""Isolated PowerPC checks for the GR8E69 shape helpers and constructor."""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

BUILD = Path(__file__).resolve().parents[1] / "build"
UNITS = BUILD / "reconstruction/units"
BUFFER = 0x10020000


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class EAShapeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, native):
        if not (native / "compiled.elf").is_file():
            self.skipTest(f"Build {native.name} first")
        for variant in (None, native):
            with self.subTest(unit=native.name, native=variant is not None):
                yield Run(variant)

    def test_create_size(self):
        for r in self.runs(UNITS / "ea_creates"):
            self.assertEqual(r.call("SHAPE_createsize", 8, 8, 4, 32, 0, 8, 12), 188)
            self.assertEqual(r.call("SHAPE_createsize", 1, 1, 0, 0, 6, 0, 0), 20)
            self.assertEqual(r.call("SHAPE_createsize", 0, 8, 4, 0, 0, 0, 0), 16)
            self.assertEqual(r.call("SHAPE_createsize", 2, 4, 15, 0, 1, 0, 0), 52)

    def test_layout_sizes(self):
        for r in self.runs(UNITS / "ea_shpsize"):
            # 5x5 pixels, 32 bits per pixel. Swizzled storage uses four 4x4 tiles.
            self.assertEqual(r.call("SHAPE_size__FiiiUib", 22, 5, 5, 0, 0), 116)
            self.assertEqual(r.call("SHAPE_size__FiiiUib", 22, 5, 5, 0, 1), 272)
            r.wr(BUFFER, 124 << 24, 3)
            self.assertEqual(r.call("SHAPE_size", BUFFER), 32)
            r.wr(BUFFER, 111 << 24, 17)
            self.assertEqual(r.call("SHAPE_size", BUFFER), 25)

    def test_palette_chain(self):
        for r in self.runs(UNITS / "ea_shpclut"):
            r.wr(BUFFER, (24 << 24) | 64)
            r.wr(BUFFER + 64, 51 << 24)
            self.assertEqual(r.call("SHAPE_clut", BUFFER), BUFFER + 64)
            r.wr(BUFFER + 64, 111 << 24)
            self.assertEqual(r.call("SHAPE_clut", BUFFER), 0)

    def test_refpack_size(self):
        # Cover the three copy widths, a literal run and a two-byte tail.
        commands = bytes([
            0xe0, 1, 2, 3, 4,
            0x02, 0, 5, 6,
            0x82, 0x80, 0, 7, 8,
            0xc1, 0, 0, 0, 9,
            0xfe, 10, 11,
        ])
        for r in self.runs(UNITS / "ea_refsize"):
            packed = BUFFER + 0x100
            r.wr(packed, 0xdeadbeef)
            self.assertEqual(r.call("sizerefpack", 0, packed), 0)
            self.assertEqual(r.rd(packed), 0xdeadbeef)
            for header in (b"\x10\xfb", b"\x11\xfb\0\0\x1e"):
                stream = header + b"\x01\x23\x45" + commands
                r.u.mem_write(BUFFER, stream)
                self.assertEqual(r.call("sizerefpack", BUFFER, 0), 0x12345)
                self.assertEqual(r.call("sizerefpack", BUFFER, packed), 0x12345)
                self.assertEqual(r.rd(packed), len(stream))

    def constructors(self):
        for r in self.runs(UNITS / "ea_creates"):
            def fill():
                r.u.mem_write(r.rr(3), bytes([r.rr(4) & 255]) * r.rr(5))

            r.at("MEM_fill", fill)
            yield r

    def test_default_depth_skips_palette(self):
        for r in self.constructors():
            r.u.mem_write(BUFFER, b"\xCC" * 24)
            r.call("SHAPE_createat", BUFFER, 1, 1, 0, 32, 0, 0, 0)
            self.assertEqual(r.rd(BUFFER), 22 << 24)
            self.assertEqual(r.rd(BUFFER + 4), (1 << 16) | 1)
            self.assertEqual(bytes(r.u.mem_read(BUFFER + 16, 8)), b"\xCC" * 8)

    def test_palette_15_uses_two_bytes_per_colour(self):
        for r in self.constructors():
            r.u.mem_write(BUFFER, b"\xCC" * 116)
            r.call("SHAPE_createat", BUFFER, 8, 8, 4, 15, 0, 0, 0)
            self.assertEqual(r.rd(BUFFER), (24 << 24) | 64)
            self.assertEqual(r.rd(BUFFER + 48), 0xCCCCCCCC)
            self.assertEqual(r.rd(BUFFER + 64), 50 << 24)
            self.assertEqual(r.rd(BUFFER + 68), (16 << 16) | 1)
            self.assertEqual(bytes(r.u.mem_read(BUFFER + 80, 32)), b"\xFF" * 32)
            self.assertEqual(r.rd(BUFFER + 112), 0xCCCCCCCC)

    def test_create_at(self):
        for r in self.constructors():
            r.u.mem_write(BUFFER, b"\xCC" * 192)
            r.call("SHAPE_createat", BUFFER, 8, 8, 4, 32, 0, 8, 12)
            self.assertEqual(r.rd(BUFFER), (24 << 24) | 64)
            self.assertEqual(r.rd(BUFFER + 4), (8 << 16) | 8)
            self.assertEqual(r.rd(BUFFER + 64), (51 << 24) | 80)
            self.assertEqual(r.rd(BUFFER + 80), 0xFF000000)
            self.assertEqual(r.rd(BUFFER + 140), 0xFF0F0F0F)
            self.assertEqual(r.rd(BUFFER + 144), (111 << 24) | 16)
            self.assertEqual(r.rd(BUFFER + 148), 8)
            self.assertEqual(r.rd(BUFFER + 160), 105 << 24)
            self.assertEqual(r.rd(BUFFER + 164), 16)
            self.assertEqual(r.rd(BUFFER + 188), 0xCCCCCCCC)
