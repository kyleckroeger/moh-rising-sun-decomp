"""GR8E69 differential PowerPC fixtures for the front end and viewport.

External calls are stubs. The fixtures exercise isolated functions only.
"""
import math
import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

ROOT = Path(__file__).resolve().parents[1]
OBJ, AUX, VT = 0x10020000, 0x10030000, 0x10040000
SHAPE = "SetShape__Q24EAGL8ViewPortffffff"


@unittest.skipIf(ppc.Uc is None, "Unicorn unavailable")
class ObjectAndViewChecks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest("Pinned original unavailable")
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, unit, run, partial=False):
        directory = ROOT / "build" / ("comparisons" if partial else "reconstruction/units") / unit
        if not (directory / "compiled.elf").exists():
            self.skipTest(f"Build {unit} first")
        target = run(Run())
        self.assertEqual(target, run(Run(directory)))
        return target

    def test_stable_depth_order(self):
        def sort(r):
            r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)))
            r.wr(OBJ, len(keys))
            for i, key in enumerate(keys):
                r.wr(OBJ + 4 + 8 * i, AUX + 4 * i, key)
            r.wr(OBJ + 4 + 8 * len(keys), 0x11223344)
            r.call("SortObjects__t14FEObjectSorter1i1024", OBJ)
            self.assertEqual(r.rd(OBJ), len(keys))
            self.assertEqual(r.rd(OBJ + 4 + 8 * len(keys)), 0x11223344)
            return [(r.rd(OBJ + 4 + 8*i), r.rd(OBJ + 8 + 8*i)) for i in range(len(keys))]

        for keys in ([], [0], [0x80000000, 3, 0xFF00, 3, 0xFFFFFFFF, 0x200000, 0, 3],
                     [(i * 0x81300409) & 0xFFFFFFFF for i in range(160)]):
            with self.subTest(count=len(keys)):
                expected = sorted(((AUX + 4*i, key) for i, key in enumerate(keys)), key=lambda e: e[1])
                self.assertEqual(self.compare("feng_object_sort", sort), expected)

    def test_key_pool_lifetime(self):
        def cleanup(r):
            events = []
            free = OBJ + 12 + 256 * 32
            r.wr(free, 3)
            for i in range(256):
                r.wr(OBJ + 12 + i * 32 + 8, VT)
            r.slot(VT, 8, lambda: events.append(("element", r.rr(3), r.rr(4))))

            def unlink():
                self.assertEqual(r.rr(3), free)
                count = r.rd(free)
                events.append(("unlink", count))
                r.wr(free, count - 1)
            r.at("RemHead__9FEMinList", unlink)
            r.at("Purge__9FEMinList", lambda: events.append(("purge", r.rd(r.rr(3)))))
            r.at("__builtin_delete", lambda: events.append(("delete", r.rr(3))))
            r.call("_._t10FEPoolNode2Z9FEKeyNodei256", OBJ, flag)
            return events

        for flag in (0, 1, 2, 3):
            expected = [("unlink", i) for i in (3, 2, 1)] + [("purge", 0)]
            expected.extend(("element", OBJ + 12 + 32 * i, 0) for i in reversed(range(256)))
            if flag & 1:
                expected.append(("delete", OBJ))
            self.assertEqual(self.compare("feng_key_pool_dtor", cleanup), expected)

    def test_group_cleanup(self):
        def cleanup(r):
            events = []
            r.at("Purge__9FEMinList", lambda: events.append(("purge", r.rr(3), r.rd(r.rr(3) + 12))))
            r.at("_._8FEObject", lambda: events.append(("base", r.rr(3), r.rr(4))))
            r.call("_._7FEGroup", OBJ, flag)
            return events

        for flag in (0, 1, 2, 3):
            self.assertEqual(self.compare("feng_group_dtor", cleanup),
                             [("purge", OBJ + 88, ppc.symbols["_vt.9FEMinList"]["address"]),
                              ("base", OBJ, flag)])

    def test_bounded_copy(self):
        def copy(r):
            r.u.mem_write(OBJ, b"\xa5" * 16)
            r.u.mem_write(AUX, struct.pack(">5H", 0x8033, 0xFFFF, 0x1234, 0, 99))
            r.call("CopyString__H1Zs_PsPCX01Ul_v", dest, source, capacity)
            return bytes(r.u.mem_read(OBJ, 16))

        for dest, source in ((OBJ, AUX), (OBJ, 0), (0, AUX)):
            for capacity in (0, 1, 2, 4, 6):
                with self.subTest(destination=dest, source=source, capacity=capacity):
                    value = self.compare("compare_feng_copy_bounded", copy, partial=True)
                    prefix = b""
                    if dest and capacity:
                        text = bytes.fromhex("8033ffff1234") if source else b""
                        prefix = text[:2 * (capacity - 1)] + b"\0\0"
                    self.assertEqual(value, prefix.ljust(16, b"\xa5"))

    def test_region_window(self):
        def sample(r):
            r.wr(ppc.symbols["_Q24EAGL14ProfilerRegion.gBufferHead"]["address"], index)
            r.wf(OBJ + 4 + 4*index, 16.0)
            r.wf(OBJ + 132, 80.0)
            r.wf(OBJ + 136 + 4*index, 4.0)
            r.wf(OBJ + 264, 40.0)
            r.wr(OBJ + 272, elapsed, 12)
            r.wf(OBJ + 280, 4.0)
            r.wr(OBJ + 284, idle)
            r.call("ProcessRegion__Q24EAGL14ProfilerRegionUi", OBJ, 160)
            self.assertEqual(r.rf(OBJ + 132, 1)[0], 64 + elapsed)
            self.assertEqual(r.rf(OBJ + 264, 1)[0], 36 + elapsed / 4)
            self.assertEqual(r.rd(OBJ + 284), 0 if elapsed else min(idle + 1, 32))
            return bytes(r.u.mem_read(OBJ, 296))

        for index, elapsed, idle in ((0, 80, 31), (14, 4, 0), (31, 0, 31), (11, 0, 32)):
            self.compare("eagl_profiler_update", sample)

    def test_screen_space_projection(self):
        def orthographic(r):
            calls = []
            r.u.mem_write(OBJ, b"\xa5" * 428)
            r.wr(OBJ + 224, width, height)

            def matrix():
                calls.append((r.rr(3), *(r.fr(i) for i in range(1, 7))))
                r.wf(r.rr(3), *range(1, 17))

            r.at("C_MTXOrtho", matrix)
            r.at("GXSetProjection", lambda: calls.append((r.rr(3), r.rr(4))))
            r.fw(1, near)
            r.fw(2, far)
            r.call("SetOrthographicScreenSpace__Q24EAGL8ViewPortff", OBJ)
            self.assertEqual(calls, [(OBJ + 344, 0.0, height, 0.0, width, near, far), (OBJ + 344, 1)])
            self.assertEqual(r.rd(OBJ + 16), 1)
            self.assertEqual(r.rf(OBJ + 240, 4), (0.0, 0.75, near, far))
            self.assertEqual(r.rf(OBJ + 56, 8), (0, 0, 11, 0, 4, 8, 12, 1))
            return bytes(r.u.mem_read(OBJ, 428))

        for width, height, near, far in ((640, 480, 0, 1), (321, 199, -0.5, 200), (-1, -2, 1, 0)):
            with self.subTest(width=width, height=height):
                self.compare("eagl_viewport_ortho", orthographic)

    def test_clipped_projection(self):
        def shape(r):
            calls = []
            r.u.mem_write(OBJ, b"\xa5" * 428)
            r.wr(OBJ + 12, AUX)
            r.wr(OBJ + 16, projection)
            r.wr(AUX + 12, VT)
            r.wf(OBJ + 240, 60.0, 1.25, 0.25, 256.0)

            def screen():
                self.assertEqual(r.rr(3), AUX)
                r.wf(r.rr(4), 640.0)
                r.wf(r.rr(5), 480.0)
            r.slot(VT, 24, screen)
            r.at("GetProjectionType__CQ24EAGL8ViewPort", lambda: r.rd(r.rr(3) + 16))

            def matrix():
                calls.append(("matrix", r.rr(3), *(r.fr(i) for i in range(1, 5))))
                r.wf(r.rr(3), *range(1, 17))
            r.at("C_MTXPerspective", matrix)
            r.at("GXSetProjection", lambda: calls.append(("projection", r.rr(3), r.rr(4))))
            for name, fn in (("tanf", math.tan), ("atanf", math.atan), ("sinf", math.sin)):
                r.at(name, lambda f=fn: r.fw(1, struct.unpack(">f", struct.pack(">f", f(r.fr(1))))[0]))
            for i, value in enumerate((*rect, 0.125, 0.875), 1):
                r.fw(i, value)
            r.call(SHAPE, OBJ)
            self.assertEqual(r.rd(OBJ + 412), full_screen)
            self.assertEqual(bool(calls), projection == 0)
            return calls, bytes(r.u.mem_read(OBJ, 428))

        for projection in (0, 1):
            for rect, full_screen in (((0, 0, 640, 480), 1), ((-16, -8, 680, 512), 1),
                                      ((590, 452, 72, 90), 0), ((-50, 10, 32, 0), 0),
                                      ((2.5, 3.25, 240, 120), 0)):
                with self.subTest(projection=projection, rect=rect):
                    self.compare("compare_eagl_viewport_shape", shape, partial=True)
