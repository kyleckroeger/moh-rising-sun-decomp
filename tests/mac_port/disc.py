"""Read-only GR8E69 campaign inputs for the Mac port tests (AI-assisted).

Only the supplied image and the pinned local executable are used. See
docs/research/ps2/bpd-format.md for earlier layout work. Offsets below are
checked on GameCube data and against the original area import in pathing.py.
"""

import struct
from pathlib import Path


def u32(buf, offset):
    return struct.unpack_from("<I", buf, offset)[0]


def string_at(buf, offset):
    return buf[offset : buf.index(b"\0", offset)].decode("ascii")


class Image:
    """Random access to raw/NKit ISO or the sparse 2 MiB block CISO used here."""

    def __init__(self, path):
        self.path = Path(path)
        self.size = self.path.stat().st_size
        self.blocks = None
        with self.path.open("rb") as stream:
            header = stream.read(32768)
        if header[:4] != b"CISO":
            return
        if len(header) != 32768 or u32(header, 4) != 2**21 or not set(header[8:]) <= {0, 1}:
            raise ValueError("Expected a GameCube CISO with a binary 2 MiB block map")
        self.block_size = u32(header, 4)
        self.blocks = {}
        offset = len(header)
        for index, present in enumerate(header[8:]):
            if present:
                self.blocks[index] = offset
                offset += self.block_size
        if offset > self.size:
            raise ValueError("Truncated CISO data")
        self.size = len(header[8:]) * self.block_size

    def read(self, offset, size):
        if offset < 0 or size < 0 or offset + size > self.size:
            raise ValueError("Read outside image")
        buf = bytearray()
        with self.path.open("rb") as stream:
            while size:
                if self.blocks is None:
                    physical, count = offset, size
                else:
                    index, within = divmod(offset, self.block_size)
                    count = min(self.block_size - within, size)
                    physical = self.blocks[index] + within if index in self.blocks else None
                if physical is None:
                    buf.extend(bytes(count))
                else:
                    stream.seek(physical)
                    chunk = stream.read(count)
                    if len(chunk) != count:
                        raise ValueError("Short read from game image")
                    buf.extend(chunk)
                offset += count
                size -= count
        return bytes(buf)


class Disc:
    """Verify the revision and ELF before reading a mission's level.viv."""

    def __init__(self, path, number, original):
        if not __debug__:
            raise RuntimeError("Run without -O so the behavioral assertions execute")
        self.number = number
        self.image = Image(path)
        header = self.image.read(0, 0x440)
        if header[:8] != b"GR8E69" + bytes((number - 1, 0)) or header[28:32] != bytes.fromhex(
            "c2339f3d"
        ):
            raise ValueError(f"Expected GR8E69 US Disc {number} revision 0")
        start, size = struct.unpack_from(">II", header, 0x424)
        if not 12 <= size <= 16 * 1024 * 1024:
            raise ValueError("Invalid filesystem table size")
        fst = self.image.read(start, size)
        count = struct.unpack_from(">I", fst, 8)[0]
        assert 0 < count * 12 <= size
        self.files = {}
        stack = [("", count)]
        for i in range(1, count):
            while i >= stack[-1][1]:
                stack.pop()
            word, a, b = struct.unpack_from(">III", fst, i * 12)
            name = stack[-1][0] + string_at(fst, count * 12 + (word & 0xFFFFFF))
            if word >> 24:
                assert i < b <= stack[-1][1]
                stack.append((name + "/", b))
            else:
                assert name not in self.files
                self.files[name] = (a, b)
        entry = self.files.get("MOH3RDVD.ELF")
        if not entry or entry[1] != len(original) or self.image.read(*entry) != original:
            raise ValueError(f"Disc {number} executable differs from the pinned target")

    def level(self, n, want):
        offset, size = self.files[f"DATA/1/1_{n}/level.viv"]
        assert 6 <= size <= 32 * 1024 * 1024
        buf = self.image.read(offset, size)
        assert buf[:2] == b"\xc0\xfb"
        i = 6
        out = {}
        for _ in range(int.from_bytes(buf[4:6], "big")):
            start, length = (int.from_bytes(buf[j : j + 3], "big") for j in (i, i + 3))
            name = string_at(buf, i + 6)
            assert start + length <= len(buf)
            if want(name):
                assert name not in out
                out[name] = buf[start : start + length]
            i += 7 + len(name)
        return out


def script_words(buf, index, count):
    """Read the first code block of a local CBS file, indexed in 32-bit words."""
    assert buf.startswith(b"BSSCRIPTFILETAG") and u32(buf, 100) >= 1
    assert index + count <= u32(buf, 104)
    return struct.unpack_from(f"<{count}I", buf, 108 + index * 4)


def builtin(slot):
    return (slot << 16) | 0x1A


class Layout:
    def __init__(self, disc, n):
        self.disc = disc
        self.n = n
        b = self.b = disc.level(n, lambda s: s.endswith(".bpd"))[f"1_{n}_P.bpd"]

        def w(p):
            return u32(b, p)

        assert w(0) == 13
        ss = w(84)
        self.strings = names = [string_at(b, ss + w(ss + i * 4 + 4)) for i in range(w(80))]
        assert names[0] == "STRING TABLE START"
        # Variable-length class formats, then placed objects with 12 transform floats.
        self.classes = {}
        c = w(64)
        for i in range(w(68)):
            k0, size, parent, ct = struct.unpack_from("<4I", b, c)
            fields = {w(p): (w(p + 4), w(p + 8)) for p in range(c + 16, c + 16 + 12 * ct, 12)}
            self.classes[k0] = parent, fields
            c += 16 + 12 * ct
        assert c == ss
        self.objects = []
        o = w(72)
        for i in range(w(76)):
            a, k0, size = struct.unpack_from("<III", b, o)
            assert size >= 60 and k0 in self.classes
            self.objects.append((names[a], names[k0], o, struct.unpack_from("<3f", b, o + 48)))
            o += size
        assert o == w(64)
        # Area graph and per-network partition planes.
        self.points = [struct.unpack_from("<fff", b, w(96) + i * 12) for i in range(w(100))]
        self.nodes = []
        for i in range(w(92)):
            ix, p, q, f, net, vert, links = struct.unpack_from("<I4BII", b, w(88) + i * 16)
            verts = struct.unpack_from("<%dH" % (p + q), b, vert)
            edges = [struct.unpack_from("<HBB", b, links + j * 4) for j in range(q)]
            self.nodes.append((net, verts, edges, f))
        self.trees = {}
        for i in range(w(108)):
            ofs, size, net = struct.unpack_from("<IIB", b, w(104) + 12 * i)
            self.trees[net] = [struct.unpack_from("<4fii", b, ofs + 24 * j) for j in range(size)]

    def fields(self, o):
        k = u32(self.b, o + 4)
        seen = set()
        while k:
            assert k not in seen
            seen.add(k)
            k, f = self.classes[k]
            for key, (ty, offset) in f.items():
                assert 64 + offset <= u32(self.b, o + 8)
                yield key, ty, offset, u32(self.b, o + 60 + offset)

    def center(self, i):
        v = self.nodes[i][1]
        return tuple(sum(x) / len(v) for x in zip(*(self.points[k] for k in v)))
