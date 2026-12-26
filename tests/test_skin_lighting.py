"""Isolated GR8E69 and native skin lighting checks with stubbed GX, device and matrix calls."""

import json
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, native

DATA, STATE, PARAMS, LIGHTS, LIST = (0x10100000 + i * 0x10000 for i in range(5))


def exercise(r, unit, mask, fog, reset):
    r.wr(DATA, PARAMS)
    r.wr(DATA + 40, LIST, 128, 1)
    r.wr(DATA + 176, reset)
    for i in range(12):
        r.wr(PARAMS + 8 * i, i, PARAMS + 256 * i)
    r.wr(PARAMS + 44, LIGHTS)
    r.wf(LIGHTS + 96, 0.5, 1, 0)
    for i in range(3):
        r.wf(LIGHTS + 16 * i, i + 1, -2, 0.5, 0)
        r.wf(LIGHTS + 48 + 16 * i, *(int(i == j and bool(mask & (1 << i))) for j in range(3)))

    def point():
        assert r.rf(r.rr(3) + 48, 4) == (0, 0, 0, 1)
        r.wf(r.rr(5), *r.rf(r.rr(4), 4))

    for name, address in unit["externals"].items():
        r.hooks[int(address, 16)] = lambda: 0
        if name.startswith("TransformPoint__"):
            r.at(name, point)
        elif name.startswith("GetFogEnable__"):
            r.at(name, lambda: r.wr(r.rr(4), fog))
        elif name.startswith("SetFogEnable__"):
            r.at(name, lambda: r.tracecall("fog", r.rr(4)))
    r.at("SkinGeneratePosAndNormalMatrices",
         lambda: r.tracecall("skin", r.rr(3), r.rr(4), r.rr(5), r.rr(6)))
    r.at("GXSetChanAmbColor", lambda: r.tracecall("ambient", r.rd(r.rr(4))))
    r.at("GXInitLightPos", lambda: r.tracecall("position", r.fr(1), r.fr(2), r.fr(3)))
    r.at("GXLoadLightObjImm", lambda: r.tracecall("load", r.rr(4)))
    r.at("GXSetChanCtrl", lambda: r.tracecall("channel", r.rr(3), r.rr(7)))
    r.at("Use__Q24EAGL3TAR", lambda: r.tracecall("texture", r.rr(3)))
    r.at("GXCallDisplayList", lambda: r.tracecall("display", r.rr(3), r.rr(4)))
    r.call(unit["functions"][0]["name"], DATA, STATE)
    assert r.rd(STATE + 4) == (PARAMS + 2560 if reset else 0)
    return r.trace


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class SkinLighting(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.names = ["eagl_moh3_skin_littextureobjectfog", "eagl_moh3_playerskin_littextureobjectfog"]
        if not all((native(name) / "compiled.elf").exists() for name in cls.names):
            raise unittest.SkipTest("Build both skin lighting units first")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def test_skins(self):
        for name in self.names:
            unit = json.loads((ppc.ROOT / "config/GR8E69" / (name + ".json")).read_text())
            want_fog = name == "eagl_moh3_skin_littextureobjectfog"
            for mask in range(8):
                for reset in (False, True):
                    with self.subTest(name=name, mask=mask, reset=reset):
                        fog = mask & 1
                        expected = [("skin", PARAMS + 512, 2, PARAMS + 256, PARAMS + 768)]
                        if reset:
                            if fog != want_fog:
                                expected.append(("fog", int(want_fog)))
                            expected.append(("ambient", 0x7fff00ff))
                            for i in range(3):
                                if mask & (1 << i):
                                    expected.extend([("position", (i + 1) * 1048576, -2097152, 524288),
                                                     ("load", 1 << i)])
                            expected.extend([("channel", 0, mask), ("channel", 2, 0), ("channel", 5, 0)])
                        expected.extend([("texture", PARAMS + 2304), ("display", LIST, 128)])
                        self.assertEqual(exercise(Run(), unit, mask, fog, reset), expected)
                        self.assertEqual(exercise(Run(native(name)), unit, mask, fog, reset), expected)
