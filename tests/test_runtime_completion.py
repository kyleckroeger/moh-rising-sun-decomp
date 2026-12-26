"""Original/native GR8E69 checks for startup, library transfers and movie decoding."""

import math
import random
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run


def address(name):
    return ppc.symbols[name]["address"]


BASE = 0x10020000


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class RuntimeCompletion(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        native = ppc.built_unit(unit)
        if not (native / "compiled.elf").is_file():
            self.skipTest(f"Build {unit} first")
        for image in (None, native):
            with self.subTest(unit=unit, native=image is not None):
                yield Run(image)

    def test_cvt_fp2unsigned(self):
        # Stay within the C cast's defined domain. Exercise both conversion
        # paths, their immediate neighbors at 2**31, and fractional inputs.
        values = [-0.75, -0.0, 0.0, 0.75, 1.0, 3.875, 65535.5]
        for boundary in (2**31, 2**32):
            values.extend([boundary - 1.0, math.nextafter(float(boundary), 0.0)])
        values.extend([float(2**31), math.nextafter(float(2**31), math.inf), 2**31 + 1.5])
        rng = random.Random(0x1AFE54)
        values.extend(rng.random() * 2**32 for _ in range(64))

        for r in self.runs("sn_eabi"):
            for value in values:
                with self.subTest(value=value):
                    r.fw(1, value)
                    self.assertEqual(r.call("__cvt_fp2unsigned"), int(value))
                    self.assertEqual(r.rr(1), 0x10FF0000)

    def test_global_constructor_list(self):
        for r in self.runs("libgcc_main"):
            guard = 0x804474A8
            entries = (0x80001000, 0x80001004, 0x80001008)
            for i, entry in enumerate(entries):
                r.hooks[entry] = lambda i=i: r.tracecall(i, r.rd(guard))
            for count, order in ((0, []), (2, [1, 0]), (-1, [2, 1, 0])):
                r.trace.clear()
                r.wr(guard, 0)
                r.wr(address("__CTOR_LIST__"), count, *entries, 0)
                r.call("__main")
                r.call("__main")
                self.assertEqual(r.trace, [(i, 1) for i in order])
                self.assertEqual(r.rd(guard), 1)

    def test_sn_reentrant_stdio(self):
        for r in self.runs("newlib_cleanup_r"):
            r.u.mem_write(BASE, b"\x55" * 772)
            r.call("_sn_sinit", BASE)
            self.assertEqual(r.rd(BASE + 56), 1)
            self.assertEqual(r.rd(BASE + 60), address("_cleanup_r"))
            first = BASE + 484
            glue = address("_sn_stat_g")
            self.assertEqual([r.rd(BASE + i) for i in (472, 476, 480)], [glue, 3, first])
            self.assertEqual([r.rd(glue + i) for i in (0, 4, 8)], [0, 10, address("_sn_iobf")])
            for fd, flags in enumerate((4, 9, 10)):
                file = first + fd * 96
                self.assertEqual([r.rd(file + i) for i in range(0, 32, 4)],
                                 [0, 0, 0, (flags << 16) | fd, 0, 0x55555555, 0, file])
                for i, name in enumerate(("__sread", "__swrite", "__sseek", "__sclose")):
                    self.assertEqual(r.rd(file + 32 + 4 * i), address(name))
                self.assertEqual(r.rd(file + 92), BASE)

    def test_fs_request_bytes(self):
        for r in self.runs("FSasync"):
            r.at("SNDVDWrite_init", lambda: r.tracecall("init", r.rr(3)))
            r.at("SNDVDWriteNoDMA_next", lambda: r.tracecall(
                "write", bytes(r.u.mem_read(r.rr(3), r.rr(4)))))
            for ack, operation in ((0, 11), (1, 9)):
                r.trace.clear()
                r.wr(address("g_bDoFSACK"), ack)
                r.call("DoFSReadHeader", -3, BASE, 0x2345, 0x123456)
                request = struct.pack(">BxH4xB3xiII", 9, 0x1000, operation, -3, 0x123456, 0x2345)
                self.assertEqual(r.trace, [("init", 24), ("write", request)])

    def test_idct_column_and_row(self):
        rng = random.Random(0x746C4)
        vectors = [[0] * 8, [-12345] + [0] * 7]
        vectors.extend([0] * i + [65536] + [0] * (7 - i) for i in range(8))
        vectors.extend([rng.randrange(-262144, 262144) for _ in range(8)] for _ in range(20))
        expected = {}
        for r in self.runs("ea_madidct"):
            for name, stride in (("IdctColumn", 8), ("IdctRow", 1)):
                for i, vector in enumerate(vectors):
                    with self.subTest(name=name, vector=i):
                        r.wr(BASE, *vector)
                        out = BASE + 0x100
                        r.u.mem_write(out - 4, b"\x55" * 264)
                        r.call(name, BASE, out)
                        self.assertEqual(r.u.mem_read(BASE, 32), struct.pack(">8i", *vector))
                        result = bytes(r.u.mem_read(out - 4, 264))
                        self.assertEqual(result, expected.setdefault((name, i), result))
                        for j in range(-1, 65):
                            if j not in range(0, 8 * stride, stride):
                                self.assertEqual(r.rd(out + j * 4), 0x55555555)
                            elif i < 2:
                                self.assertEqual(r.rd(out + j * 4), vector[0] & 0xFFFFFFFF)

    def test_idct_blocks(self):
        rng = random.Random(0x74998)
        blocks = [[0] * 64, [-12345] + [0] * 63, [0] * 63 + [65536]]
        blocks.append([rng.randrange(-262144, 262144) for _ in range(64)])
        inputs = address("idctinput")
        work = inputs + 256
        expected = {}
        for r in self.runs("ea_madidct"):
            for index, block in enumerate(blocks):
                for stride in (8, 13):
                    with self.subTest(block=index, stride=stride):
                        r.wr(inputs, *block)
                        r.u.mem_write(work, b"\x55" * 256)
                        length = 8 * stride + 2
                        r.u.mem_write(BASE - 4, b"\x55" * (4 * length))
                        r.call("idctcompute", BASE, stride)
                        self.assertEqual(r.u.mem_read(inputs, 256), struct.pack(">64i", *block))
                        output = struct.unpack(f">{length}i", r.u.mem_read(BASE - 4, 4 * length))
                        result = bytes(r.u.mem_read(work, 256)), output
                        self.assertEqual(result, expected.setdefault((index, stride), result))
                        for pos, value in enumerate(output, -1):
                            if pos < 0 or pos >= 8 * stride or pos % stride >= 8:
                                self.assertEqual(value, 0x55555555)
                            elif index < 2:
                                self.assertEqual(value, block[0])

    def test_arena_result(self):
        # MEM_initadr forwards the main arena and preserves the size returned
        # by MEMCLASS_create, even though mallocinit ignores that result.
        for r in self.runs("ea_meminitadr"):
            def create():
                self.assertEqual((r.rr(3), r.text(r.rr(4))), (0, "RAM"))
                self.assertEqual((r.rr(5), r.rr(6)), (BASE, 0x100000))
                self.assertEqual(tuple(r.rr(i) for i in range(7, 11)), (32, 32, 0, 0))
                self.assertEqual((r.rd(r.rr(1) + 8), r.rd(r.rr(1) + 12)), (0, 1))
                return 0xFFEE0

            r.at("MEMCLASS_create", create)
            self.assertEqual(r.call("MEM_initadr", BASE, 0x100000), 0xFFEE0)

    def test_small_pool_setup(self):
        pools = [(928, 1), (544, 2), (3328, 4), (3680, 8), (5088, 16)]
        for r in self.runs("startup_MallocInit"):
            table = address("g_smallPool")
            names = ["SetupVM__Fv", "OSGetArenaHi", "OSGetArenaLo", "OSInit",
                     "DVDInit", "VIInit", "PADInit"]
            for name in names:
                r.at(name, lambda name=name: r.tracecall(name) or 0)
            r.at("OSGetArenaHi", lambda: r.tracecall("OSGetArenaHi") or BASE + 0x100000)
            r.at("OSGetArenaLo", lambda: r.tracecall("OSGetArenaLo") or BASE)
            r.at("MEM_initadr", lambda: r.tracecall("arena", r.rr(3), r.rr(4)))
            allocations = iter(BASE + i * 0x80000 for i in range(5))

            def allocate():
                r.tracecall("alloc", r.text(r.rr(3)), r.rr(4), r.rr(5))
                return next(allocations)

            r.at("DWI_alloc", allocate)
            r.at("memset", lambda: r.tracecall("fill", r.rr(3), r.rr(4), r.rr(5)) or r.rr(3))
            r.at("Reset__7MemPool", lambda: r.tracecall("reset", r.rr(3)))
            r.at("MemInit__11CScreenEAGL", lambda: r.tracecall("screen"))
            r.call("mallocinit")
            expected = [(name,) for name in names] + [("arena", BASE, 0x100000)]
            for i, (count, words) in enumerate(pools):
                block = BASE + i * 0x80000
                length = count * words * 4
                pool = table + i * 24
                expected.extend([("alloc", "source/system/sys_mempool.h:39", length + count // 8, 1024),
                                 ("fill", block, 0xAA, length), ("reset", pool)])
                self.assertEqual([r.rd(pool + k) for k in (0, 4, 8, 12, 20)],
                                 [block, block + length, count, count // 32, words])
            self.assertEqual(r.trace, expected + [("screen",)])

    def test_scratchpad_trailer(self):
        import binascii
        from test_save_flow import glob

        for r in self.runs("compare_mc_generate_crc"):
            r.at("DWI_alloc", lambda: r.tracecall("alloc", r.rr(4), r.rr(5)) or BASE + 512)
            r.at("__builtin_delete", lambda: r.tracecall("free", r.rr(3)))
            for size in (0, 4, 17, 128):
                data = bytes((i * 37 + 11) & 255 for i in range(size))
                r.trace.clear()
                r.wr(glob("g_uGameDataSize"), size)
                r.wr(glob("g_pScratchpad"), BASE)
                r.wr(address("_14SPlayerProfile.VERSION"), 411)
                r.u.mem_write(BASE, data + b"\x55" * 12)
                r.call("GenerateScratchpadCRC__Fv")
                self.assertEqual(r.trace, [("alloc", 28, 1024), ("free", BASE + 512)])
                self.assertEqual(r.u.mem_read(BASE, size + 12),
                                 data + struct.pack(">III", binascii.crc32(data), 411, 0x55555555))
