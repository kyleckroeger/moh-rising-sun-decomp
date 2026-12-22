"""Behavioral evidence for the two unsized GameCube skinning entries.

Exercise the two original programs and the source-built DVD entry with a fake
graphics FIFO and an independent scalar computation.
"""

import struct
import unittest

import test_explosion_grenade as ppc
from test_executable_boundaries import auxiliary
from test_gx_uploads import UploadRun, floats

PARAMETERS = 0x100a0000
PALETTE = 0x100b0000
TRANSFORM = 0x100c0000


def single(x):
    return struct.unpack(">f", struct.pack(">f", x))[0]


def weight_word(value, index):
    """The low byte doubles as the matrix index and participates in the float."""
    return struct.unpack(">f", struct.pack(">f", value)[:3] + bytes([index]))[0]


class SkinRun(UploadRun):
    def hook(self, u, pc, size, data):
        word = self.rd(pc)
        op = word >> 26
        destination = (word >> 21) & 31
        if op != 4:
            super().hook(u, pc, size, data)
            if op == 56:
                self.fw(destination, struct.unpack(">ff", self.pairs[destination])[0])
            return

        # Only ps_muls0 and ps_madds0 occur here. Keep the first lane visible
        # to scalar stores. Use small finite operands for this arithmetic model.
        a, b, c = (word >> 16) & 31, (word >> 11) & 31, (word >> 6) & 31
        xo = (word >> 1) & 31
        assert xo in (12, 14) and (xo == 14 or not b) and not word & 1
        addend = (0., 0.) if xo == 12 else struct.unpack(">ff", self.pairs[b])
        scale = self.fr(c)
        result = [single(x * scale + y) for x, y in zip(struct.unpack(">ff", self.pairs[a]), addend)]
        self.fw(destination, result[0])
        self.pairs[destination] = floats(result)
        u.reg_write(ppc.R.UC_PPC_REG_PC, pc + 4)


def expected_uploads(records, palette, transform):
    """Independently predict the two command streams with scalar matrix products."""
    stream = bytearray()
    for index, weights in enumerate(records):
        matrices = [palette[struct.pack(">f", value)[-1]] for value in weights]
        if weights[1] == 0:
            blended = matrices[0]
        else:
            blended = [0.] * 16
            for weight, matrix in zip(weights, matrices):
                blended = [single(acc + weight * value) for acc, value in zip(blended, matrix)]
        rows = []
        for row in range(3):
            values = [0.] * 4
            for k in range(4):
                for col in range(4):
                    values[col] = single(values[col] + transform[4 * k + row] * blended[4 * k + col])
            rows.append(values)
        for command, width in ((0x10000b00, 4), (0x10000804, 3)):
            stream.extend(struct.pack(">IB", command, (index * 3 * width) & 0xff))
            stream.extend(floats([x for row in rows for x in row[:width]]))
    return bytes(stream)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class SkinMatrixWindows(unittest.TestCase):
    def test_rebuilt_pair(self):
        units = ppc.ROOT / "build/reconstruction/units"
        paths = [units / ("eagl_skin_" + part) / "compiled.elf" for part in ("upload", "matrices")]
        if not all(path.exists() for path in paths):
            self.skipTest("Run reconstruct.py first")
        self.check_uploads([ppc.Elf32(p.read_bytes()) for p in paths])

    def test_one_and_three_influence_paths(self):
        self.check_uploads([])

    def check_uploads(self, rebuilt):
        try:
            _, target = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            self.skipTest(str(exc))
        self.addCleanup(setattr, ppc, "original", ppc.original)
        self.addCleanup(setattr, ppc, "symbols", ppc.symbols)
        palette = {k: tuple(((i + 3 * k) % 17 - 7) / 8 for i in range(16)) for k in (0, 1, 2, 3, 255)}
        transform = tuple((i - 5) / 4 for i in range(16))
        one = (weight_word(1, 2), 0., 0.)
        three = (weight_word(.25, 1), weight_word(.5, 2), weight_word(.25, 3))
        # A zero second weight selects the unscaled first matrix even with a third.
        sparse = (weight_word(.5, 255), 0., weight_word(.5, 1))
        images = [target] if rebuilt else [target, auxiliary("MOH3RDC.ELF")]
        for image in images:
            ppc.original = image
            ppc.symbols = {s["name"]: s for s in image.symbols() if s["section"]}
            entry = "SkinGeneratePosAndNormalMatrices"
            for records in ([one], [three], [one, three, sparse]):
                with self.subTest(entry=hex(ppc.symbols[entry]["address"]), records=records):
                    r = SkinRun(None)
                    for native in rebuilt:
                        [text] = [s for s in native.sections if s["name"] == ".text"]
                        r.u.mem_write(text["address"], native.contents(text))
                    for k, matrix in palette.items():
                        r.wf(PALETTE + 64 * k, *matrix)
                    for i, weights in enumerate(records):
                        r.wf(PARAMETERS + 16 * i, *weights, 128.)
                    r.wf(TRANSFORM, *transform)
                    r.rw(14, 0x10123456)
                    for k in range(14, 32):
                        r.fw(k, -k / 2)
                    r.call(entry, PARAMETERS, len(records), PALETTE, TRANSFORM)
                    self.assertEqual(b"".join(r.writes), expected_uploads(records, palette, transform))
                    self.assertEqual((r.rr(14), r.rr(1)), (0x10123456, 0x10ff0000))
                    self.assertEqual([r.fr(k) for k in range(14, 32)], [-k / 2 for k in range(14, 32)])
