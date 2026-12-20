"""Isolated PowerPC checks for sound bank loading, streams and the mixer."""

import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

UNITS = Path(__file__).resolve().parents[1] / "build/reconstruction/units"
BUFFER = 0x10020000


def addr(symbol):
    return ppc.symbols[symbol]["address"]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class EAAudioService(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        native = UNITS / unit
        if not (native / "compiled.elf").is_file():
            self.skipTest("Build the EA sound units first")
        for variant in (None, native):
            with self.subTest(unit=unit, native=variant is not None):
                yield Run(variant)

    def test_priority_ring(self):
        for r in self.runs("sound_sbasyncp"):
            calls = []
            r.at("SNDSYS_entercritical", lambda: calls.append("enter"))
            r.at("SNDSYS_leavecritical", lambda: calls.append("leave"))
            r.at("FILESYS_priorityop", lambda: calls.append((r.rr(3), r.rr(4))))
            r.wr(addr("sndbas"), BUFFER, 3)
            r.wr(BUFFER + 16, 10, 11)
            r.wr(BUFFER + 68, 2 << 16)
            for index, state in enumerate((1, 2, 1, 1)):
                r.wr(BUFFER + 76 + 16 * index, 20 + index, 0, 0, state << 24)
            for priority, order in ((5, [10, 23, 20, 22, 11]), (1, [11, 22, 20, 23, 10])):
                calls.clear()
                r.call("SNDBANK_asyncpriority", priority)
                self.assertEqual(calls, ["enter", *((op, priority) for op in order), "leave"])
                self.assertEqual(r.rd(addr("sndbas") + 4), priority)

    def test_resolve_patches(self):
        for r in self.runs("sound_sbasync_finish"):
            header, slots, samples = BUFFER + 256, BUFFER + 512, BUFFER + 1024
            r.wr(addr("sndbas"), BUFFER)
            r.wr(addr("sndgs") + 500, slots)
            r.wr(BUFFER + 24, header)
            r.wr(BUFFER + 52, samples)
            r.wr(BUFFER + 64, 1)
            r.wr(slots + 20, 0x01000000)
            r.wr(header + 4, 3, 0, 256, 0, 32, 0, 64)
            calls = []
            r.at("SNDBANKI_asyncresolvepatch__FiP11TAGGEDPATCHPcPi",
                 lambda: calls.append((r.rr(3), r.rr(4), r.rr(5))))
            r.call("SNDBANKI_asyncresolve__Fv")
            self.assertEqual(calls, [(512, header + 52, samples), (512, header + 92, samples)])
            self.assertEqual([r.rd(slots + i) for i in (12, 16, 20)], [header, samples, 0])

    def test_stream_filter(self):
        for r in self.runs("sound_sst_start"):
            calls = []

            def start():
                calls.append(tuple(r.rr(i) for i in range(3, 7)))
                return 42

            r.at("SNDPKTPLAY_start", start)
            r.at("SNDCTRL_filteradd", lambda: calls.append((r.rr(3), r.rr(4))))
            r.wr(BUFFER + 8, 7)
            r.wr(BUFFER + 276, 1)
            r.call("SNDSTRMI_startstream__FP16SNDSTREAMCHANNEL", BUFFER)
            self.assertEqual(calls, [(7, BUFFER + 20, BUFFER + 28, BUFFER + 236), (42, BUFFER + 260)])
            self.assertEqual(r.rd(BUFFER + 4), 42)
            self.assertEqual(r.rd(BUFFER + 16) >> 24, 1)

    def test_downmix_tables(self):
        for r in self.runs("sound_sdownmix"):
            target = addr("sndgs") + 548
            r.u.mem_write(target, b"\xCC" * 168)
            r.call("SNDDOWNMIX_inittables__Fv")
            layouts = ("default", "51to50", "51to40", "51to20", "51to10", "40to20", "40to10")
            for i, name in enumerate(layouts):
                table = addr("snddownmix" + name)
                size = 24 if i < 5 else 16
                expected = r.u.mem_read(table, size) + b"\xCC" * (24 - size)
                self.assertEqual(r.u.mem_read(target + i * 24, 24), expected)

    def test_echo_wraps(self):
        for r in self.runs("sound_sfecho_process"):
            delay, source, dest = BUFFER + 128, BUFFER + 256, BUFFER + 384
            r.wr(BUFFER + 28, delay, 0, 0, 4)
            r.wf(BUFFER + 44, 0.5, -0.5)
            r.wf(delay, 0, 0, 0, 0)
            r.wf(source, 1, 2, 3, 4, 1, 2, 3, 4)
            self.assertEqual(r.call("SFILTER_echo__FPviT0T0i", BUFFER, 8, source, dest, 0), 8)
            self.assertEqual(tuple(r.rf(dest, 8)), (-0.5, -1, -1.5, -2, 0.25, 0.5, 0.75, 1))
            self.assertEqual(tuple(r.rf(delay, 4)), (1.5, 3, 4.5, 6))
            self.assertEqual(r.rd(BUFFER + 36), 4)
