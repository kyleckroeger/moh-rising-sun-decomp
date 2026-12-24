"""Original/native PowerPC checks for Screen.cpp with stubbed graphics services."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

SCREEN, RENDER, VT, VP, CAMERA, DRAW = [0x10100000 + 65536 * i for i in range(6)]


@unittest.skipUnless(ppc.Uc, "Install Unicorn for PowerPC probes")
class GameCubeScreen(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def pair(self, unit, probe):
        path = native(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        result = probe(Run())
        self.assertEqual(result, probe(Run(path)))
        return result

    def test_camera_storage(self):
        def run(r):
            def init():
                r.wr(addr("_7CMatrix.s_ClassInit"), 1)
                r.tracecall("init")

            r.u.mem_write(SCREEN, bytes([0xa5]) * 960)
            r.wr(addr("_7CMatrix.s_ClassInit"), ready)
            r.at("InitClass__7CMatrix", init)
            trace(r, "GetSlot__7CMatrixUi", 2)
            name = "__11CScreenEAGL12EScreenWidth12EFrameFormat12EDepthFormat"
            r.call(name, SCREEN, 640, 2, 1)
            return r.trace, memory(r, SCREEN, 960), r.rf(SCREEN + 832, 6)

        for ready in (0, 1):
            calls, _, rect = self.pair("screen_eagl_ctor", run)
            self.assertEqual(rect, (0, 0, 640, 448, 640, 448))
            self.assertEqual(len(calls), 3 - ready)

    def test_safe_area(self):
        def run(r):
            r.wr(SCREEN + 12, w, h)
            r.call("SetupSafeArea__7CScreen", SCREEN)
            return r.rf(addr("_7CScreen.m_2dXScale"), 4)

        for w, h in [(512, 528), (640, 448), (641, 447), (720, 480), (720, 576)]:
            x, y, dx, dy = self.pair("screen_safe", run)
            self.assertAlmostEqual(x, (int(w - w * 0.03515625) - int(w * 0.03515625)) / w, places=6)
            self.assertGreater(y, 0.8)
            self.assertGreater(dx, 0)
            self.assertGreater(dy, 0)

    def test_matrix_cache(self):
        def run(r):
            def translate():
                r.tracecall("translation", r.rf(r.rr(4)))
                r.wf(r.rr(3), 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, -1, 1)

            r.at("BuildTrans__7CMatrixRC8CVector3", translate)
            r.wr(SCREEN + 12, 641, 449, 2, 1)
            for _ in range(2):
                self.assertEqual(r.call("GetTMViewToScreen__C7CScreen", SCREEN), SCREEN + 32)
            return r.trace, r.rf(SCREEN + 32, 16), r.rd(SCREEN + 96)

        calls, m, valid = self.pair("screen_matrix", run)
        self.assertEqual((calls, valid), ([("translation", (0, 0, -1))], 1))
        self.assertEqual((m[0], m[5], m[10], m[12], m[13]), (320, -224, -0x7fffff / 32, 2048, 2048))

    def test_wait(self):
        def run(r):
            r.wr(SCREEN + 116, RENDER)
            r.wr(RENDER + 12, VT)
            r.wr(addr("g_beginEndNestLevel"), 1)
            r.wr(0x802C1B5C, 100, swap)  # Screen.cpp's g_WaitFrameNum and g_bSwap.
            r.wr(addr("_7CScreen.m_sFrameNum"), 100)
            r.at("VIGetRetraceCount", lambda: 103)
            r.slot(VT, 8, lambda: r.tracecall("begin", r.rd(addr("g_beginEndNestLevel"))))
            r.slot(VT, 16, lambda: r.tracecall("end", r.rd(addr("g_beginEndNestLevel"))))
            return r.call("Wait__11CScreenEAGL", SCREEN), r.trace, r.rd(0x802C1B5C)

        for swap in (0, 1):
            result = self.pair("screen_eagl_wait", run)
            self.assertEqual(result, (3, [("end", 1), ("begin", 0)], 103) if swap else (1, [], 100))

    def test_viewport(self):
        def run(r):
            r.wr(SCREEN + 116, RENDER)
            r.wr(SCREEN + 24, 0)
            r.wf(VP, 10, 12, 640, 448, 630, 436)
            r.at("NewViewPort__Q24EAGL17RenderContextBase", lambda: view)
            r.at("SetBackgroundColour__Q24EAGL8ViewPortGQ24EAGL6Colour",
                 lambda: r.tracecall("clear", r.rd(r.rr(4))))
            r.at("SetGuardBandScale__Q24EAGL8ViewPortf", lambda: r.tracecall("guard", r.fr(1)))
            trace(r, "SetEnableModelSphereCull__Q24EAGL8ViewPorti", 2)
            r.at("SetShape__Q24EAGL8ViewPortffffff",
                 lambda: r.tracecall("shape", *(r.fr(i) for i in range(1, 7))))
            r.at("DWI_alloc", lambda: DRAW)
            ctor = "__16CDrawContextEAGLRC7CCameraRC9CViewportRC7CScreenPQ24EAGL8ViewPortf"
            r.at(ctor, lambda: draw)
            trace(r, "DeleteViewPort__Q24EAGL17RenderContextBasePQ24EAGL8ViewPort", 2)
            name = "NewDrawContext__C11CScreenEAGLRC7CCameraRC9CViewport"
            return r.call(name, SCREEN, CAMERA, VP), r.trace

        for view, draw in [(0, 0), (VP, 0), (VP, DRAW)]:
            result, calls = self.pair("screen_eagl_draw", run)
            self.assertEqual(result, draw)
            if view:
                self.assertIn(("shape", 10, 12, 630, 436, 0, 1), calls)
                self.assertEqual(calls[-1][0].startswith("DeleteViewPort"), not draw)
            else:
                self.assertEqual(calls, [])
