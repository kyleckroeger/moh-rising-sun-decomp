"""Exercise the original and rebuilt bot targeting transitions with fixed clock and curve stubs."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native

BOT, ENEMY = 0x10100000, 0x10110000


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class BotAim(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('ai_Bot_Object')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build ai_Bot_Object first')

    def check(self, visible, start, now=8, skill=0.5):
        def run(r):
            def clock():
                self.assertEqual(r.rr(3), BOT)
                r.tracecall('clock')
                r.fw(1, now)

            def sample():
                self.assertEqual(r.rr(3), BOT + 7804)
                r.tracecall('sample', r.fr(1))
                r.fw(1, 4)

            r.wf(addr('g_ftAimOffsetFactor'), 2)
            r.wr(BOT + 6672, 0 if visible is None else ENEMY)
            r.wr(ENEMY, int(bool(visible)))
            r.wf(BOT + 6876, skill)
            r.wf(BOT + 7812, 9, start)
            r.at('GetClock__10CBotObject', clock)
            r.at('GetValue__6CGraphf', sample)
            r.call('UpdateTargetting__10CBotObject', BOT)
            return r.rf(BOT + 7812, 2), r.trace

        result = run(Run())
        self.assertEqual(result, run(Run(self.path)))
        return result

    def test_lost_enemy_and_visibility(self):
        self.assertEqual(self.check(None, 5), ((0, 5), []))
        for start in (0, 5):
            self.assertEqual(self.check(False, start), ((9, 0), [('clock',)]))

    def test_start_and_sample(self):
        self.assertEqual(self.check(True, 0, now=0), ((9, 0), [('clock',)]))
        self.assertEqual(self.check(True, 0), ((4, 8), [('clock',), ('sample', 0)]))

    def test_period_and_skill_floor(self):
        self.assertEqual(self.check(True, 4), ((4, 4), [('clock',), ('sample', 3)]))
        self.assertEqual(self.check(True, 2, skill=0.875),
                         ((1, 4), [('clock',), ('sample', 3.5)]))
