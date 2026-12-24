"""Compare isolated Rising Sun runtime paths with their recompiled PPC.

Requires the pinned original and optional Unicorn. Callbacks here model just
enough of the other functions to check state, parameters and dispatch order.
"""

import json
import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc

ROOT = Path(__file__).resolve().parents[1]
UNITS = ROOT / "build/reconstruction/units"
SDA = int(
    json.loads((ROOT / "config/GR8E69/baseline.json").read_text())["sda_base"], 16
)


def addr(name):
    return ppc.symbols[name]["address"]


def record(r, name, argc, result=0):
    def stub():
        r.tracecall(name, *(r.rr(i + 3) for i in range(argc)))
        return result

    r.at(name, stub)


def read_start(r, case):
    alignment, offset, length = case
    request = addr("gCurRead")
    record(r, "QEndOp__Fv", 0)
    record(r, "DVDReadAsyncPrio", 6, 1)
    r.u.mem_write(request, b"\xa5" * 96)
    result = r.call(
        "StartNonAlignedAyncRead__FP11DVDFileInfoPvll",
        0x10012000,
        0x10020000 + alignment,
        offset,
        length,
    )
    return result, r.trace, bytes(r.u.mem_read(request, 96))


def restart(r, case):
    kind, read, start, write, marker, op = case
    header, request, buffer, data = 0x10010000, 0x10011000, 0x10012000, 0x10013000
    r.wr(header + 56, buffer, buffer, buffer + 512)
    r.wr(header + 92, buffer + read, buffer + start, buffer + write, request, request)
    r.wr(header + 376, 12, 5, 0, 0, 64)
    r.wr(request + 16, kind)
    r.wr(request + 276, data, 100)
    r.u.mem_write(data, b"X" * 100)
    r.u.mem_write(buffer, b"Y" * 512)
    if marker:
        r.u.mem_write(buffer + read, struct.pack("<ii", marker, 8))
    record(r, "MUTEX_lock", 1)
    record(r, "MUTEX_unlock", 1)
    record(r, "readcallback__FiiPv", 3)
    record(r, "FILESYS_read", 6, op)
    record(r, "FILESYS_callbackop", 2)

    def copy():
        dest, src, length = r.rr(3), r.rr(4), r.rr(5)
        r.tracecall("copy", dest, src, length)
        r.u.mem_write(dest, bytes(r.u.mem_read(src, length)))

    r.at("MEM_copy", copy)
    r.call("restartstream__FP15STREAMHEADERtagi", header, 23)
    return (
        r.trace,
        r.rd(request + 276),
        bytes(r.u.mem_read(header, 396)),
        bytes(r.u.mem_read(buffer, 512)),
    )


def allocation(r, case):
    flags, size, align, offset, capacity, retry, hooks = case
    cls, block, prev, following = 0x10010000, 0x10011000, 0x10012000, 0x10013000
    r.rw(13, SDA)
    r.wr(addr("mb_default"), 1)
    r.wr(addr("memclass") + 4, cls)
    r.wr(cls + 40, 8, 32, 7, 0, 1)
    r.wr(block + 4, capacity, following, prev)
    r.wr(prev + 8, block)
    r.wr(following + 12, block)
    record(r, "MUTEX_lock", 1)
    record(r, "MUTEX_unlock", 1)
    record(r, "MEM_tailsize__FPCci", 2, 4)
    record(r, "FREE_remove__FP8MEMBLOCK", 1)
    record(r, "FREE_add__FP8MEMCLASSP8MEMBLOCK", 2)
    record(r, "MEM_initblock__FP8MEMBLOCKPCciiiT0T0", 7)
    blocks = iter([0, block] if retry else [block if capacity else 0])

    def find(strategy):
        r.tracecall(strategy, r.rr(3), r.rr(4), r.rr(5))
        return next(blocks)

    r.at("FREE_find__FP8MEMCLASSii", lambda: find("first"))
    r.at("FREE_findlargest__FP8MEMCLASSii", lambda: find("largest"))
    if retry:
        r.wr(addr("MEM_allocfailcallback"), 0x80001000)

        def failed():
            r.tracecall("retry", r.rr(3), r.rr(4), r.rr(5))
            return 1

        r.hooks[0x80001000] = failed

    for index, label in enumerate(("pre", "post")):
        if label in hooks:
            hook = 0x80001004 + index * 4
            r.wr(cls + 92 + index * 4, hook)
            r.hooks[hook] = lambda label=label: r.tracecall(
                label, bytes(r.u.mem_read(r.rr(3), 24))
            )

    r.u.mem_write(0x10014000, b"player\0")
    result = r.call(
        "MEM_allocaligna__FPCciiiib", 0x10014000, size, align, offset, flags, 1
    )
    return (
        result,
        r.trace,
        r.rd(prev + 8),
        r.rd(following + 12),
        bytes(r.u.mem_read(block, capacity)),
    )


