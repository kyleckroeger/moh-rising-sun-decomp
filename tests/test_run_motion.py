"""Isolated PowerPC checks for GR8E69 run velocity, cycle alignment and phase search."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, memory, native

OBJ, DATA, OUT, VTABLE = 0x10100000, 0x10110000, 0x10120000, 0x10130000
SEARCH = 'FindMatchTime__CQ28EAGLAnim12FnRunBlenderRCQ28EAGLAnim15MatchPhaseInputRf'
VELOCITY = 'EvalVel2D__Q28EAGLAnim12FnRunBlenderfPf'
ALIGN = 'AlignCycleBeginEnd__Q28EAGLAnim12FnRunBlenderi'


def search(r, angle, direction, length, samples):
    r.wr(OBJ, VTABLE)
    r.wf(OBJ + 40, 0.5)
    r.wf(OBJ + 64, 1, 3)
    r.wf(DATA, angle, direction, length)

    def phase():
        i = int(r.fr(1))
        r.tracecall('sample', r.fr(1))
        if samples:
            r.wf(r.rr(4), samples[i])
        return int(bool(samples))

    r.slot(VTABLE, 64, phase)
    ok = r.call(SEARCH, OBJ, DATA, OUT)
    return ok, r.rf(OUT, 1)[0], r.trace


def motion(r, time, state, cycle=None):
    # Two phase maps with cycles of ten and eight frames.
    r.wr(OBJ + 16, DATA, 0 if state == 'absent' else DATA + 32)
    r.wr(DATA, DATA + 8, DATA + 20)
    r.wr(DATA + 12, 11 << 16)
    r.wr(DATA + 24, 9 << 16)
    r.wr(OBJ + 32, 0 if state == 'lazy' else DATA + 40)
    r.wf(OBJ + 56, 0, 0, 1, 1, 1, 0, 0)
    r.wr(OBJ + 84, 2)
    r.wf(OBJ + 88, 0, 0, 0, 1)
    r.wr(OBJ + 104, int(state != 'init'))

    def blend():
        r.tracecall('blend', r.fr(1), r.fr(2), r.rr(4))
        return int(state != 'failed')

    def facing():
        r.tracecall('facing', r.fr(1), r.fr(2))
        r.wf(r.rr(4), *((1, 0) if r.fr(1) == 0 else (0, 1)))
        return 1

    r.at('SetWeight__Q28EAGLAnim12FnRunBlenderf', lambda: r.tracecall('weight', r.fr(1)))
    r.at('BlendVel__CQ28EAGLAnim12FnRunBlenderffPf', blend)
    r.at('BlendFacing__CQ28EAGLAnim12FnRunBlenderffPf', facing)
    r.at('AlignVel__CQ28EAGLAnim12FnRunBlenderPf', lambda: r.tracecall('align', r.rr(4)))
    r.at('sqrtf', r.sqrt)
    if cycle is None:
        r.fw(1, time)
        ok = r.call(VELOCITY, OBJ, OUT)
    else:
        r.call(ALIGN, OBJ, cycle)
        ok = None
    return ok, r.trace, memory(r, OBJ, 128)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class RunMotion(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('eagl_anim_fn_run_blender')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build eagl_anim_fn_run_blender first')

    def compare(self, fn, *args):
        r = Run(self.path)
        actual = fn(r, *args)
        self.assertEqual(actual, fn(Run(), *args))
        return actual, r

    def test_phase_crossing_plateau_and_fallback(self):
        cases = [(3, 1, 0, (0, 2, 6, 8), 1.25, 3),
                 (3, 1, 0, (3, 3, 5, 8), 0.5, 2),
                 (3, -1, 0, (0, 2, 4, 8), 1, 4),
                 (9, 1, 1.75, (0, 2, 6, 8), 1, 2),
                 (1, 1, 0, (), 0, 4)]
        for angle, direction, length, samples, expected, count in cases:
            result, _ = self.compare(search, angle, direction, length, samples)
            self.assertEqual(result, (1, expected, [('sample', i) for i in range(count)]))

    def test_velocity_wrap_and_failure(self):
        for time, state, first, second in [(10, 'ready', 0, 2), (-12.5, 'lazy', 7.5, 3.5),
                                           (22, 'ready', 2, 6), (2, 'failed', 2, 2), (7, 'absent', 0, 0)]:
            (ok, trace, _), r = self.compare(motion, time, state)
            self.assertEqual(r.rf(OBJ + 76, 1), (time,))
            self.assertEqual(ok, int(state not in ('failed', 'absent')))
            if state == 'absent':
                self.assertEqual(trace, [])
            else:
                self.assertIn(('blend', first, second, OUT), trace)
                self.assertEqual(('weight', 0) in trace, state == 'lazy')
                self.assertEqual(('align', OUT) in trace, bool(ok))

    def test_alignment_initialization_and_direction(self):
        (_, trace, _), r = self.compare(motion, 0, 'init', 7)
        self.assertEqual((trace, r.rd(OBJ + 84), r.rd(OBJ + 104)), ([], 0xffffffff, 1))
        for cycle in (0, 1, 2, 3):
            (_, trace, _), r = self.compare(motion, 0, 'ready', cycle)
            self.assertEqual(r.rd(OBJ + 84), cycle)
            if cycle == 2:
                self.assertEqual(trace, [])
            else:
                self.assertEqual(trace, [('facing', 0, 0), ('facing', 10, 8)])
                self.assertAlmostEqual(r.rf(OBJ + 92, 1)[0], (1 if cycle == 1 else -1) * 0.5**0.5)
