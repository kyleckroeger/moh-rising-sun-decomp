"""Check the cover visibility probe geometry with a stubbed line-of-sight query."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, native

BOT, POINT = 0x10100000, 0x10110000


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class CoverVisibility(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('ai_BotCoverVisibility')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build ai_BotCoverVisibility first')

    def check(self, end, visible):
        def run(r):
            def probe():
                self.assertEqual(r.rr(3), BOT)
                r.tracecall('sight', r.rf(r.rr(4), 4), r.rf(r.rr(5), 4))
                return visible

            r.wf(BOT + 0x1b90, 4, 6, -2, 1, *end, 1)
            r.wf(POINT, 10, 20, 30, 1)
            r.at('IsPointVisible__10CBotObjectP8CVector3T1', probe)
            result = r.call('CoverPointHasVisibility__10CBotObjectRC8CVector3', BOT, POINT)
            self.assertEqual(r.rf(POINT, 4), (10, 20, 30, 1))
            return result, r.trace

        result = run(Run())
        self.assertEqual(result, run(Run(self.path)))
        return result

    def test_perpendicular_probe_with_height_difference(self):
        self.assertEqual(self.check((7, 11, -1), 1), (1, [('sight', (10, 20, 31, 1), (5, 23, 32, 1))]))

    def test_blocked_degenerate_edge(self):
        self.assertEqual(self.check((4, 6, -2), 0), (0, [('sight', (10, 20, 31, 1), (10, 20, 31, 1))]))
