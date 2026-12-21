"""Isolated GR8E69 matrix, projection and light uploads. No GPU or rendering."""

import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from test_dolphin_frames import addr, UNITS

FIFO = 0xCC008000
INPUT = 0x10038000
STATE = 0x10040000


def floats(values):
    return struct.pack(">" + "f" * len(values), *values)


class UploadRun(Run):
    def __init__(self, image):
        from unicorn import UC_HOOK_MEM_WRITE
        super().__init__(image)
        self.writes = []
        self.pairs = {}
        self.rw(13, addr("_SDA_BASE_"))
        self.wr(addr("__GXData"), STATE)
        self.u.mem_map(FIFO, 0x1000)
        self.u.hook_add(UC_HOOK_MEM_WRITE, self.capture, begin=FIFO, end=FIFO + 7)

    def capture(self, uc, access, address, size, value, data):
        assert address == FIFO
        self.writes.append((value & ((1 << (8 * size)) - 1)).to_bytes(size, "big"))

    def hook(self, u, pc, size, data):
        # Unicorn lacks these paired-single transfers. Model only W=0, GQR0
        # and finite float pairs. The helpers perform no arithmetic on pairs.
        word = self.rd(pc)
        op = word >> 26
        if op not in (56, 60):
            return super().hook(u, pc, size, data)
        assert not word & 0xF000
        reg = (word >> 21) & 31
        base = (word >> 16) & 31
        displacement = (word & 4095) - (4096 if word & 2048 else 0)
        address = (self.rr(base) if base else 0) + displacement
        if op == 56:
            self.pairs[reg] = bytes(u.mem_read(address, 8))
        elif address == FIFO:
            self.writes.append(self.pairs[reg])
        else:
            u.mem_write(address, self.pairs[reg])
        u.reg_write(ppc.R.UC_PPC_REG_PC, pc + 4)

    def send(self, name, values, *args):
        self.u.mem_write(INPUT, floats(values))
        self.u.mem_write(STATE, b"\xa5" * 1536)
        self.writes.clear()
        self.pairs.clear()
        self.call(name, INPUT, *args)
        assert bytes(self.u.mem_read(INPUT, 4 * len(values))) == floats(values)
        assert self.writes[0] == b"\x10"
        return self.writes[1:]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class GXUploads(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        if not (UNITS / unit / "compiled.elf").is_file():
            self.skipTest("Build the GX units first")
        for image in (None, UNITS / unit):
            with self.subTest(unit=unit, native=image is not None):
                yield UploadRun(image)

    def test_matrix_rows(self):
        values = [i - 3.5 for i in range(12)]
        for r in self.runs("GXLoadPosMtxImm"):
            position = r.send("GXLoadPosMtxImm", values, 3)
            self.assertEqual(position, [struct.pack(">I", 0xB000C)] +
                             [floats(values[i:i + 2]) for i in range(0, 12, 2)])
            normal = r.send("GXLoadNrmMtxImm", values, 3)
            rows = [floats(row) for i in (0, 4, 8) for row in (values[i:i + 2], values[i + 2:i + 3])]
            self.assertEqual(normal, [struct.pack(">I", 0x80409)] + rows)

    def test_texture_matrix_types(self):
        values = [i + 0.5 for i in range(12)]
        for r in self.runs("GXLoadTexMtxImm"):
            for index, kind, command, count in ((30, 1, 0x70078, 8), (30, 0, 0xB0078, 12),
                                                 (64, 0, 0xB0500, 12), (67, 0, 0xB050C, 12)):
                writes = r.send("GXLoadTexMtxImm", values, index, kind)
                self.assertEqual(writes, [struct.pack(">I", command)] +
                                 [floats(values[i:i + 2]) for i in range(0, count, 2)])

    def test_projection_layouts(self):
        matrix = [i - 4.25 for i in range(16)]
        for r in self.runs("GXSetProjection"):
            for kind in (0, 1):
                values = [matrix[i] for i in (0, 2 + kind, 5, 6 + kind, 10, 11)]
                forms = (("GXSetProjection", matrix, kind), ("GXSetProjectionv", [kind] + values))
                for args in forms:
                    writes = r.send(*args)
                    self.assertEqual(writes, [struct.pack(">I", 0x61020)] +
                                     [floats(values[i:i + 2]) for i in (0, 2, 4)] +
                                     [struct.pack(">I", kind)])
                    self.assertEqual(r.rd(STATE + 1240), kind)
                    self.assertEqual(r.u.mem_read(STATE + 1244, 24), floats(values))
                    self.assertEqual(r.u.mem_read(STATE + 2, 2), b"\x00\x01")

    def test_light_slots(self):
        values = [i + 1.25 for i in range(16)]
        for r in self.runs("GXLight"):
            for slot in (0, 3, 7):
                writes = r.send("GXLoadLightObjImm", values, 1 << slot)
                self.assertEqual(writes[:5], [struct.pack(">I", 0xF0600 + slot * 16)] +
                                 [bytes(4)] * 3 + [floats(values[3:4])])
                self.assertEqual(writes[5:], [floats(values[i:i + 2]) for i in range(4, 16, 2)])
                self.assertEqual(r.u.mem_read(STATE + 2, 2), b"\x00\x01")

    def test_viewport_readback(self):
        for r in self.runs("GXViewport"):
            values = floats((6.0, 17.5, 640.0, 480.0, 0.25, 0.75))
            r.u.mem_write(STATE + 1268, values)
            r.u.mem_write(INPUT - 4, b"\xa5" * 32)
            r.call("GXGetViewportv", INPUT)
            self.assertEqual(r.u.mem_read(INPUT - 4, 32), b"\xa5" * 4 + values + b"\xa5" * 4)
            self.assertEqual(r.writes, [])