def path_state(r):
    state, map_data = addr("pfstates"), 0x10020000
    r.wr(addr("pfactive"), 0)
    r.wr(addr("pfstate"), 0)
    r.u.mem_write(addr("inited"), b"\1")
    r.wr(state + 24, 0x11000000, map_data)

    def select():
        r.tracecall("select", r.rr(3))
        r.wr(addr("pfstate"), state)
        r.wr(addr("pfactive"), 0x11000000)
        return 0x11000000

    r.at("PATHI_switchproject", select)
    r.at("PATHI_switchvoice", select)
    return state, map_data


def music_event(r, case):
    flags, kind, volume, leader, priority, count = case
    state, map_data = path_state(r)
    table, cells = 0x10021000, 0x10022000
    r.wr(state, leader)
    r.wr(state + 40, table, cells)
    r.u.mem_write(map_data + 14, bytes([3, 2]))
    r.wr(state + 444, 0x10023000, 0x10024000)
    r.u.mem_write(table + 3, bytes([1]))
    r.u.mem_write(cells + 4, bytes([volume, kind]))
    for i in range(count):
        event = state + 60 + i * 24
        r.u.mem_write(event, struct.pack(">hbb", i + 2, priority, 1))
        r.wr(event + 20, 0xFF)
    record(r, "PATHI_getmastertrack", 0)
    record(r, "PATHI_eventrestore", 1)
    record(r, "PATH_stop", 1)
    record(r, "PATH_pause", 2)
    result = r.call("PATH_event", 0x11000001, 1, flags)
    return (
        result,
        r.trace,
        bytes(r.u.mem_read(state + 60, 16 * 24)),
        r.rd(addr("pfactive")),
        r.rd(addr("pfstate")),
    )


def track(r, case):
    name, latency, count, voices, output = case
    state, _ = path_state(r)
    namep, buffer, bank_data = 0x10024000, 0x10025000, 0x10026000
    r.u.mem_write(namep, name.encode() + b"\0")
    r.u.mem_write(buffer, b"\xa5" * 1024)
    r.u.mem_write(addr("volscale"), b"\x64")
    r.u.mem_write(state + 20, b"\x2a")

    def copy():
        dest = r.rr(3)
        r.u.mem_write(dest, r.text(r.rr(4)).encode() + b"\0")
        return dest

    def format_name():
        text = r.text(r.rr(4)) % (r.rr(5), r.text(r.rr(6)))
        r.u.mem_write(r.rr(3), text.encode() + b"\0")
        return len(text)

    r.at("strcpy", copy)
    r.at("strlen", lambda: len(r.text(r.rr(3))))
    r.at("sprintf", format_name)
    record(r, "PATHI_numtracks", 1, voices)
    record(r, "PATHX_initservice", 3)
    record(r, "PATHX_createtrack", 8, output)
    # PPC parameters nine and ten live just above the caller's frame.
    r.wr(0x10FF0008, 1024, bank_data)
    result = r.call(
        "PATH_createtrackfrombuf", 0x11000000, 3, namep, latency, 0, count, 500, buffer
    )
    return result, r.trace, bytes(r.u.mem_read(buffer, 1024)), r.rd(state + 444 + 3 * 4)


