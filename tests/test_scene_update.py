"""Isolated PowerPC checks of the scene update, sweep and endpoint order."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

SCENE, A, B, C, D, VT, LIST, LINKS, PAIRS, OUT, EXCL, ITEMS, HITS = [
    0x10100000 + i * 0x10000 for i in range(13)
]
COMPARE = 'CmpExtents__FRCQ210ISceneNode7SExtentT0'
SWEEP = ('SweepExtents__FRQ23dwit4list1ZQ210ISceneNode7SExtent'
         'RQ23dwit8fast_vec1ZQ26CScene9UNodePairRQ23dwit8fast_vec1ZQ26CScene15SExclusionEntry')
UPDATE = 'Update__6CScenef'
LOCK = 'Lock__6CScene'
UNLOCK = 'Unlock__6CScene'
WARNING = 0x802C4D50


def sweep(r, excluded, enabled):
    # B begins before A, then leaves while A is still active. D has no collision ID.
    ids = {A: 4, B: 2, C: 7, D: -1}
    for node in ids:
        r.wr(node, VT)
    r.slot(VT, 232, lambda: ids[r.rr(3)])
    events = [(B, 1), (A, 1), (D, 1), (B, 0), (C, 1), (D, 0), (A, 0), (C, 0)]
    head = LIST + 16
    links = [LINKS + 24 * i for i in range(len(events))]
    r.wr(head, links[-1], links[0])
    for i, (node, begin) in enumerate(events):
        link = links[i]
        r.wr(link, links[i - 1] if i else head, (links + [head])[i + 1], node, begin)
        r.wf(link + 16, i)
    r.wr(PAIRS, OUT, 0, 0, 16, 0, 0)
    r.wr(EXCL, ITEMS, 0, int(excluded), 16, 0, 0)
    r.wr(ITEMS, A, B)
    r.wf(ITEMS + 8, 3)
    for lo, hi, order in [(2, 4, 3), (4, 7, 2 if enabled else 0)]:
        r.u.mem_write(addr('g_theCollisionTable') + hi * (hi + 1) // 2 + lo, bytes([order]))

    def key():
        a, b = sorted((r.rr(4), r.rr(5)))
        r.tracecall('key', a, b, r.fr(1))
        r.wr(r.rr(3), a, b)
        r.wf(r.rr(3) + 8, r.fr(1))
        return r.rr(3)

    r.at('__Q26CScene15SExclusionEntryPC10ISceneNodeT1f', key)
    trace(r, 'DWI_free', 1)
    r.call(SWEEP, LIST, PAIRS, EXCL)
    # Only the first nine bytes of a pair have known values.
    pairs = [(r.rd(p), r.rd(p + 4), memory(r, p + 8, 1)[0])
             for p in range(OUT, OUT + 16 * r.rd(PAIRS + 8), 16)]
    return pairs, r.trace


def update(r, dt, hits=False):
    # A and B are ordinary nodes. C and D are bullets. The sky box is separate.
    for node, nxt in ((A, B), (B, C), (C, D), (D, 0)):
        r.wr(node, VT)
        r.wr(node + 28, nxt)
    sky = A + 1024
    r.wr(sky, VT)
    r.wr(SCENE + 32, sky)
    r.wr(SCENE + 320, ITEMS, 8, 5)
    for i, value in enumerate((0, 0, 1, -1, 10)):
        r.wr(ITEMS + 12 * i, A, B + i)
        r.wf(ITEMS + 12 * i + 8, value)
    r.wr(WARNING, 1)
    r.at('GetNodesBegin__C6CScene', lambda: r.wr(r.rr(3), A))
    r.at('GetNodesEnd__C6CScene', lambda: r.wr(r.rr(3), 0))
    trace(r, LOCK, 1)
    trace(r, UNLOCK, 1)
    r.slot(VT, 448, lambda: r.rr(3) if r.rr(3) in (C, D) else 0)
    r.slot(VT, 272, lambda: A if r.rr(3) == A else 0)
    for slot, name in [(40, 'begin'), (48, 'ai'), (64, 'attempt'), (88, 'constrain'), (104, 'post')]:
        r.slot(VT, slot, lambda name=name: r.tracecall(name, r.rr(3), r.fr(1)))
    for slot, name in [(56, 'commitAI'), (96, 'commit'), (552, 'halt')]:
        r.slot(VT, slot, lambda name=name: r.tracecall(name, r.rr(3)))
    r.slot(VT, 80, lambda: r.tracecall('hit', r.rr(3), r.rr(4)))

    def detect(name, records):
        r.tracecall(name, r.fr(1))
        r.wr(SCENE + 304, len(records) if hits else 0, 8, HITS)
        for i, (first, second, time) in enumerate(records):
            r.wr(HITS + i * 36, first, second)
            r.wf(HITS + i * 36 + 8, time)
        return int(hits)

    r.at('DetectSlowCollisions__6CScenef', lambda: detect('slow', [(A, B, 0.25)]))
    r.at('DetectFastCollisions__6CScenef',
         lambda: detect('fast', [(C, B, 0.25), (C, D, 0.75), (A, D, 0.5)]))
    r.fw(1, dt)
    r.call(UPDATE, SCENE)
    timers = [(r.rd(p + 4), r.rf(p + 8, 1)[0]) for p in range(ITEMS, ITEMS + 12 * r.rd(SCENE + 328), 12)]
    return r.trace, timers, r.rd(WARNING)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SceneUpdate(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('scene_SceneUpdate')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build scene_SceneUpdate first')

    def check(self, run, *args):
        original = run(Run(), *args)
        self.assertEqual(original, run(Run(self.path), *args))
        return original

    def test_extent_order(self):
        def run(r):
            result = []
            for x, y, begin_x, begin_y in [(-1, 0, 0, 1), (2, 1, 1, 0), (1, 1, 1, 0),
                                           (1, 1, 0, 1), (1, 1, 1, 1), (1, 1, 0, 0)]:
                r.wr(A, C, begin_x)
                r.wf(A + 8, x)
                r.wr(B, D, begin_y)
                r.wf(B + 8, y)
                result.append(r.call(COMPARE, A, B))
            return result

        self.assertEqual(self.check(run), [1, 0, 1, 0, 0, 0])

    def test_active_set_and_exclusions(self):
        for excluded in (False, True):
            for enabled in (False, True):
                pairs, calls = self.check(sweep, excluded, enabled)
                self.assertEqual(pairs, ([] if excluded else [(A, B, 3)]) + ([(A, C, 2)] if enabled else []))
                self.assertEqual(calls, [('key', A, B, 0)] + ([('key', A, C, 0)] if enabled else []))

    def test_zero_and_short_steps(self):
        calls, timers, warning = self.check(update, 0)
        self.assertEqual((calls, len(timers), warning), ([], 5, 1))
        calls, timers, warning = self.check(update, 1 / 128)
        self.assertEqual(warning, 0)
        self.assertEqual([c for c in calls if c[0] == 'halt'], [('halt', A)])
        self.assertEqual([c for c in calls if c[0] == 'attempt'], [('attempt', n, 0) for n in (A, B, C, D)])
        self.assertFalse(any(c[0] in ('slow', 'fast', 'post') for c in calls))

    def test_slices_and_timers(self):
        for dt, slices in [(1 / 64, [1 / 64]), (1 + 1 / 128, [1]), (2.5, [1, 1, 0.5]), (8, [1] * 6)]:
            calls, timers, warning = self.check(update, dt)
            t = min(dt, 6)
            self.assertEqual(warning, 1)
            self.assertEqual(timers, [(B + 2, max(0, 1 - int(t))), (B + 3, -1), (B + 4, 10 - int(t))])
            self.assertEqual([c for c in calls if c[0] == 'slow'], [('slow', x) for x in slices])
            self.assertEqual([c for c in calls if c[0] == 'fast'], [('fast', t)])
            self.assertIn(('begin', A + 1024, t), calls)
            self.assertEqual([c for c in calls if c[0] == 'post'], [('post', A, t), ('post', B, t)])
            self.assertEqual([c[0] for c in calls if c[0] in (LOCK, UNLOCK)], [LOCK, UNLOCK] * (3 + len(slices)))

    def test_collision_callbacks(self):
        calls, _, _ = self.check(update, 1, True)
        self.assertEqual([c for c in calls if c[0] == 'hit'],
                         [('hit', A, HITS), ('hit', B, HITS), ('hit', C, HITS), ('hit', D, HITS + 72)])
        self.assertEqual([c for c in calls if c[0] == 'attempt'],
                         [('attempt', A, 1), ('attempt', B, 1), ('attempt', C, 1), ('attempt', D, 1),
                          ('attempt', C, 0.25), ('attempt', D, 0.5)])


if __name__ == '__main__':
    unittest.main()
