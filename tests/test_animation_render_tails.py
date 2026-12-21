"""Isolated PowerPC checks for the character and rendering fragments.

Each candidate runs with the same fixtures as GR8E69. Calls outside a fragment
are stubbed. These tests do not run a full scene or render a frame.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run


OBJ, OTHER, DATA, VT = (0x10020000 + i * 0x10000 for i in range(4))


def sym(name):
    return ppc.symbols[name]["address"]


def words(r, a, count):
    return tuple(r.rd(a + 4 * i) for i in range(count))


def matrix_state(r, ready):
    flag = sym("_7CMatrix.s_ClassInit")
    r.wr(flag, ready)

    def init():
        r.tracecall("init")
        r.wr(flag, 1)

    r.at("InitClass__7CMatrix", init)


def jaw(r, timer, cycles, count, delay, motion, elapsed):
    r.wf(OBJ, 1, 3, 2, 1, 4)
    r.wr(OBJ + 20, cycles, count)
    r.wf(OBJ + 28, 0.25, 0.75)
    r.wf(OBJ + 44, timer, -10, 2)
    r.wr(OBJ + 56, delay, motion)

    def sine():
        r.tracecall("sin", r.fr(1))
        r.fw(1, math.sin(r.fr(1)))

    r.at("sinf", sine)
    r.fw(1, elapsed)
    r.call("Update__14CJawControllerf", OBJ)
    return r.rf(OBJ, 2), words(r, OBJ + 20, 2), r.rf(OBJ + 44, 2), r.rd(OBJ + 56), r.trace


def sky(r, present):
    matrix_state(r, present)
    r.wr(OTHER + 100, VT)
    r.slot(VT, 48, lambda: r.tracecall("clear", r.rr(3), r.rr(4)), 8)
    r.at("GetSlot__7CMatrixUi", lambda: r.tracecall("slot", r.rr(3), r.rr(4)))
    r.wr(DATA + 8, DATA + 32)
    for i in range(1, 5):
        r.wr(DATA + 32 + i * 4, DATA + 64 + i * 16)
    r.wr(DATA + 88, DATA + 256 if present else 0)
    for i, component in enumerate((1, -3.5, 0.25), 2):
        r.wf(DATA + 72 + 16 * i, component)

    def find():
        r.tracecall("find", r.rr(3), r.rr(4))
        return DATA

    def load():
        r.tracecall("load", r.rr(3), r.rr(4))
        return DATA + 512

    r.at("TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_", find)
    r.at("TLT_LoadFileFromLevelBigFile__FPCcPi", load)
    r.at("DebugMsg__FPCce", lambda: r.tracecall("debug", r.text(r.rr(3))))
    r.at("SetPos__7CMatrixRC8CVector3", lambda: r.tracecall("pos", r.rr(3), r.rf(r.rr(4), 4)))
    r.at("Init__11CStaticMeshPvb", lambda: r.tracecall("mesh", r.rr(3), r.rr(4), r.rr(5)))
    r.at("SetAllShapesClamped__11CStaticMesh", lambda: r.tracecall("clamp", r.rr(3)))
    r.call("__7CSkyBoxR7CScreen", OBJ, OTHER)
    return r.trace, words(r, OBJ, 23)


def release_stubs(r):
    r.wr(OTHER, 1, VT)
    r.wr(OTHER + 16, 3, VT)
    r.slot(VT, 8, lambda: r.tracecall("release", r.rr(3), r.rr(4)), 4)
    r.at("__builtin_delete", lambda: r.tracecall("free", r.rr(3)))
    r.at("__builtin_vec_delete", lambda: r.tracecall("array", r.rr(3)))


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class CharacterAndRender(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, run, *args):
        if (ROOT / "config/GR8E69" / (unit + ".json")).exists():
            path = ROOT / "build/reconstruction/units" / unit
        else:
            path = ROOT / "build/comparisons" / ("compare_" + unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("requires local build of " + unit)
        expected = ppc.normalized(run(Run(), *args))
        self.assertEqual(ppc.normalized(run(Run(path), *args)), expected)
        return expected

    def test_jaw(self):
        for timer in (0, 0.5, 1, 2, 3, 4):
            result = self.check("jaw_controller_update", jaw, timer, 2, 2, 0, 2, 0)
            if timer == 0:
                self.assertEqual(result[:3], ((1, 3), (1, 2), (7, 0.25)))
            if timer == 1:
                self.assertEqual(result[2], (1, 0.75))
        for motion in (1, 2, 4):
            self.check("jaw_controller_update", jaw, 0.01, 0, 2, 0, motion, 1)
        self.assertEqual(self.check("jaw_controller_update", jaw, 0.01, 0, 1, 1, 0, 1)[3], 0)
        self.assertEqual(self.check("jaw_controller_update", jaw, 0, 0, 0, 1, 0, 1)[4], ())

    def test_skybox_clear_and_mesh(self):
        for present in (False, True):
            trace, fields = self.check("skybox_ctor", sky, present)
            self.assertEqual(fields[14:16], (OTHER, present))
            self.assertIn(("clear", OTHER + 8, not present), trace)
            self.assertEqual(fields[17:19], (not present, not present))
            if present:
                self.assertIn(("pos", OBJ + 96, (1, -3.5, 0.25, 1)), trace)
                self.assertEqual(trace[-1], ("clamp", OBJ + 64))

    def test_camera_copy(self):
        def copy(r, ready):
            matrix_state(r, ready)
            r.u.mem_write(OBJ, b"\xcc" * 704)
            r.wf(OTHER + 56, 0.5, 256, 1, -1)
            r.wr(OTHER + 336, 5)
            r.at("__as__7CMatrixRC7CMatrix", lambda: r.tracecall("copy", r.rr(3), r.rr(4)))
            r.call("__7CCameraRC7CCamera", OBJ, OTHER)
            return r.trace, words(r, OBJ, 176)

        for ready in (False, True):
            trace, fields = self.check("camera_copy", copy, ready)
            self.assertEqual(len(trace), 3 if ready else 4)
            self.assertEqual(fields[84:89], (5, 0, 0, 0xCCCCCCCC, 1))
            self.assertEqual(fields[95:172:8], (0x3F800000,) * 10)
            self.assertEqual(fields[172], 0)

    def test_mesh_particle_vectors(self):
        def copy(r):
            r.wf(OTHER, *range(28))
            r.call("__12MeshParticleRC12MeshParticle", OBJ, OTHER)
            return r.rf(OBJ, 28)

        expected = list(range(28))
        for component in (3, 7, 19, 23):
            expected[component] = 1
        self.assertEqual(self.check("meshparticle_copy", copy), tuple(expected))

    def test_animated_player_lifetime(self):
        def lifetime(r):
            matrix_state(r, False)
            r.wr(OBJ + 0x1610, -1)
            r.at("__14CSoldierObject", lambda: r.tracecall("base", r.rr(3)))
            r.at("_._14CSoldierObject", lambda: r.tracecall("destroy", r.rr(3), r.rr(4)))
            r.call("__15CAnimatedPlayer", OBJ)
            tables = tuple(r.rd(OBJ + offs) for offs in (0, 56, 64))
            r.call("_._15CAnimatedPlayer", OBJ, 3)
            return tables, r.rd(OBJ + 0x1610), r.trace

        tables, player, trace = self.check("animplayer_lifetime", lifetime)
        self.assertEqual(tables[0], sym("_vt.15CAnimatedPlayer"))
        self.assertEqual(player, 0)
        self.assertEqual(trace, (("base", OBJ), ("init",), ("destroy", OBJ, 0)))

    def test_animated_mesh_release(self):
        def destroy(r):
            release_stubs(r)
            r.wr(OBJ + 28, DATA, 3)
            r.wr(DATA, DATA + 128, 0, DATA + 256)
            r.wr(DATA + 128 + 40, OTHER, OTHER + 16)
            r.wr(DATA + 256 + 40, OTHER + 16, 0)
            r.at("_._11CStaticMesh", lambda: r.tracecall("base", r.rr(3), r.rr(4)))
            r.call("_._15CStaticAnimMesh", OBJ, 3)
            return r.trace, r.rd(OTHER + 16)

        trace, refs = self.check("mesh_anim_dtor", destroy)
        self.assertEqual(trace, (("release", OTHER + 4, 3), ("free", DATA + 128),
                                 ("free", DATA + 256), ("array", DATA), ("base", OBJ, 3)))
        self.assertEqual(refs, 1)

    def test_draw_queue_release(self):
        def destroy(r, name, mode):
            release_stubs(r)
            for i in (0, 4, 12):
                start = DATA + 1024 * i
                r.wr(OBJ + 288 + 20 * i, start, start + 192, start + 288)
            r.wr(OBJ + 564, OTHER)
            r.call(name, OBJ, mode)
            return r.trace, r.rd(OBJ + 548), r.rd(OBJ + 564)

        for mode in (0, 3):
            for unit, name in (("draw_context_dtor", "_._12CDrawContext"),
                               ("draw_context_eagl_dtor", "_._16CDrawContextEAGL")):
                trace, table, viewport = self.check(unit, destroy, name, mode)
                self.assertEqual(table, sym("_vt.12CDrawContext"))
                self.assertEqual(viewport, OTHER if unit == "draw_context_dtor" else 0)
                self.assertEqual(trace[:3], tuple(("free", DATA + i * 1024) for i in (12, 4, 0)))
                self.assertEqual(len(trace), 4 if mode else 3)

    def test_reference_owners(self):
        def destroy(r, name, first):
            release_stubs(r)
            r.wr(OBJ + first, OTHER)
            if first == 16:
                r.at("_._9IObserver", lambda: r.tracecall("observer", r.rr(3), r.rr(4)))
                r.at("_._8ISubject", lambda: r.tracecall("subject", r.rr(3), r.rr(4)))
            if first == 72:
                r.wr(OBJ + 76, 0, OTHER + 16)
            r.call(name, OBJ, 3)
            return r.trace, r.rd(OTHER), r.rd(OTHER + 16)

        for unit, name, first in (
            ("character_task_dtor", "_._Q34EALA9Character4Task", 16),
            ("character_partition_dtor", "_._Q44EALA9Character8Skeleton9Partition", 0),
            ("scene_animdef_dtor", "_._11CAnimObjDef", 72),
        ):
            trace, refs, other = self.check(unit, destroy, name, first)
            self.assertEqual(trace[-1], ("free", OBJ))
            self.assertEqual((refs, other), (0, 2 if first == 72 else 3))
            self.assertIn(("release", OTHER + 4, 3), trace)
            if first == 16:
                self.assertEqual(trace[0], ("observer", OBJ + 24, 2))
                self.assertEqual(trace[-2], ("subject", OBJ + 8, 0))

    def test_deleting_flags(self):
        def destroy(r, suffix, offset, deleting):
            release_stubs(r)
            r.call("_._" + suffix, OBJ, deleting)
            return r.trace, r.rd(OBJ + offset)

        for unit, suffix, offset in (
            ("scene_visitor_dtor", "Q23dwit8IVisitor1Z10ISceneNode", 0),
            ("eala_resource_dtor", "Q24EALA8Resource", 4),
            ("eagl_fn_anim_super_dtor", "Q28EAGLAnim11FnAnimSuper", 0),
        ):
            for mode in (2, 3):
                trace, table = self.check(unit, destroy, suffix, offset, mode)
                self.assertEqual(trace, (("free", OBJ),) if mode == 3 else ())
                self.assertEqual(table, sym("_vt." + suffix))

    def test_mesh_slot(self):
        def lookup(r, kind):
            r.wr(OBJ, kind)
            return r.call("ptr__14CAnyStaticMesh", OBJ)

        for kind in (-2, -1, 0, 1):
            self.assertEqual(self.check("scene_static_mesh_ptr", lookup, kind), 0 if kind < 0 else OBJ + 4)

    def test_shape_postfix(self):
        def convert(r, name):
            def last():
                offset = r.text(r.rr(3)).rfind(chr(r.rr(4)))
                return r.rr(3) + offset if offset >= 0 else 0

            def copy():
                r.u.mem_write(r.rr(3), bytes(r.u.mem_read(r.rr(4), r.rr(5))))
                return r.rr(3)

            r.u.mem_write(OBJ, name.encode() + bytes(8))
            r.at("strrchr", last)
            r.at("strncpy", copy)
            r.call("_ConvertShapeNamePostfixForPlatform__FPc", OBJ)
            return r.text(OBJ)

        for name, out in (("base", "base"), ("base.alt.dds", "base.alt.gsh"),
                          ("base.longer", "base.gshger")):
            self.assertEqual(self.check("bullet_shape_postfix", convert, name), out)

    def test_gc_buffer_free(self):
        def release(r):
            callback = r.callback(0x80001000, lambda: r.tracecall("free", r.rr(3), r.rr(4)))
            r.wr(sym("_12EAGLInternal.EAGLFree"), callback)
            r.call("__dl__Q24EAGL8GCBufferPvUi", OBJ, 16)
            return r.trace

        self.assertEqual(self.check("eagl_gc_buffer_delete", release), (("free", OBJ, 16),))

    def test_movie_clock(self):
        def update(r, speed):
            def now():
                r.rw(4, 17)
                return 6

            r.at("OSGetTime", now)
            r.wr(OBJ, 5, -8, 0, -1, speed)
            r.call("Update__Q24RCMP11AV_MS_TIMER", OBJ)
            return words(r, OBJ, 5)

        for speed in (0, 2048, 4096, 8192):
            elapsed = 0xFFFFFFFF + ((25 * speed) >> 12)
            self.assertEqual(self.check("ea_av_timer_update", update, speed),
                             (6, 17, elapsed >> 32, elapsed & 0xFFFFFFFF, speed))
