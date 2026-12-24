"""Isolated GR8E69 / compiled PowerPC checks for the Frontline audio batch.

Requires the pinned original and optional Unicorn. The packet player, stream
release and platform voice calls are stubbed. The FIR tests run the game's
sine and cosine routines and compare all five stored coefficient words.
"""

import itertools
import struct
import unittest

import test_explosion_grenade as ppc


def native(name):
    directory = ppc.ROOT / "build/reconstruction/units" / name
    if not (directory / "compiled.elf").is_file():
        raise unittest.SkipTest("Run reconstruct.py first")
    return directory


class FrontlineAudio(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ppc.ROOT / "orig/GR8E69/MOH3RDVD.ELF").is_file():
            raise unittest.SkipTest("Requires Unicorn and the pinned original")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, name, body):
        candidate = native(name)
        original = body(ppc.Run())
        self.assertEqual(original, body(ppc.Run(candidate)))
        return original

    def test_filter_chain_removals(self):
        head, first, second, third = 0x10010000, 0x10010100, 0x10010200, 0x10010300

        def execute(r):
            r.wr(head, first)
            r.wr(first + 8, second)
            r.wr(second + 8, third)
            r.wr(second + 16, first)
            r.wr(third + 16, second)
            r.call("SFILTER_remove", head, target)
            return r.rd(head), r.rd(first + 8), r.rd(second + 8), r.rd(third + 16)

        for target, expected in (
            (first, (second, second, third, second)),
            (second, (first, third, third, first)),
            (third, (first, second, 0, second)),
            (third + 256, (first, second, third, second)),
            (0, (first, second, third, second)),
        ):
            with self.subTest(target=target):
                self.assertEqual(self.compare("sound_sfilter_remove", execute), expected)

    def test_single_filter_chain(self):
        head, first = 0x10010000, 0x10010100

        def execute(r):
            r.wr(head, first)
            r.wr(first + 8, 0)
            r.call("SFILTER_remove", head, target)
            return r.rd(head), r.rd(first + 8)

        for target, expected in ((first, 0), (first + 256, first), (0, first)):
            with self.subTest(target=target):
                self.assertEqual(self.compare("sound_sfilter_remove", execute), (expected, 0))

    def test_fir_coefficients(self):
        history = struct.pack(">8f", *range(-4, 4))

        def execute(r):
            state = 0x10010000
            r.u.mem_write(state, history + b"\xa5" * 20)
            r.wf(state + 52, low, high)
            r.call("calcFIRCoeffs__FP11SNDFIRSTATEi", state, kind)
            return bytes(r.u.mem_read(state, 60))

        # Exercise the 0.8 clamp, a narrow band, and both frequency endpoints.
        bands = [(low, high) for low in (0.1, 0.75, 0.8, 0.9) for high in (0.95, 1.0)]
        bands.extend([(0.0, 0.8), (0.125, 0.126), (0.25, 0.5)])
        for kind, (low, high) in itertools.product((2, 3, 4), bands):
            with self.subTest(kind=kind, low=low, high=high):
                state = self.compare("sound_sfir_coeffs", execute)
                cutoff = low if kind == 2 else min(low, 0.8)
                self.assertEqual(state[:32], history)
                self.assertEqual(state[52:], struct.pack(">ff", cutoff, high))

    def test_stream_packet_and_release(self):
        stream, node, chunk = 0x10010000, 0x10011000, 0x10012000

        def execute(r):
            r.wr(stream, 13, -1, 29)
            r.u.mem_write(stream + 22, bytes([channels]))
            r.wr(stream + 308, node)
            r.wr(node + 12, 37)
            r.wr(node + 28, 50)
            r.u.mem_write(node + 36, bytes([started, flag]))
            r.wr(chunk + 8, frames, *offsets)

            def submit():
                packet = r.rr(4)
                addresses = tuple(r.rd(packet + 12 + 4 * i) for i in range(channels))
                r.tracecall("submit", r.rr(3), r.rd(packet + 4), addresses)

            r.at("SNDPKTPLAY_submit", submit)
            r.at("STREAM_release", lambda: r.tracecall("release", r.rr(3), r.rr(4)))
            r.call(
                "SNDSTRMI_parsedata__FP16SNDSTREAMCHANNELP14STREAMCHUNKHDR",
                stream, chunk,
            )
            return (
                r.trace,
                r.rd(node + 28),
                r.u.mem_read(node + 36, 1)[0],
                r.rd(chunk),
                r.rd(data[0] - 4),
            )

        cases = itertools.product((1, 2, 6), (0, 73), (0, 1), (0, 1))
        for channels, frames, flag, started in cases:
            offsets = tuple(8 + 32 * i for i in range(channels))
            data = tuple(chunk + 12 + 4 * channels + offset for offset in offsets)
            if frames:
                trace = [("submit", 29, (frames << 1) | started, data)]
                expected = (trace, 50 + frames, 1, 37, chunk)
            else:
                expected = ([("release", 13, chunk)], 50, started, 0, 0)
            with self.subTest(
                channels=channels, frames=frames, flag=flag, started=started
            ):
                self.assertEqual(self.compare("sound_sst_parsedata", execute), expected)

    def test_timbre_voice_fields(self):
        # The names patchIndex (+16), volLfoLength and pitchLfoLength
        # (+101/+102) are inferred from the patch argument and tags 30/33.
        opts, patch, env, voices = 0x10010000, 0x10011000, 0x10012000, 0x10013000
        voice = voices + 140

        def execute(r):
            r.wr(ppc.symbols["sndgs"]["address"] + 496, voices)
            r.wr(patch + 40, env)
            r.wr(env, 10, 127)
            r.u.mem_write(patch + 3, bytes([6]))
            r.u.mem_write(patch + 27, bytes([11, 3, 37, 1]))
            r.u.mem_write(voice + 4, struct.pack(">6H", *range(5, 11)))
            modes = iter((1, 2, 0))
            outcomes = iter((-1, 0))
            random = iter((22, 78, 22, 78))

            def allocate():
                r.wr(r.rr(5), 77)
                return 1

            def voice_range():
                r.wr(r.rr(4), 0)
                r.wr(r.rr(5), 8)

            r.at("SNDI_validrendermode__FPiP15SNDIPATCHHEADER", lambda: next(modes))
            r.at("SNDPLATFORM_getvoicerange__FiPiT1", voice_range)
            r.at("SNDVOICEI_alloc__FiiPiii", allocate)
            r.at("SNDI_pantoazimuth__Fi", lambda: 0)
            r.at("iSNDrandom__Fv", lambda: next(random))
            for name in ("iSNDcalcpitch__Fi", "SNDI_calcfxlevel__Fii", "iSNDcalcvol__Fi"):
                r.at(name, lambda: None)
            r.at(
                "SNDPLATFORM_playtimbre__FP15SNDIPATCHHEADERPviiiii",
                lambda: next(outcomes),
            )
            r.at("SNDVOICEI_free__Fi", lambda: r.tracecall("free", r.rr(3)))
            result = r.call(
                "SNDBANKI_playtimbre__FiiPvP11SNDPLAYOPTSP15SNDIPATCHHEADERiii",
                9, 31, 0, opts, patch, 0, 127, 0,
            )
            return result, r.trace, bytes(r.u.mem_read(voice, 140))

        result, trace, record = self.compare("sound_stagpat_playtimbre", execute)
        self.assertEqual(result, 77)
        self.assertEqual(trace, [("free", n) for n in range(5, 11)])
        self.assertEqual(record[16:20], struct.pack(">HH", 31, 9))
        self.assertEqual(record[101:105], bytes([11, 37, 22 % 3, 78 % 37]))
