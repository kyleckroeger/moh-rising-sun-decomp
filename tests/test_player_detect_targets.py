"""Isolated GR8E69 and native DetectTargets checks with Unicorn.

Scene, placement, teams, rotation and collision callbacks are controlled.
The projection, target insertion, sort and clearing paths run on PPC.
"""
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import private
from test_frontline_player import PLAYER, TABLE, WORLD, addr, data, initialize
from test_shortlist_partials import Run

UNIT = Path(__file__).resolve().parents[1] / "build/reconstruction/units/player_detect_targets"
SEARCH = PLAYER + 0x1D30
RECORDS = SEARCH + 0x30
SCENE = 0x10040000
VOLUME = SCENE + 0x2000
BOTS = [0x10050000 + 0x3000 * n for n in range(6)]
OTHERS = [0x10070000 + 0x3000 * n for n in range(2)]


def detect(r, sightlines, empty=False):
    initialize(r)
    r.wf(private("player.cpp", "g_CameraOffset"), 2.0, 0.5, 1.0, 1.0)
    r.wf(PLAYER + 0x278, 0.25)
    r.wr(SEARCH + 0x14, PLAYER)
    for i in range(8):
        r.wf(RECORDS + 48 * i + 0x1C, 9999.0)
    teams = {PLAYER: 1, BOTS[1]: 1, BOTS[2]: 2, OTHERS[1]: 2}
    positions = {
        BOTS[1]: (3.75, 77.5, 2.15),   # State 5 takes precedence over crouching.
        BOTS[2]: (3.25, 40.0, 1.9),
        BOTS[3]: (3, 2.505, 3.4),     # Too close to the origin.
        BOTS[4]: (3, 153.0, 3.4),     # Past the endpoint.
        BOTS[5]: (4.25, 40.0, 3.4),   # Outside the one-unit radius.
        OTHERS[1]: (3.5, 152.5, 3.4),
    }
    for node in BOTS + OTHERS + [SCENE, VOLUME]:
        r.wr(node, TABLE)
    r.wr(BOTS[1] + 0x1B24, 5)
    for bot in BOTS[1:3]:
        r.wr(bot + 0x1CE4, 1)
    r.wr(OTHERS[0] + 0xD4C, 0x20000000)
    r.wr(addr("g_BotMan") + 0x40, *BOTS)
    r.wr(addr("g_NumBotsCreated"), 0 if empty else len(BOTS))
    r.wr(addr("g_NumPlayers"), 0 if empty else 3)
    r.wr(addr("g_scene") + 0x18, SCENE)
    r.at("GetHealth__10CBotObject", lambda: r.fw(1, float(r.rr(3) != BOTS[0])))
    r.at("GetPlayer__C6CScenei", lambda: [PLAYER, *OTHERS][r.rr(4)])
    r.at("__10CCollision", lambda: r.rr(3))
    r.at("_._10CCollision", lambda: r.tracecall("destroy"))
    r.slot(TABLE, 0xA8, lambda: r.wf(r.rr(4), *positions[r.rr(3)]))
    r.slot(TABLE, 0x2B8, lambda: teams[r.rr(3)])
    r.slot(TABLE, 0x90, lambda: VOLUME)
    answers = iter(sightlines)

    def collision():
        line = r.rr(4)
        r.tracecall("check", r.rf(line), r.rf(line + 16), r.rr(6))
        return next(answers)

    r.slot(TABLE, 0x68, collision)
    r.call("DetectTargets__Q213CPlayerObject10TargetFindR7CMatrix", SEARCH, WORLD)
    count = r.rd(SEARCH + 0x1B0)
    rows = []
    for i in range(count):
        ptr = RECORDS + i * 48
        rows.append((r.rd(ptr + 0x14), data(r, ptr + 0x18, 1)[0], r.rf(ptr + 0x1C, 1)[0]))
    return ppc.normalized((r.trace, rows))


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class DetectTargetsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}
        if not (UNIT / "compiled.elf").exists():
            raise unittest.SkipTest("Build player_detect_targets first")

    def test_sightlines(self):
        for states in ((), (1,), (2, 1), (2, 2, 2)):
            with self.subTest(states=states):
                results = [detect(r, states, not states) for r in (Run(), Run(UNIT))]
                self.assertEqual(*results)
                trace, rows = results[0]
                self.assertIn(("rotation", (1, 0, 0), -0.25), trace)
                checks = [item for item in trace if item[0] == "check"]
                targets = [(3.25, 40, 4), (3.75, 77.5, 4), (3.5, 152.5, 4)]
                self.assertEqual(checks, [("check", (3, 2.5, 4), p, 0) for p in targets[:len(states)]])
                self.assertEqual(trace.count(("destroy",)), len(states))
                if 1 in states:
                    self.assertEqual(rows, ((BOTS[2], 2, 0.0625), (BOTS[1], 1, 0.375), (OTHERS[1], 2, 0.5)))
                else:
                    self.assertEqual(rows, ())
