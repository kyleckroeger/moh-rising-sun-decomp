"""Isolated music-track checks. The device, queue, beat and node calls are stubbed."""

import itertools
import struct
import unittest

import test_explosion_grenade as ppc

EXACT = ppc.ROOT / "build/reconstruction/units/sound_path_start"
SORT = ppc.BASE / "compare_sound_path_sort"
STATE, TRACK, MAP, INDEX = 0x10010000, 0x10012000, 0x10014000, 0x10016000


def addr(name):
    return ppc.symbols[name]["address"]


def prepare(run, case):
    def write(p, fmt, *values):
        run.u.mem_write(p, struct.pack(">" + fmt, *values))

    def ready():
        run.tracecall("ready", run.rr(3))
        return int(case != "busy")

    def node():
        run.tracecall("cell", run.rr(3), run.rr(4), bytes(run.u.mem_read(run.rr(5), 4)))
        flags = 0x80 if case in ("rollback", "hold") else 12
        mode = {"volume": 0, "reset": 5}.get(case, 1)
        write(run.rr(5), "BBh", flags, mode, 3)
        return -1 if case in ("stop", "wait") else 3

    def enter():
        run.tracecall("enter", run.rr(3), run.rr(4), run.rr(5))
        return 3

    def beat():
        run.tracecall("beat", run.rr(3), run.rr(4), run.rr(5), run.rr(6))
        if case == "delay":
            run.wr(run.rr(5), 27)
        return 2

    def queue():
        run.tracecall("queue", run.rr(3), run.rr(4))
        return -1 if case in ("rollback", "reject") else 0

    run.at("PATHX_readyfornewrequest", ready)
    run.at("PATHI_eventnode", node)
    run.at("PATHI_enternode", enter)
    run.at("PATHI_choosebeat", beat)
    run.at("PATHI_queuenode", queue)
    run.at("PATHX_stop", lambda: run.tracecall("stop", run.rr(3)))
    run.wr(addr("milliseconds"), 500)
    run.wr(addr("pfstate"), STATE)
    run.wr(STATE, 2 if case == "leader" else 1)
    run.wr(STATE + 444 + 4 * 2, TRACK)
    run.wr(STATE + 28, MAP, INDEX)
    write(INDEX + 6, "h", 5)
    write(STATE + 60, "hBBB", -4 if case == "direct" else 17, 1, case == "stop", case == "hold")
    run.wr(STATE + 72, 29, 51, 1)
    write(TRACK, "Bb", 2, -3)
    write(TRACK + 10, "H", 49 if case == "leader" else 50)
    run.wr(TRACK + 16, MAP + 200)
    write(TRACK + 20, "BBh", 31, 3, 9)
    run.wr(TRACK + 48, 78, 40)
    run.u.mem_write(TRACK + 56, bytes(range(164)))


def event(run, case):
    prepare(run, case)
    saved = bytes(run.u.mem_read(TRACK, 220))
    value = run.call("PATHI_eventstart", 2)
    return (value, run.trace, saved, bytes(run.u.mem_read(TRACK, 220)),
            bytes(run.u.mem_read(STATE, 540)))


class MusicEvents(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ppc.ROOT / "orig/GR8E69/MOH3RDVD.ELF").is_file():
            raise unittest.SkipTest("Requires Unicorn and the pinned original")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def test_event_start(self):
        if not (EXACT / "compiled.elf").is_file():
            self.skipTest("Run reconstruct.py first")
        for case in ("direct", "busy", "leader", "queue", "delay", "rollback", "reject",
                     "volume", "reset", "hold", "stop", "wait"):
            with self.subTest(case=case):
                expected = event(ppc.Run(), case)
                self.assertEqual(expected, event(ppc.Run(EXACT), case))
                value, trace, saved, track, state = expected
                self.assertEqual(saved == track, case in ("busy", "rollback", "hold", "wait"))
                deadline, last, pending = struct.unpack_from(">III", state, 72)
                self.assertEqual(pending, 1 if case in ("busy", "wait") else 5)
                self.assertEqual(deadline, 51 if case == "wait" else 29)
                self.assertEqual(last, 527 if case == "delay" else 51)
                self.assertEqual(value, 3 if case in ("direct", "leader", "queue", "delay", "reset")
                                 else 0xffffffff)
                names = [x[0] for x in trace]
                self.assertEqual("queue" in names, case in ("direct", "leader", "queue", "rollback", "reject", "reset"))
                self.assertEqual("stop" in names, case == "stop")

    def test_project_sort(self):
        if not (SORT / "compiled.elf").is_file():
            self.skipTest("Run comparisons.py first")
        address = addr("pfstates")

        def sort(run, records):
            run.u.mem_write(address, b"".join(records))
            run.call("PATHI_sortprojects")
            return bytes(run.u.mem_read(address, 4 * 540))

        permutations = list(itertools.permutations((-1, 0x100, -0x80000000, 1)))
        for ids in permutations + [(1, 1, -1, 0), (9, 9, 9, 9)]:
            with self.subTest(ids=ids):
                records = [bytes([i]) * 24 + struct.pack(">i", value) + bytes([64+i]) * 512
                           for i, value in enumerate(ids)]
                expected = sort(ppc.Run(), records)
                self.assertEqual(expected, sort(ppc.Run(SORT), records))
                rows = [expected[i:i+540] for i in range(0, len(expected), 540)]
                self.assertCountEqual(rows, records)
                self.assertEqual([struct.unpack_from(">i", row, 24)[0] for row in rows], sorted(ids))
