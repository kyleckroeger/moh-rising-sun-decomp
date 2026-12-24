"""Compare original and rebuilt bot vision in Unicorn with stubbed external calls."""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native

BOT, AI, TABLE, POINT = [0x10100000 + i * 0x10000 for i in range(4)]
FIELD_OF_VIEW = 'IsObjectInBotFieldOfView__10CBotObjectRC8CVector3ffbT4'
DISTANCE = 'IsObjectInVisionDistance__C9CAIObjectRC8CVector3f'
LINE = 'CheckVisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class BotVision(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('ai_BotFieldOfView')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build ai_BotFieldOfView first')

    def check(self, *, enabled=True, crouching=False, was_visible=False, index=0,
              blocked=(), in_range=True, point=(10, 0, 0), fire_state=0):
        def run(r):
            def distance():
                self.assertEqual((r.rr(3), r.rr(4), r.fr(1)), (AI, POINT, 20))
                r.tracecall('distance')
                return int(in_range)

            def look():
                self.assertEqual(r.rr(3), AI)
                # The bot overrides this direction while preserving the eye position.
                r.wf(r.rr(4), -1, 0, 0)
                r.wf(r.rr(5), 0, 0, 0.8)
                r.tracecall('look')

            def cosine():
                self.assertEqual(r.fr(1), 0.5)
                r.tracecall('cos')
                r.fw(1, math.cos(r.fr(1)))

            lines = []

            def line():
                self.assertEqual((r.rr(5), r.rr(6)), (BOT, 0))
                lines.append((r.rf(r.rr(3)), r.rf(r.rr(4)), r.rd(BOT + 7244)))
                return blocked[len(lines) - 1]

            r.wr(addr('bBotVision.7196'), int(enabled))
            r.wr(BOT + 5544, AI)
            r.wr(AI + 0x72C, TABLE)
            r.wr(BOT + 6948, fire_state)
            r.wf(BOT + 6960, 2, 0, 0)
            r.wr(BOT + 7244, index)
            r.wf(POINT, *point)
            r.at(DISTANCE, distance)
            r.slot(TABLE, 112, look)
            r.at('sqrtf', r.sqrt)
            r.at('cosf', cosine)
            r.at(LINE, line)
            r.fw(1, 20)
            r.fw(2, 0.5)
            result = r.call(FIELD_OF_VIEW, BOT, POINT, int(crouching), int(was_visible))
            return result, r.rd(BOT + 7244), lines, r.trace

        actual = run(Run())
        self.assertEqual(actual, run(Run(self.path)))
        result, final_index, lines, trace = actual
        self.assertEqual(len(lines), len(blocked))
        self.assertEqual(trace, [('distance',), ('look',), ('cos',)] if in_range else [('distance',)])
        return result, final_index, ppc.normalized(lines)

    def test_distance_and_facing_gates(self):
        self.assertEqual(self.check(in_range=False, index=3), (0, 3, ()))
        self.assertEqual(self.check(point=(0, 10, 0), index=2), (0, 2, ()))

    def test_clear_and_blocked_first_probe(self):
        self.assertEqual(self.check(blocked=(0,), fire_state=5),
                         (1, 0, (((4, 0, 0.8), (10, 0, 1.2), 0),)))
        self.assertEqual(self.check(blocked=(1,), crouching=True, index=2),
                         (0, 3, (((0, 0, 0.8), (10, -0.15, 0.5), 2),)))

    def test_retry_uses_initial_offset_as_index_wraps(self):
        # The sample point is selected once per call, even when all four rays fail.
        for blocked, expected, index in [((1, 0), 1, 0), ((1, 1, 1, 1), 0, 3)]:
            with self.subTest(blocked=blocked):
                result, final_index, lines = self.check(blocked=blocked, was_visible=True, index=3)
                self.assertEqual((result, final_index), (expected, index))
                self.assertEqual(lines, tuple(((0, 0, 0.8), (10, 0.15, 0.8), i)
                                              for i in (3, 0, 1, 2)[:len(blocked)]))

    def test_disabled_cycle_uses_two_heights(self):
        for crouching, second_height in [(False, 1.2), (True, 0.1)]:
            with self.subTest(crouching=crouching):
                result, index, lines = self.check(enabled=False, crouching=crouching,
                                                  index=2, blocked=(1, 0))
                self.assertEqual((result, index), (1, 2))
                self.assertEqual(lines, (((0, 0, 0.8), (10, 0, 0.8), 2),
                                         ((0, 0, 0.8), (10, 0, second_height), 2)))
