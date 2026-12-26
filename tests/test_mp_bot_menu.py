"""Isolated bot-menu checks for GR8E69 and the native builds.

Requires the pinned original and Unicorn. UI, input movement, string and
localization callbacks are stubbed. Child events use their own linked build.
The parent unit includes all six methods from Init through SetOptionsProperties.
"""
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import (
    BUTTON, CORE, ENG, EXTRA, OBJ, PKG, addr, byte, common, events, hash_name, memory, private,
)
from test_shortlist_partials import Run

UNIT = Path(__file__).resolve().parents[1] / "build/reconstruction/units/frontend_handlerMPBots"
CHILD = Path(__file__).resolve().parents[1] / "build/reconstruction/units/frontend_handlerMPBots"
OPTIONS = CORE + 0x3201C
SLOTS = CORE + 0x32140


def menu(r, mask):
    common(r)
    byte(r, addr("g_Shell") + 0x18A0, mask)
    r.wr(private("handlerMPBots.cpp", "NumLockSkins"), 0)
    r.at("SetScript__14PackageHandlerP9FEPackageUlPCc",
         lambda: r.tracecall("script", r.rr(4), r.rr(5), r.text(r.rr(6))))
    r.at("SetCurrentButton__9FEPackageP7FEngineP8FEObjectb",
         lambda: r.tracecall("select", r.rr(5), r.rr(6)))
    r.at("FindObjectByName__9FEPackagePCc", lambda: BUTTON)
    r.at("GetString__C11FELocalizerPCcUl",
         lambda: (r.tracecall("label", r.text(r.rr(4)), r.rr(5)), EXTRA)[1])
    r.at("Convert__C12FEWideStringPc", lambda: EXTRA)
    r.at("__as__12FEWideStringPCc", lambda: r.rr(3))
    r.at("__7FEColorUl", lambda: (r.tracecall("color", r.rr(4)), r.rr(3))[1])
    r.wr(BUTTON + 0x54, EXTRA + 0x200)
    r.wr(EXTRA + 0x230, hash_name("Show"))
    lists = {}

    def list_name():
        return r.text(r.rr(4))

    def set_index(n):
        lists[list_name()] = n
        r.tracecall("index", list_name(), n)

    r.at("SetObjectListIndex__14PackageHandlerPcUi", lambda: set_index(r.rr(5)))
    r.at("GetObjectListIndex__14PackageHandlerPc", lambda: lists.get(list_name(), 1))
    for way, step in (("Next", 1), ("Prev", -1)):
        r.at("Set" + way + "ObjectListIndex__14PackageHandlerPc",
             lambda step=step: set_index(1 + (lists.get(list_name(), 1) - 1 + step) % 16))
    return private("handlerMPBots.cpp", "PlayerBoxes"), lists


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class BotMenuTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}
        if not (UNIT / "compiled.elf").exists():
            raise unittest.SkipTest("Build frontend_handlerMPBots first")

    def test_player_assignment(self):
        skins = (1, 15, 16, 7, 12, 16, 1, 15)
        for mask in (*range(16), 0x10, 0x40, 0x55, 0xff):
            for layout in ("human", "bot", "mixed"):
                with self.subTest(mask=mask, layout=layout):
                    results = []
                    for r in (Run(), Run(UNIT)):
                        boxes, _ = menu(r, mask)
                        for index, skin in enumerate(skins):
                            x, y = index % 4, index // 4
                            bot = index % 2 if layout == "mixed" else int(layout == "bot")
                            box = bytes((0, bot, skin, (index + y) % 2))
                            r.u.mem_write(boxes + x * 12 + y * 4, box)
                        r.call("SetOptionsProperties__13HandlerMPBots", OBJ)
                        results.append((memory(r, OPTIONS, 88), memory(r, SLOTS, 160), r.trace))
                    self.assertEqual(*results)

    def test_localizer_is_read_after_language_query(self):
        # Change the localizer on each callback. Only controllers two and four are present.
        for image in (None, UNIT):
            with self.subTest(image=image):
                r = Run(image)
                boxes, _ = menu(r, 0x0a)
                r.u.mem_write(boxes, bytes(48))
                calls = []

                def language():
                    code = len(calls) + 1
                    r.wr(addr("g_Shell") + 0x4c, EXTRA + 0x800 + code * 4)
                    return code

                def label():
                    calls.append((r.rr(3), r.text(r.rr(4)), r.rr(5)))
                    return EXTRA

                r.at("GetCurrentLanguage__14PackageHandler", language)
                r.at("GetString__C11FELocalizerPCcUl", label)
                r.call("SetOptionsProperties__13HandlerMPBots", OBJ)
                self.assertEqual(calls, [(EXTRA + 0x804, "PLAYER_2", 1),
                                         (EXTRA + 0x808, "PLAYER_4", 2)])

    def test_parent(self):
        results = []
        for r in (Run(), Run(UNIT)):
            boxes, lists = menu(r, 5)
            byte(r, OPTIONS, 1)
            byte(r, OPTIONS + 6, 6)
            for player in range(4):
                byte(r, OPTIONS + 8 + 20 * player, player % 2)
                byte(r, OPTIONS + 9 + 20 * player, player * 16)
            for index, skin in enumerate((5, -1, 19, 0, 12, -1, -1, 18)):
                byte(r, SLOTS + 20 * index, skin)
                r.wr(SLOTS + 20 * index + 4, int(index == 0))

            def snapshot():
                return memory(r, OPTIONS, 80), memory(r, SLOTS, 160)

            original = snapshot()
            r.call("Init__13HandlerMPBotsPCc", OBJ, EXTRA)
            self.assertEqual([t[4] for t in r.trace if t[0] == "push"], [1, 4])
            self.assertEqual([t[1] for t in r.trace if t[0] == "label"], ["PLAYER_1", "PLAYER_3"])
            self.assertEqual(memory(r, OPTIONS, 7)[::6], bytes((2, 4)))
            self.assertEqual(memory(r, boxes + 12, 4), bytes((0, 0, 2, 1)))
            self.assertEqual(memory(r, boxes + 24, 4), bytes((0, 1, 5, 1)))
            self.assertEqual(memory(r, boxes + 16, 4), bytes((0, 1, 16, 0)))
            lists["AmericanAN"] = 15
            events(r, "HandlerMPBots", "NChar0")
            self.assertEqual(lists["AmericanAN"], 1)  # Human slots skip the empty choice.
            events(r, "HandlerMPBots", "PChar0")
            self.assertEqual(lists["AmericanAN"], 15)
            events(r, "HandlerMPBots", "NTeam0")
            self.assertEqual(memory(r, boxes + 2, 2), bytes((15, 1)))
            self.assertEqual(memory(r, SLOTS, 1), bytes((29,)))
            r.wr(EXTRA + 0x230, hash_name("Hide"))
            events(r, "HandlerMPBots", "PTeam2")
            self.assertEqual(memory(r, SLOTS + 40, 1), bytes((4,)))
            self.assertEqual(r.trace.count(("sound", 10)), 4)
            events(r, "HandlerMPBots", "MPBot Undo Changes")
            self.assertEqual(snapshot(), original)
            self.assertIn(("message", ENG, hash_name("MPBot Parent Close"), 0, PKG, 0xFFFFFFFD, 0), r.trace)
            results.append((memory(r, boxes, 48), lists, r.trace))
        self.assertEqual(*results)

    def start_child(self, r):
        boxes, _ = menu(r, 5)
        r.wr(PKG + 0x28, 4)
        r.wr(BUTTON + 0x10, hash_name("PlayerButton2"))
        r.call("Init__17HandlerMPBotChildPCc", OBJ, EXTRA)
        self.assertEqual(r.rd(OBJ + 0x5C), 2)
        self.assertEqual(memory(r, boxes + 12, 1), bytes((4,)))
        self.assertIn(("script", PKG, "ButtonGroup", "Color2"), r.trace)

    def test_child_init(self):
        if not (CHILD / "compiled.elf").exists():
            self.skipTest("Build frontend_handlerMPBots first")
        results = []
        for r in (Run(), Run(CHILD)):
            self.start_child(r)
            results.append((memory(r, OBJ + 0x50, 16), r.trace))
        self.assertEqual(*results)

    def test_child(self):
        if not (CHILD / "compiled.elf").exists():
            self.skipTest("Build frontend_handlerMPBots first")
        results = []
        for r in (Run(), Run(CHILD)):
            self.start_child(r)
            slots = iter((5, 8, -1))

            def move():
                r.tracecall("move", *(r.rr(i) for i in range(3, 7)))
                return next(slots)

            r.at("MoveMe__Fiiii", move)
            events(r, "HandlerMPBotChild", "Pad_Down")
            self.assertIn(("move", 4, 1, 0, 2), r.trace)
            self.assertEqual((r.rd(OBJ + 0x54), r.rd(OBJ + 0x58)), (1, 1))
            events(r, "HandlerMPBotChild", "ToggleEditMode")
            self.assertEqual(r.rd(OBJ + 0x50), 1)
            r.wr(EXTRA + 0x230, hash_name("Flash"))
            events(r, "HandlerMPBotChild", "Pad_Up")
            self.assertIn(("script", PKG, "TeamButton6", "Flash"), r.trace)
            events(r, "HandlerMPBotChild", "ToggleEditMode")
            events(r, "HandlerMPBotChild", "Pad_Down")
            self.assertIn(("script", PKG, "ReadyButton", "Highlight"), r.trace)
            events(r, "HandlerMPBotChild", "Pad_Right")
            self.assertEqual((r.rd(OBJ + 0x54), r.rd(OBJ + 0x58)), (0, 2))
            r.wr(BUTTON + 0x10, hash_name("ReadyButton"))
            events(r, "HandlerMPBotChild", "ToggleEditMode")
            self.assertIn(("message", ENG, hash_name("MPBot Parent Close"), 0, PKG, 0xFFFFFFFE, 0), r.trace)
            self.assertEqual(r.trace.count(("color", 0xFFFFFFFF)), 1)
            results.append(r.trace)
        self.assertEqual(*results)
