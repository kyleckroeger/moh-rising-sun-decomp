"""PowerPC checks for thrown weapon models and projectile tracers.

Camera queries, matrix operations, fiber endpoints and draw calls use stubs.
The tests exercise dispatch and vertex construction without rendering a frame.
"""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, PLAYER, CTX, CAM, MESH, VT, DATA, INFO = [0x10100000 + 0x10000 * i for i in range(8)]
IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)

@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class BulletDrawing(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, execute):
        directory = native(unit)
        if not (directory / 'compiled.elf').is_file():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(execute(Run()), execute(Run(directory)))

    def test_thrown_model_and_initial_visibility(self):
        def execute(r):
            r.wr(OBJ + 196, kind, INFO)
            r.wr(OBJ + 224, PLAYER)
            r.wr(PLAYER, VT)
            r.wr(PLAYER + 4312, 1)
            r.wr(CTX + 276, CAM)
            r.wr(CAM + 24, int(case not in ('other', 'older', 'single')))
            r.wr(addr('g_bInMultiplayerMode'), int(case != 'single'))
            r.slot(VT, 368, lambda: PLAYER)
            r.wf(OBJ + 176, 57 if case == 'older' else 59)
            r.u.mem_write(INFO + 100, (60).to_bytes(2, "big"))
            r.wf(OBJ + 368, 1, 2, 3)
            r.wf(OBJ + 112, *IDENTITY)
            r.wr(addr('_7CMatrix.s_ClassInit'), 1)
            for i, name in enumerate(('Grenade', 'StickGrenade', 'Wrench', 'Knife', 'Bazooka')):
                r.wr(addr('g_pStaticObject' + name), DATA + 256 * i)
                r.wr(DATA + 256 * i + 76, MESH + 256 * i if case != 'missing' else 0)
                r.wr(MESH + 256 * i + 24, VT + 0x400)
            r.slot(VT + 0x400, 32, lambda: r.tracecall('draw', r.rr(3), r.rf(r.rd(CTX + 192), 16),
                                                      *(r.rr(i) for i in range(5, 9))))
            r.at('DebugMsg__FPCce', lambda: r.tracecall('warning', r.rr(4)))
            r.at('BuildRotX__7CMatrixf', lambda: r.wf(r.rr(3), *IDENTITY))
            r.at('SetPos__7CMatrixRC8CVector3', lambda: r.wf(r.rr(3) + 48, *r.rf(r.rr(4))))
            r.at('BuildRot__7CMatrixRC8CVector3f', lambda: r.tracecall('rotate', r.rf(r.rr(4)), r.fr(1)))
            r.at('__as__7CMatrixRC7CMatrix', lambda: r.rr(3))
            r.at('Multiply__7CMatrixRC7CMatrixT1', lambda: None)
            r.call('Draw__13CThrownBulletR12CDrawContext', OBJ, CTX)
            if case == 'unknown':
                self.assertEqual(r.trace, [('warning', kind)])
            elif case == 'other':
                self.assertFalse(r.trace)
            elif case == 'missing':
                self.assertFalse(any(step[0] == 'draw' for step in r.trace))
            else:
                self.assertIn(('draw', MESH + 256 * index, IDENTITY, 0, 3, 4, 9), r.trace)
            return r.trace

        for kind, case, index in [(1, 'own', 0), (2, 'single', 1), (7, 'older', 2),
                                  (4, 'own', 3), (11, 'own', 4), (5, 'other', 0),
                                  (6, 'missing', 4), (3, 'unknown', None)]:
            with self.subTest(kind=kind, case=case):
                self.check('thrown_bullet_tail', execute)

    def test_tracer_strip(self):
        def execute(r):
            r.wr(DATA, 0 if case == 'null' else OBJ)
            r.wr(CTX + 212, 0 if case == 'camera' else CAM)
            r.wr(CAM, VT)
            r.wr(OBJ + 200, INFO)
            r.wf(INFO + 84, 0 if case == 'hidden' else 2)
            r.wf(OBJ + 252, 4, 0.25)
            r.wr(OBJ + 268, 0x10000000 if case == 'ahead' else 0)
            r.wr(addr('g_pTracerRenderer'), MESH)
            r.wr(addr('g_TracerColor'), 0x11223344)
            r.slot(VT, 192, lambda: r.wf(r.rr(4), 0 if case == 'parallel' else 1, 1, 0))
            r.slot(VT, 200, lambda: r.tracecall('up') or r.wf(r.rr(4), 0, 0, 1))
            length = {'short': 0.005, 'limited': 1}.get(case, 10)
            r.at('GetStart__C9CVolFiber', lambda: r.wf(r.rr(3), 1, 2, 3, 1))
            r.at('GetEnd__C9CVolFiber', lambda: r.wf(r.rr(3), 1, 2 + length, 3, 1))
            r.at('sqrtf', r.sqrt)
            r.at('Begin__Q24EAGL12DrawTexturedQ24EAGL13PrimitiveType',
                 lambda: r.tracecall('begin', r.rr(4)))
            r.at('AddVertex__Q24EAGL12DrawTexturedRC6COORD3RCQ24EAGL6ColourRC6COORD2',
                 lambda: r.tracecall('vertex', r.rf(r.rr(4)), r.rd(r.rr(5)), r.rf(r.rr(6), 2)))
            r.at('End__Q24EAGL12DrawTextured', lambda: r.tracecall('end'))
            r.at('InternalFlush__Q24EAGL12DrawTextured', lambda: r.tracecall('flush'))
            r.call('ExecuteDraw__17CProjectileBulletR12CDrawContextPPv', CTX, DATA)
            if case in ('short', 'null', 'camera', 'hidden'):
                self.assertFalse(r.trace)
            else:
                self.assertIn(('begin', 152), r.trace)
                self.assertEqual(('up',) in r.trace, case == 'parallel')
                self.assertEqual([event[3] for event in r.trace if event[0] == 'vertex'],
                                 [(0, 0), (0, 1), (1, 0), (1, 1)])
                self.assertEqual(r.trace[-2:], [('end',), ('flush',)])
            return r.trace, memory(r, addr('v.7445'), 132)

        for case in ('null', 'camera', 'hidden', 'short', 'normal', 'ahead', 'limited', 'parallel'):
            with self.subTest(case=case):
                self.check('projectile_tracer', execute)
