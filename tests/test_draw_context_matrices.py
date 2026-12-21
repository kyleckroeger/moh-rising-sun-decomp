"""PowerPC checks for the draw-context, camera and light axis fragments.

Stub matrix initialization, viewport/screen accessors and axis construction.
Use exact small integer operands so all expected matrix products are representable.
"""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

CTX, CAM, VP, SCREEN, TABLE = (0x10100000 + i * 0x10000 for i in range(5))
CTOR = '__12CDrawContextRC7CCameraRC9CViewportRC7CScreen'
INIT = '_7CMatrix.s_ClassInit'


def matrix(seed):
    return tuple(((i * i + seed * i + seed) % 9) - 4 for i in range(16))


def product(a, b):
    return tuple(sum(a[4 * row + k] * b[4 * k + col] for k in range(4))
                 for row in range(4) for col in range(4))


def machine(path, initialized):
    r = Run(path)
    r.wr(addr(INIT), initialized)

    def initialize():
        r.tracecall('init')
        r.wr(addr(INIT), 1)

    r.at('InitClass__7CMatrix', initialize)
    return r


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class DrawContextMatrices(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.context = native('draw_context_matrices')
        cls.angles = native('camera_angles')
        if not all((path/'compiled.elf').exists() for path in (cls.context, cls.angles)):
            raise unittest.SkipTest('Build the draw context and camera units first')
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def context_case(self, path, initialized):
        r = machine(path, initialized)
        r.u.mem_write(CTX, b'\xa5' * 552)
        r.wr(SCREEN + 100, TABLE)
        r.at('GetTMClipToView__C9CViewport', lambda: r.rr(3) + 32)
        r.slot(TABLE, 80, lambda: r.rr(3) + 32)
        for i, base in enumerate((CAM + 144, CAM + 208, VP + 32, SCREEN + 32)):
            r.wf(base, *matrix(i))
        r.call(CTOR, CTX, CAM, VP, SCREEN)
        self.assertEqual(len(r.trace), 1 - initialized)
        self.assertEqual(r.rd(CTX + 0xf4), 0xa5a5a5a5)
        self.assertEqual(r.rd(CTX + 0xf0), 0)
        self.assertEqual(r.rd(CTX + 0xf8), 0)
        a = product(matrix(0), matrix(1))
        b = product(matrix(2), matrix(3))
        self.assertEqual(r.rf(CTX, 48), a + b + product(a, b))
        before = memory(r, CTX, 552)

        # SetCamera only replaces the first product. SetViewport updates both remaining ones.
        r.wf(CAM + 144, *matrix(5))
        r.call('SetCamera__12CDrawContextR7CCamera', CTX, CAM)
        updated = product(matrix(5), matrix(1))
        self.assertEqual(r.rf(CTX, 48), updated + b + product(a, b))
        r.wf(VP + 32, *matrix(7))
        r.call('SetViewport__12CDrawContextR9CViewport', CTX, VP)
        new_view = product(matrix(7), matrix(3))
        self.assertEqual(r.rf(CTX, 48), updated + new_view + product(updated, new_view))
        return before, memory(r, CTX, 552)

    def test_context(self):
        for initialized in (0, 1):
            self.assertEqual(self.context_case(None, initialized), self.context_case(self.context, initialized))

    def angle_case(self, path, method, axis, initialized, light=False):
        r = machine(path, initialized)
        original = matrix(4)[:12] + (17, -19, 23, 1)
        rotation = (0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)
        matrix_offset = 64 if light else 80
        r.wf(CAM + matrix_offset, *original)
        r.wr(CAM + 340, 1, 1, 1)

        def build():
            r.tracecall('axis', r.rf(r.rr(4), 4), r.fr(1))
            r.wf(r.rr(3), *rotation)

        r.at('BuildRot__7CMatrixRC8CVector3f', build)
        r.fw(1, 0.75)
        r.call(method + ('__6CLightf' if light else '__7CCameraf'), CAM)
        self.assertEqual(r.trace[-1], ('axis', axis + (1,), -0.75))
        self.assertEqual(r.rf(CAM + matrix_offset, 16), product(rotation, original))
        flags = [r.rd(CAM + offset) for offset in (340, 344, 348)]
        self.assertEqual(flags, [1, 1, 1] if light else [0, 1, 0])
        self.assertEqual(r.rf(addr('_7CMatrix.s_TempMat') + 48, 3), (0, 0, 0))
        return r.trace, memory(r, CAM, 0x2b0)

    def test_rotations(self):
        lights = native('light_transforms')
        if not (lights / 'compiled.elf').exists():
            self.skipTest('Build light_transforms first')
        for method, axis in (('Pitch', (1, 0, 0)), ('Roll', (0, 1, 0)), ('Yaw', (0, 0, 1))):
            for initialized in (0, 1):
                for light, path in ((False, self.angles), (True, lights)):
                    with self.subTest(method=method, initialized=initialized, light=light):
                        case = method, axis, initialized, light
                        self.assertEqual(self.angle_case(None, *case), self.angle_case(path, *case))
