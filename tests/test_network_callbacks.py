"""Isolated GR8E69 network callback checks with synthetic memory and EXI stubs."""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
BUFFER = 0x10040000


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class NetworkCallbacks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        cls.symbols = list(ppc.original.symbols())
        ppc.symbols = {s["name"]: s for s in cls.symbols if s["section"]}

    def runs(self, unit, source):
        native = UNITS / unit
        if not (native / "compiled.elf").is_file():
            self.skipTest("Build the network units first")
        local = {}
        owner = None
        for symbol in self.symbols:
            if symbol["type"] == 4:
                owner = symbol["name"]
            elif owner == source and symbol["section"] and not symbol["binding"]:
                local[symbol["name"]] = symbol
        for variant in (None, native):
            with self.subTest(unit=unit, native=variant is not None):
                r = Run(variant)
                if variant is None:
                    r.entries.update(local)
                r.rw(13, ppc.symbols["_SDA_BASE_"]["address"])
                r.rw(2, ppc.symbols["_SDA2_BASE_"]["address"])
                yield r, {k: v["address"] for k, v in local.items()}

    def test_reset_waits_for_pending_datagrams(self):
        for r, addr in self.runs("IPEtherReset", "IPEther.c"):
            r.at("UDPOnReset", lambda: 1)
            r.at("TCPOnReset", lambda: 1)
            for sending, queued, expected in ((BUFFER, 0, 0), (0, BUFFER, 0), (0, 0, 1)):
                r.wr(addr["Sending"], sending)
                r.wr(addr["SendQueue"], queued)
                self.assertEqual(r.call("OnReset", 0), expected)
                self.assertEqual(r.rd(addr["Reset"]), 1)
            r.at("UDPOnReset", lambda: 0)
            self.assertEqual(r.call("OnReset", 0), 0)
            self.assertEqual(r.call("OnReset", 1), 1)

    def test_send_uses_aligned_dma_and_trailing_bytes(self):
        for r, addr in self.runs("ETHPackets", "eth.c"):
            dma = []
            r.at("EXILock", lambda: 1)
            r.at("DCStoreRange", lambda: None)
            for call in ("EXISelect", "EXIImm", "EXISync"):
                r.at(call, lambda: 1)
            r.at("EXIDma", lambda: dma.append((r.rr(4), r.rr(5), r.rr(6), r.rr(7))))
            for length, rounded, rest in ((32, 32, 28), (64, 64, 0), (111, 96, 15)):
                r.call("ETHSendAsync", BUFFER, length, 0)
                self.assertEqual(dma[-1], (BUFFER, rounded, 1, addr["sendsub1"]))
                self.assertEqual(r.rd(addr["__sendimmlen"]), rest)
                self.assertEqual(r.rd(addr["__sendbusy"]), 1)

    def test_receive_descriptor_and_ring_wrap(self):
        for r, addr in self.runs("ETHPackets", "eth.c"):
            def read_register():
                target = r.rr(4)
                if r.rr(6) == 0:
                    r.u.mem_write(target, next(reads))
                else:
                    writes.append(bytes(r.u.mem_read(target, r.rr(5))))
                return 1

            def receive():
                deliveries.append((r.rr(3), r.rr(4), r.rr(5)))
                return destination

            for call in ("EXISelect", "EXIImm", "EXISync", "EXIDeselect"):
                r.at(call, lambda: 1)
            r.at("EXIImmEx", read_register)
            r.at("EXIUnlock", lambda: writes.append("unlock"))
            r.at("EXIDma", lambda: dma.append((r.rr(4), r.rr(5), r.rr(6), r.rr(7))))
            r.wr(addr["recvcallback0"], r.callback(0x10003000, receive))
            r.wr(addr["protoarray"], BUFFER)
            r.wr(addr["protonum"], 2)
            r.wr(BUFFER, 0x08000806)

            for length, protocol, destination in (
                (252, 0x0800, BUFFER + 0x40),
                (317, 0x0806, BUFFER + 0x40),
                (101, 0x0806, 0),
                (101, 0x0801, BUFFER + 0x40),
            ):
                deliveries, dma, writes = [], [], []
                # Device descriptors pack the high four bits of next into
                # the same byte as the low four bits of the length.
                next_page = 0x103
                descriptor = bytes([3, ((length & 15) << 4) | 1, length >> 4, 0x42])
                reads = iter((descriptor, protocol.to_bytes(2, "big"), next_page.to_bytes(2, "little")))
                r.wr(addr["rwp"], (next_page << 16) | 0x0F)
                r.call("recvsub1")
                expected = [] if protocol == 0x0801 else [(protocol, length, 0x42)]
                self.assertEqual(deliveries, expected)
                self.assertEqual(r.rd(addr["d2"]), (next_page << 16) | length)
                if expected and destination:
                    self.assertEqual((r.rd(addr["recvlen0"]), r.rd(addr["recvlen1"])), (252, length - 252))
                    callback = "readbuffersub" if length > 252 else "readbuffer1"
                    self.assertEqual(dma, [(addr["tmppool0"], 256, 0, addr[callback])])
                    self.assertEqual(writes, [])
                else:
                    self.assertEqual(dma, [])
                    self.assertEqual((r.rd(addr["recvlen0"]), r.rd(addr["recvlen1"])), (0, 0))
                    self.assertEqual(writes, [b"\x03\x01", b"\x02", "unlock"])

    def test_option_output_layout(self):
        for r, _ in self.runs("DHCPDump", "IPDhcp.c"):
            def copy():
                r.u.mem_write(r.rr(3), bytes(r.u.mem_read(r.rr(4), r.rr(5))))
                return r.rr(3)

            def fill():
                r.u.mem_write(r.rr(3), bytes([r.rr(4) & 255]) * r.rr(5))
                return r.rr(3)

            r.at("memmove", copy)
            r.at("memcpy", copy)
            r.at("memset", fill)
            header = BUFFER + 0x104
            info = BUFFER + 0x3CC
            r.wr(header + 16, 0xC0000201)
            options = bytes([99, 130, 83, 99, 53, 1, 2, 1, 4, 255, 255, 255, 0,
                             15, 7]) + b"example" + bytes([255])
            r.u.mem_write(header + 236, options)
            r.wr(BUFFER + 200, 236 + len(options))
            self.assertEqual(r.call("ProcessOptions", BUFFER), 1)
            self.assertEqual(r.rd(info - 4), 2)
            self.assertEqual(r.rd(info), 0xC0000201)
            self.assertEqual(r.rd(info + 4), 0xFFFFFF00)
            self.assertEqual(r.text(info + 20), "example")
