"""Isolated PowerPC checks for GR8E69 mixer and driver initialization."""

import unittest

import test_explosion_grenade as ppc
from test_ea_audio_runtime import EXACT, BUF, addr, memory, put
from test_shortlist_partials import Run


def platform(r, case):
    rate, channels, players, first, aram, hooks, mixer = case
    gs, driver = addr("sndgs"), addr("snddrv")
    r.wf(gs + 52, rate)
    put(r, gs + 40, "H", 9)
    put(r, gs + 51, "B", first)
    put(r, gs + 69, "BBB", aram, players, channels)
    put(r, gs + 76, "BBHH", 2, 0, 0x220, 0x24)
    r.wr(gs + 92, 0x10000, 0x40000)
    r.wr(gs + 192, *hooks)
    r.u.mem_write(driver, b"\xaa" * (64 * 49))
    put(r, driver + 0xc048, "B", mixer)

    def stub(name, argc=0, result=0):
        def call():
            r.tracecall(name, *(r.rr(3 + i) for i in range(argc)))
            return result
        r.at(name, call)

    stub("SNDDRV_DSPMixerInit__Fi", 1)
    stub("ARInit", 2)
    stub("ARQInit")
    stub("SNDARAM_init__Fi", 1)
    stub("SNDARAM_setpool__FUii", 2)
    stub("SNDPLATFORM_memalloc__Fii", 2, 0x30000)
    stub("SNDDRV_dmapost__FUlPvT1Uli", 5)
    stub("ARGetBaseAddress", 0, 0x4000)
    stub("AIInit", 1)
    stub("AXInit")
    stub("AXSetCompressor", 1)
    stub("AXSetMode", 1)
    stub("SNDDRV_initmixer__Fv")
    stub("SNDDOWNMIX_inittables__Fv")
    stub("OSCreateThread", 7)
    stub("OSInitThreadQueue", 1)
    stub("OSResumeThread", 1)
    stub("AXRegisterAuxACallback", 2)

    # The second call must retain the private ARAM initialization flag.
    for _ in range(2):
        assert r.call("SNDPLATFORM_init__Fv") == 0
    names = [event[0] for event in r.trace]
    assert names.count("ARInit") == aram
    assert names.count("SNDDRV_initmixer__Fv") == (0 if mixer else 2)
    assert names.count("SNDARAM_init__Fi") == (0 if all(hooks) else 2)
    if not all(hooks):
        assert ("SNDARAM_init__Fi", 11 + min(players, first)) in r.trace
    assert ("AXSetMode", 2 if channels > 2 else 0) in r.trace
    assert r.rf(gs + 452, 1)[0] == (20 if rate == -1 else min(max(rate, 10), 100))
    assert memory(r, driver + 48 * 64, 64) == b"\xaa" * 64
    return r.trace, memory(r, gs, 804), memory(r, driver, 49344)


def reverb(r, outputs):
    # Two modules in the first layout (4 + 8 bytes), then one 12-byte
    # connection. The second layout has one 8-byte module.
    r.wr(BUF + 8, 2, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0)
    put(r, BUF + 56, "B", 0)
    put(r, BUF + 60, "B", 1)
    put(r, BUF + 80, "B", 1)
    mix = addr("sndmix")
    put(r, mix + 5, "B", outputs)
    r.at("MIX_restorereverb", lambda: r.tracecall("restore"))
    r.at("SNDMIXI_initfx__FiPv", lambda: r.tracecall("init", r.rr(3), r.rr(4)))

    def read_count():
        r.tracecall("read", r.rr(3) - addr("filehead"), r.rr(4))
        return r.rd(r.rr(3))

    r.at("SNDI_getb__FPvi", read_count)
    r.call("MIX_initreverb", 32000, BUF)
    assert r.trace[-1] == ("init", 32000, BUF)
    assert r.rd(addr("validstructoutputs")) == min(outputs, 2)
    assert r.rd(addr("lastoutputchannels")) == min(outputs, 2)
    assert r.rd(addr("modlist")) == BUF + (56 if outputs == 1 else 80)
    assert r.rd(addr("conlist")) == BUF + (68 if outputs == 1 else 88)
    assert r.rd(mix + 16) == addr("SNDMIXI_modlapifxadd")
    assert memory(r, mix + 15, 1) == b"\x01"
    return r.trace, memory(r, addr("filehead"), 56)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class MixerInitialization(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def paired(self, unit, fn, cases):
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_platform_setup(self):
        self.paired(ppc.BASE / "compare_sound_snddrv_init", platform, [
            (-1, 2, 3, 7, 1, (0, 0), 0),
            (8, 6, 12, 4, 0, (1, 0), 1),
            (60, 4, 4, 4, 1, (0, 1), 0),
            (120, 1, 0, 0, 0, (1, 1), 1),
        ])

    def test_reverb_layout(self):
        self.paired(EXACT / "sound_sfxrevc_init", reverb, [1, 2, 3, 6])
