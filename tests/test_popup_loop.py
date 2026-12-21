"""Isolated GR8E69 popup traces with the original message getters and font accessors."""

import json
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run

UNIT = ROOT / "build/reconstruction/units/pum_loop"
HANDLER, PROFILE, PLAYER = 0x10010000, 0x10020000, 0x10060000
FONT, SUBTITLE = 0x10070000, 0x10071000
PANEL, BAR = 0x10072000, 0x10073000


def render(candidate, *, coop=False, multiplayer=False, top=0, split=False,
           enabled=True, paused=False, letterbox=False, slot=-1):
    r = Run(candidate)
    unit = json.loads((ROOT / "config/GR8E69/pum_loop.json").read_text())
    g = {key: int(value, 16) for key, value in unit["externals"].items()}
    r.wr(g["_7CScreen.m_sWidth"], 640)
    r.wr(g["_7CScreen.m_sHeight"], 448)
    r.wf(g["_7CScreen.m_sHeightScale"], 1)
    r.wf(g["_7CScreen.m_2dYScale"], 1)
    r.wf(g["_7CScreen.m_2dYDisp"], 0)
    r.wr(g["g_bCoopMultiplayer"], coop)
    r.wr(g["g_bInMultiplayerMode"], multiplayer)
    r.wr(g["g_PauseScreen"] + 16, paused)
    r.wr(g["g_GameSettings"], PROFILE)
    r.wr(PROFILE + 0x32074, 0x10000000 if split else 0)
    r.wr(g["LocalCoopVerticalSplit"], 0)
    r.wf(g["MP_PUM_TEXT_SCALE_X_2P"], 0.75)
    r.wf(g["MP_PUM_TEXT_SCALE_Y_2P"], 0.625)
    r.u.mem_write(g["maxPopupsPerViewport"], b"\x04")
    width = 320 if split else 640
    height = 224 if (coop or multiplayer) and not split else 448
    r.wf(g["g_viewport"], 0, top, width, top + height, width, height)
    r.wr(g["g_viewport"] + 24, 0)
    r.wr(PLAYER + 0x1C28, letterbox)
    r.wr(HANDLER + 0x644, FONT, SUBTITLE, PANEL, BAR, enabled)
    r.u.mem_write(HANDLER + 0x658, struct.pack(">4h", slot, -1, -1, -1))
    r.wf(HANDLER + 0x6C4, 18)
    for font in (FONT, SUBTITLE):
        r.wr(font, font + 0x100)
        r.wr(font + 0x120, 0x11223344)
        r.wf(font + 0x138, 1.0, 0.5)
    for i in range(20):
        r.u.mem_write(HANDLER + 80 * i + 24, b"\x01")

    def message(group, i, name, prop=1, red=115, view=-1, time=1):
        addr = HANDLER + 80 * (4 * group + i)
        r.u.mem_write(addr, struct.pack(">BxHHBxfH4BH", group, 85, 30, prop, time,
                                        22, red, 31, 32, 200, 10 + i))
        r.u.mem_write(addr + 24, struct.pack(">BxhH", 0, view, i))
        r.cstring(addr + 30, name)

    message(1, 0, "subtitle")
    message(2, 0, "scroll", prop=4, time=-1)
    message(2, 1, "expired", prop=5, time=float("nan"))
    message(4, 0, "latest", red=42)
    message(4, 1, "filtered", view=1)
    message(4, 2, "selected", view=0, red=86)
    message(4, 3, "ordinary")

    def rect():
        for reg, val in enumerate((0, 0, 40, 12), 5):
            r.wf(r.rr(reg), val)

    def draw():
        font = r.rr(3)
        r.tracecall("text", r.text(r.rr(4)), r.fr(1), r.fr(2),
                    r.rd(font + 0x120), r.rf(font + 0x138, 2))

    def quad():
        r.tracecall("quad", r.rr(3), r.rr(5), r.rr(6), bytes(r.u.mem_read(r.rr(4), 96)))

    r.at("DrawPoly__7CSpriteP15_spritepolyvertiQ27CSprite13EPolyPrimType", quad)
    r.at("GetPlayer__C6CScenei", lambda: PLAYER)
    r.at("Clear__19PopUpMessageHandler", lambda: r.tracecall("clear"))
    r.at("floorf", lambda: r.fw(1, math.floor(r.fr(1))))
    r.at("FONT_getrecta", rect)
    r.at("DrawText__5CFontffPCc", draw)
    r.at("Scroll__12PopUpMessage", lambda: r.tracecall("scroll", r.rr(3)))
    r.at("Reset__12PopUpMessage", lambda: r.tracecall("reset", r.rr(3)))
    r.at("UpdateDisplayTime__12PopUpMessagef", lambda: r.tracecall("tick", r.rr(3), r.fr(1)))
    r.fw(1, 2.0)
    r.call(unit["functions"][0]["name"], HANDLER)
    return (r.trace, r.rd(g["LocalCoopVerticalSplit"]), r.rd(SUBTITLE + 0x120),
            r.rf(SUBTITLE + 0x138, 2))


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class PopupLoop(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (UNIT / "compiled.elf").exists():
            raise unittest.SkipTest("requires a local pum_loop build")
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, **case):
        expected = render(None, **case)
        self.assertEqual(render(UNIT, **case), expected)
        return expected

    def test_filter_and_age(self):
        trace, *_ = self.check()
        colors = {e[1]: e[4] for e in trace if e[0] == "text"}
        self.assertEqual(colors, {"latest": 0x5A5A5AFF, "selected": 0x565656FF,
                                  "ordinary": 0x737364FF, "subtitle": 0x731F20FF})
        self.assertEqual(sum(e[0] == "tick" for e in trace), 6)
        for i in (8, 9):
            reset = trace.index(("reset", HANDLER + 80 * i))
            self.assertEqual(trace[reset + 1][:2], ("tick", HANDLER + 80 * i))
        trace, *_ = self.check(slot=3)
        self.assertIn(0x505050FF, [e[4] for e in trace if e[0] == "text"])

    def test_pause_and_visibility(self):
        self.assertFalse(self.check(multiplayer=True, paused=True)[0])
        paused = [e[0] for e in self.check(paused=True)[0]]
        self.assertIn("text", paused)
        self.assertNotIn("tick", paused)
        self.assertEqual([e[1] for e in self.check(letterbox=True)[0] if e[0] == "text"],
                         ["subtitle"])
        self.assertEqual({e[0] for e in self.check(enabled=False)[0]}, {"scroll", "reset", "tick"})

    def test_coop_layout_and_font_restore(self):
        for top, split in ((0, False), (224, False), (0, True)):
            with self.subTest(top=top, split=split):
                trace, flag, color, scale = self.check(coop=True, top=top, split=split)
                self.assertEqual(("clear",) in trace, split)
                self.assertEqual(flag, 0xFFFFFFFF if split else 0)
                self.assertEqual([e[1] for e in trace if e[0] == "quad"],
                                 [PANEL, BAR] if top or split else [PANEL])
                self.assertEqual((color, scale), (0x11223344, (1, 0.5)))
                self.assertIn((0.75, 0.625), [e[5] for e in trace if e[0] == "text"])
