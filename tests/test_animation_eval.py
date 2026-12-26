"""Compare raw-pose frame selection and cursor movement on the pinned image and native build."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native

EVAL = 'Eval__Q28EAGLAnim14RawPoseChannelfPfbPCQ28EAGLAnim8BoneMask'
FRAME = 'EvalFrame__Q28EAGLAnim14RawPoseChanneliPfPCQ28EAGLAnim8BoneMask'
OBJ, OUTPUT, MASK = 0x10100000, 0x10110000, 0x10120000
DATA = OBJ + 16 + 2 * 6 * 4


def exercise(r, time, interp, mask):
    # Three bones and three frames, each containing a quaternion and two triples.
    r.wr(OBJ + 4, 6, 10, 3)
    sig = []
    for name, width in [('QuatF4', 4), ('TranF3', 3), ('EulF3', 3)]:
        symbol = name + 'Interp__8EAGLAnimfRPfT2Pf'
        sig.extend([1, addr(symbol)])

        def advance(label=name, size=width):
            a, b = r.rr(3), r.rr(4)
            r.tracecall(label, r.fr(1), r.rd(a), r.rd(b), r.rr(5))
            r.wr(a, r.rd(a) + size * 4)
            r.wr(b, r.rd(b) + size * 4)

        r.at(symbol, advance)
    r.wr(OBJ + 16 + 6 * 4, *sig)
    if mask is not None:
        r.wr(MASK, mask)
    r.at(FRAME, lambda: r.tracecall('frame', r.rr(3), r.rr(4), r.rr(5), r.rr(6)))
    r.fw(1, time)
    r.call(EVAL, OBJ, OUTPUT, int(interp), MASK if mask is not None else 0)
    return r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class RawPoseEvaluation(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.path = native('eagl_anim_RawPoseChannel')
        if not (cls.path / 'compiled.elf').exists():
            raise unittest.SkipTest('Build eagl_anim_RawPoseChannel first')

    def check_case(self, time, interp, mask, expected):
        self.assertEqual(exercise(Run(), time, interp, mask), expected)
        self.assertEqual(exercise(Run(self.path), time, interp, mask), expected)

    def test_frame_selection(self):
        for time, interp, frame in [(-1.5, True, 0), (1, True, 1), (2, True, 2),
                                    (5.25, True, 2), (1.75, False, 1)]:
            self.check_case(time, interp, 3, [('frame', OBJ, frame, OUTPUT, MASK)])

    def test_interpolation_cursors(self):
        for time, base, t in [(-0.25, DATA, -0.25), (1.5, DATA + 40, 0.5)]:
            calls = [('QuatF4', t, base, base + 40, OUTPUT + 16),
                     ('TranF3', t, base + 16, base + 56, OUTPUT + 64),
                     ('EulF3', t, base + 28, base + 68, OUTPUT + 112)]
            for mask in (None, 0, 4, 5, 7):
                selected = [x for i, x in enumerate(calls) if mask is None or mask & (1 << i)]
                self.check_case(time, True, mask, selected)
