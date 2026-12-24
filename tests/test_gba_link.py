"""GR8E69 GBA queue and transfer probes with stubbed operating system and link calls."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

PARAM = 0x10100000
PAD = 0x10110000
BLOCK = bytes(range(256)) * 2


def byte(r, location, value):
    r.u.mem_write(location, bytes([value]))


@unittest.skipUnless(ppc.Uc, "Install Unicorn for PowerPC probes")
class GbaLink(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def pair(self, name, probe):
        path = native(name)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + name + " first")
        expected = probe(Run())
        self.assertEqual(probe(Run(path)), expected)
        return expected

    def test_link_context(self):
        def run(r):
            r.wr(addr("VersionNumber"), 12)
            r.wr(PARAM + 92, 1)
            statuses = iter([0x28, 0x20, 0x30] + [0x38] * 8)
            words = iter([version] + list(range(8)))

            def status():
                byte(r, r.rr(4), next(statuses))
                return 0

            def read():
                r.wr(r.rr(4), next(words))
                byte(r, r.rr(5), 0x30)
                return 0

            def write():
                r.tracecall(r.rd(r.rr(4)))
                byte(r, r.rr(5), 0x30)
                return 0

            r.at("GBAGetStatus", status)
            r.at("GBARead", read)
            r.at("GBAWrite", write)
            result = r.call("GbaThreadReadContext__FP14GbaThreadParam", PARAM)
            return result, r.trace, memory(r, PARAM + 40, 32), r.rd(PARAM + 92)

        for version in (12, 0x424F524B, 123):
            result, calls, data, pending = self.pair("gba_initial", run)
            self.assertEqual(result, int(version == 123))
            self.assertEqual(pending, int(version != 12))
            self.assertEqual(calls, [] if result else [(12,), (0x60000000,)])
            self.assertEqual(data, bytes(32) if result else b"".join(i.to_bytes(4, "big") for i in range(8)))

    def test_poll(self):
        def run(r):
            base = addr("Param")
            r.u.mem_write(addr("Pos"), BLOCK)
            r.wr(base + 84, 0x40000)
            byte(r, base + 624, 1)
            r.wr(base + 628 + 84, 0x40000)
            r.wr(base + 1256 + 84, 1)
            r.wr(base + 1884 + 84, 1)
            byte(r, PAD + 24 + 10, 0xFF)
            r.wr(PAD + 36, 0x0D010000)
            trace(r, "OSSendMessage", 3, 1)
            trace(r, "PADReset", 1)
            trace(r, "GBAGetStatus", 1, 0)
            r.call("GBAComms_Loop__FP9PADStatus", PAD)
            return (r.trace, memory(r, base + 104, 512), r.rd(base + 1256 + 84),
                    memory(r, addr("InputValid") + 3, 1), r.rd(addr("InputData") + 12))

        base = addr("Param")
        self.assertEqual(self.pair("gba_poll", run), (
            [("OSSendMessage", base, 10, 1), ("OSSendMessage", base + 628, 7, 1),
             ("PADReset", 0x20000000), ("GBAGetStatus", 1)], BLOCK, 0, b"\x01", 0xD01))

    def test_open(self):
        def run(r):
            byte(r, PARAM + 43, 1)
            byte(r, addr("GbaContext") + 3, 1)
            r.wr(PARAM + 48, 9)
            r.wr(addr("GbaContext") + 8, 9)
            r.at("memcmp", lambda: int(memory(r, r.rr(3), r.rr(5)) != memory(r, r.rr(4), r.rr(5))))
            r.at("OSGetTick", lambda: 123)
            statuses = iter((0x30, 0x38))
            r.at("GBAGetStatus", lambda: byte(r, r.rr(4), next(statuses)))

            def write():
                r.tracecall("write", r.rd(r.rr(4)))
                return 0

            def read():
                r.wr(r.rr(4), reply)
                return 0

            r.at("GBAWrite", write)
            r.at("GBARead", read)
            r.call("OpenCallback__FP14GbaThreadParamPv", PARAM, 0)
            return r.trace, r.rd(PARAM + 72), memory(r, PARAM + 624, 1)

        for reply in (123, 321):
            self.assertEqual(self.pair("gba_open", run),
                             ([("write", 123)], 123 if reply == 123 else 9, bytes([reply == 123])))

    def test_worker(self):
        def run(r):
            r.wr(0x800000F8, 162000000)
            byte(r, PARAM + 624, 1)
            r.u.mem_write(PARAM + 104, BLOCK)
            queue = iter((command, 1))
            clock = iter([0, 81000000] if expired else [0] * 150)
            poll = iter([0x38] + [0x30] * 129)

            def receive():
                r.wr(r.rr(4), next(queue))
                return 1

            def time():
                r.rw(4, next(clock))
                return 0

            def state():
                byte(r, r.rr(4), next(poll))
                return 0

            def send():
                r.tracecall(r.rd(r.rr(4)))
                byte(r, r.rr(5), 0x30)
                return 0

            def read():
                r.wr(r.rr(4), 0x20000000)
                byte(r, r.rr(5), 0x30)
                return 0

            r.at("OSReceiveMessage", receive)
            r.at("OSGetTime", time)
            r.at("GBAGetStatus", state)
            r.at("GBAWrite", send)
            r.at("GBARead", read)
            r.at("SIProbe", lambda: 0x40000)
            r.call("GbaThreadMain__FPv", PARAM)
            return r.trace, r.rd(PARAM + 84), memory(r, PARAM + 619, 1), memory(r, PARAM + 622, 1)

        for command, expired in [(6, False), (10, True), (10, False)]:
            calls, device, state, sent = self.pair("gba_worker", run)
            self.assertEqual(device, 0x40000 if command == 6 else 0)
            self.assertEqual(state, bytes([expired]))
            self.assertEqual(sent, bytes([command == 10 and not expired]))
            expected = [(0x10000000,)] + [(int.from_bytes(BLOCK[i:i + 4], "big"),) for i in range(0, 512, 4)]
            self.assertEqual(calls, expected if command == 10 and not expired else [])

    def test_worker_retry_deadline(self):
        def run(r):
            r.wr(0x800000F8, bus_clock)
            byte(r, PARAM + 616, 2)
            queue = iter((command, 1))
            start = 0xFFFFFFF0
            times = iter((start, start, start + deadline + late))
            replies = iter((0, 1) if command == 3 else (128, 0x40000))

            def receive():
                r.wr(r.rr(4), next(queue))
                return 1

            def time():
                tick = next(times)
                r.rw(4, tick & 0xFFFFFFFF)
                return tick >> 32

            def device():
                r.tracecall("device", r.rr(3))
                return next(replies)

            r.at("OSReceiveMessage", receive)
            r.at("OSGetTime", time)
            r.at("GBAReset" if command == 3 else "SIProbe", device)
            r.at("GbaThreadSleep__Fx", lambda: r.tracecall("sleep", r.rr(3), r.rr(4)))
            r.call("GbaThreadMain__FPv", PARAM)
            return r.trace, memory(r, PARAM + 619, 1)

        for command, milliseconds, timeout_state in ((3, 500, 3), (6, 1000, 1)):
            for bus_clock in (162000000, 120003999):
                ticks = bus_clock // 4000
                deadline = milliseconds * ticks
                for late in (0, 1):
                    with self.subTest(command=command, clock=bus_clock, late=late):
                        expected = [("device", 2), ("sleep", 0, 15 * ticks)]
                        if not late:
                            expected.append(("device", 2))
                        self.assertEqual(self.pair("gba_worker", run),
                                         (expected, bytes([timeout_state if late else 0])))

    def test_packet(self):
        def run(r):
            r.wr(addr("gPacketCounter"), 15)
            r.wr(addr("gCurrentMapNumber"), 10)
            objects = addr("GameObjects")
            r.wr(objects, 13, -20, 33, 5)
            r.wr(objects + 16, 1, 0x10123, -1, 7)
            r.wr(objects + 63 * 16, 0, 8, 16, 0)
            r.call("CreateCommsDataFromObjectList__FPUl", PARAM)
            return memory(r, PARAM, 512), r.rd(addr("gPacketCounter"))

        payload, counter = self.pair("gba_object_list", run)
        self.assertEqual(counter, 79)
        self.assertEqual(payload[:4], bytes.fromhex("4dffecfa"))
        self.assertEqual(payload[8:12], bytes.fromhex("4101230a"))
        self.assertEqual(payload[-8:-4], bytes.fromhex("400008ea"))
        for i in range(64):
            a = int.from_bytes(payload[8 * i:8 * i + 4], "big")
            b = int.from_bytes(payload[8 * i + 4:8 * i + 8], "big")
            check = sum(a >> k for k in range(32)) + sum(b >> k for k in range(8, 32))
            self.assertEqual(b & 15, check & 15)

    def test_map(self):
        def run(r):
            player, nodes, vt, profile = 0x10120000, 0x10130000, 0x10140000, 0x10150000
            r.wr(0x802C18A0, 1)  # GBALink.cpp's file-local g_bInitialized.
            r.wr(addr("g_GameSettings"), profile)
            r.wr(profile + 0x31664, 0x01030000)
            r.wr(addr("g_scene") + 92, 1)
            r.wr(player, vt)
            r.at("GetPlayer__C6CScenei", lambda: player)
            r.at("GetNodesBegin__C6CScene", lambda: r.wr(r.rr(3), nodes))
            r.at("GetNodesEnd__C6CScene", lambda: r.wr(r.rr(3), 0))
            for i in range(70):
                node = nodes + i * 64
                r.wr(node, vt)
                r.wr(node + 28, node + 64 if i != 69 else 0)
            r.slot(vt, 168, lambda: r.wf(r.rr(4), *positions.get(r.rr(3), (1, -2)), 0))
            r.slot(vt, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.slot(vt, 352, lambda: r.rr(3) if r.rr(3) != nodes else 0)
            r.slot(vt, 288, lambda: PARAM)
            r.wr(PARAM + 0x2F0, 6)
            r.slot(vt, 512, lambda: PARAM)
            byte(r, PARAM + 0x598, 1)
            positions = {player: (0, 0), nodes: (-160, 240), nodes + 64: (0, 241),
                         nodes + 128: (-161, 0), nodes + 192: (160, -240)}
            r.at("mapDirection__FRC8CVector3", lambda: 2)
            r.at("CreateCommsDataFromObjectList__FPUl", lambda: r.tracecall("packet", r.rr(3)))
            trace(r, "PADRead", 1)
            trace(r, "GBAComms_Loop__FP9PADStatus", 1)
            r.call("Update__7GBALinkv")
            base = addr("GameObjects")
            return r.rd(addr("gCurrentMapNumber")), memory(r, base, 64 * 16), r.trace

        level, objects, calls = self.pair("gba_link_update", run)
        self.assertEqual(level, 2)
        self.assertEqual(calls, [("packet", addr("Pos")), ("PADRead", 0x802EE6D4),
                                 ("GBAComms_Loop__FP9PADStatus", 0x802EE6D4)])
        def entry(index):
            return tuple(int.from_bytes(objects[i:i + 4], "big", signed=True)
                         for i in range(index * 16, index * 16 + 16, 4))

        self.assertEqual(entry(0), (1, 0, 0, 2))
        self.assertEqual(entry(1), (6, -1280, 1920, 2))
        self.assertEqual(entry(2), (12, 1280, -1920, 2))
        self.assertEqual(entry(63), (12, 8, -16, 2))
