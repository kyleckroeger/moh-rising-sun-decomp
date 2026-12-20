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