def addmap(r, case):
    version, existing = case
    state, map_data = path_state(r)
    r.wr(state + 24, 0, 0)
    for i in range(1, 1 + existing):
        r.wr(state + 540 * i + 28, map_data)
    r.wr(map_data, 0x50464478, version)
    # Two columns, three beats, one event, two transitions, one route, one node.
    r.u.mem_write(map_data + 12, bytes([1, 2, 3, 1, 2, 1, 0, 1]))
    r.u.mem_write(map_data + 36, struct.pack(">h", 10))
    r.u.mem_write(map_data + 40 + 11, b"\1")
    r.wr(map_data + 40 + 16 + 8 + 8 + 4, 32)
    result = r.call("PATH_addmapfile", map_data)
    return (
        result,
        r.trace,
        bytes(r.u.mem_read(state, 540)),
        r.rd(addr("pfstate")),
        r.rd(addr("pfactive")),
    )


class RuntimeComparisons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires original GR8E69 and optional Unicorn")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def cases(self, unit, body, cases):
        candidate = ppc.built_unit(unit)
        if not (candidate / "compiled.elf").exists():
            candidate = UNITS / unit
        if not (candidate / "compiled.elf").exists():
            self.skipTest("Run reconstruct.py and comparisons.py first")
        for case in cases:
            with self.subTest(case=case):
                ppc.compare(candidate, case, body)

    def test_read_start(self):
        self.cases(
            "ea_filedev_read_start",
            read_start,
            [
                (0, 0, 0),
                (0, 13, 19),
                (0, 17, 31),
                (3, 5, 64),
                (0, 32, 32),
                (0, 32, 90),
                (1, 0, 97),
                (1, 0, 0x4100),
            ],
        )

    def test_restart(self):
        self.cases(
            "ea_stream_restart",
            restart,
            [
                (0, 0, 0, 64, 0, 7),
                (0, 0, 8, 64, -2, 0),
                (1, 0, 0, 64, 0, 0),
                (1, 120, 64, 96, 0, 0),
                (0, 40, 400, 440, 0, 0),
                (0, 180, 400, 440, 0, 3),
                (1, 400, 400, 440, 0, 0),
            ],
        )

    def test_allocation(self):
        self.cases(
            "ea_memalloc_align",
            allocation,
            [
                (2, 8, 0, 0, 0, False, ""),
                (0, -1, 0, 0, 0, False, "prepost"),
                (1, 16, 0, 0, 0, False, "post"),
                (1, 8, 0, 0, 56, False, "prepost"),
                (0x101, 16, 32, 4, 96, False, ""),
                (0x301, 5, 16, 4, 320, True, "prepost"),
                (0x401, 1, 0, 0, 320, False, "post"),
            ],
        )

    def test_post_only_allocator_retry(self):
        candidate = ppc.built_unit("ea_memalloc_align")
        if not (candidate / "compiled.elf").exists():
            self.skipTest("Run reconstruct.py first")
        case = (1, 16, 32, 4, 96, True, "post")
        result, trace, *_ = ppc.compare(candidate, case, allocation)
        self.assertNotEqual(result, 0)
        self.assertEqual((result + 4) % 32, 0)
        self.assertEqual([e[1] for e in trace if e[0] == "retry"], [0])
        self.assertEqual([e[1] for e in trace if e[0].startswith("MEM_tailsize")], [0, 0])
        self.assertEqual([e[2] for e in trace if e[0].startswith("MEM_initblock")], [0])
        self.assertEqual([e[1] for e in trace if e[0] == "post"],
                         [struct.pack(">6I", 0, 16, 32, 4, 1, result)])

    def test_music_event(self):
        self.cases(
            "sound_path_event",
            music_event,
            [
                (-1, 0, 0, 0, 0, 0),
                (2, 0, 0, 0, 0, 0),
                (2, 0, 0, 0, 3, 3),
                (0, 0, 255, -1, 1, 16),
                (0, 0xC1, 255, 0, 0, 0),
                (0x20, 0, 255, 0, 0, 0),
                (0x40, 1, 127, 0, 1, 4),
            ],
        )

    def test_track(self):
        self.cases(
            "sound_path_frombuf",
            track,
            [
                ("Music/BATTLE1.mus", 49, 3, 1, 4),
                ("Music:abc", 50, 1, 2, -7),
                ("AbcDefGhijk", 0, 0, 1, 5),
                ("Audio\\t2", 99, 4, 2, 0),
            ],
        )

    def test_addmap(self):
        self.cases(
            "sound_path_addmap",
            addmap,
            [
                (0x03020000, 0),
                (0x030200AA, 2),
                (0x03040000, 0),
            ],
        )


if __name__ == "__main__":
    unittest.main()
