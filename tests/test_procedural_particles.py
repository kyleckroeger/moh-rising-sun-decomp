"""Paired GR8E69 PowerPC tests for procedural particles with engine calls stubbed."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJECT, DEF, VT, DATA, STORAGE = [0x10100000 + i * 0x10000 for i in range(5)]
SYSTEM = "15CParticleSystem"


def particle_symbols():
    """All global addresses, and those of particlesystem.cpp's own statics: other files have some of the same names."""
    shared, own, inside = {}, {}, False
    for s in ppc.original.symbols():
        if s["type"] == 4:
            inside = s["name"] == "particlesystem.cpp"
        elif s["section"] and s["name"] and s["binding"]:
            shared[s["name"]] = s["address"]
        elif s["section"] and s["name"] and inside:
            own[s["name"]] = s["address"]
    return {**shared, **own}


@unittest.skipUnless(ppc.Uc, "Install Unicorn to run PowerPC checks")
class ProceduralParticles(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, unit, run):
        path = native(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        expected = run(Run())
        self.assertEqual(expected, run(Run(path)))
        return expected

    def test_system_creation(self):
        def run(r):
            r.wr(DEF + 4, DATA, VT)
            r.wr(DATA + 8, DATA + 32)
            r.wr(DATA + 36, DATA + 64)
            r.wr(DATA + 72, 7)
            r.slot(VT, 40, lambda: DEF)
            r.slot(VT, 712, lambda: r.tracecall("init", r.rr(3), r.rr(4)))

            def construct():
                r.wr(r.rr(3), VT)
                return r.rr(3)

            trace(r, "AllocSystem__" + SYSTEM + "i", 1, storage)
            trace(r, "__nw__" + SYSTEM + "UiPv", 2, storage)
            r.at("__" + SYSTEM, construct)
            return r.call("Create__" + SYSTEM + "P12CParticleDef", DEF), r.trace

        for storage in (0, OBJECT):
            expected = [("AllocSystem__" + SYSTEM + "i", 7)]
            if storage:
                expected += [("__nw__" + SYSTEM + "UiPv", 384, OBJECT), ("init", OBJECT, DEF)]
            self.assertEqual(self.compare("particlesystem", run), (storage, expected))

    def test_init_class(self):
        glob = particle_symbols()

        def run(r):
            r.wr(glob["_7CScreen.m_sWidth"], 641)
            r.wr(glob["_7CScreen.m_sHeight"], 479)
            r.u.mem_write(STORAGE, b"\xa5" * (128 * 400))

            def allocate():
                r.tracecall(r.text(r.rr(3)), r.rr(4), r.rr(5))
                return STORAGE

            r.at("DWI_alloc", allocate)
            trace(r, "Init__Q24EAGL12DrawTextured", 1)
            r.call("InitClass__" + SYSTEM + "P7CScreenP6CScene", OBJECT, DATA)
            pool = glob["g_particleSystemList"]
            state = tuple(r.rd(glob[n]) for n in ("g_bReady", "g_pScreen", "g_pScene"))
            scales = tuple(r.rf(glob[n], 1)[0] for n in ("g_WidthScale", "g_HeightScale"))
            return (r.trace, state, scales, tuple(r.rd(pool + i) for i in range(0, 20, 4)),
                    memory(r, STORAGE, 128 * 400))

        calls, state, scales, pool, block = self.compare("particlesystem", run)
        self.assertEqual(calls, [("source/system/freepool.h:38", 51200, 1024),
                                 ("Init__Q24EAGL12DrawTextured", glob["eagl_draw_tex"])])
        self.assertEqual(state, (1, OBJECT, DATA))
        self.assertEqual(scales, (320.5, 239.5))
        self.assertEqual(pool, (STORAGE, 0, STORAGE, 128, 0))
        expected = bytearray(b"\xa5" * len(block))
        for i in range(128):
            start = 400 * i + 384
            link = STORAGE + 400 * (i + 1) if i < 127 else 0
            expected[start:start + 4] = link.to_bytes(4, "big")
        self.assertEqual(block, expected)

    def test_lifetime_and_seed_window(self):
        def run(r):
            r.wr(OBJECT, VT)
            r.wr(OBJECT + 368, flags)
            r.wf(OBJECT + 332, 10, 20, 1, age, 2)
            r.wf(addr("_7CScreen.m_sTickPerSecond"), 10)
            r.slot(VT, 728, lambda: r.tracecall("deactivate"))
            r.slot(VT, 736, lambda: r.tracecall("terminate"))
            r.at("GetParticleLifetime__C" + SYSTEM, lambda: r.fw(1, 3))
            r.at("GetSystemLifetime__C" + SYSTEM, lambda: r.fw(1, 4))
            r.at("GetCurrentTicks__10CPSManager", lambda: r.fw(1, tick))
            r.at("GetEmmisionDelay__C" + SYSTEM, lambda: 2)
            r.at("GetEmmisionRate__C" + SYSTEM, lambda: 7)
            r.at("GetSeed__C" + SYSTEM, lambda: 1234)
            trace(r, "IncrementSeed__FUii", 2, 987)
            trace(r, "SetSeed__" + SYSTEM + "Ui", 2)
            trace(r, "UpdateBoundingBox__" + SYSTEM)
            r.fw(1, 5)
            r.call("BeginUpdate__" + SYSTEM + "f", OBJECT)
            return r.rf(OBJECT + 340), r.trace

        update = [("UpdateBoundingBox__" + SYSTEM,)]
        advance = [("IncrementSeed__FUii", 1234, 21), ("SetSeed__" + SYSTEM + "Ui", OBJECT, 987)]
        cases = [
            (0, 50, 51, (1, 50, 7), []),
            (0xC0000000, 26, 49, (1, 31, 7), update),
            (0xC0000000, 27, 50, (7, 32, 7), advance + [("deactivate",)] + update),
            (0x80000000, 26, 50, (1, 31, 7), update),
            (0x80000000, 26, 51, (1, 31, 7), [("terminate",)] + update),
        ]
        for flags, age, tick, times, calls in cases:
            with self.subTest(flags=flags, age=age, tick=tick):
                self.assertEqual(self.compare("particlesystem", run), (times, calls))

    def test_six_plane_visibility(self):
        def run(r):
            r.wr(OBJECT + 368, 0x80000000 if enabled else 0)
            r.wr(addr("_7CMatrix.s_ClassInit"), 1)
            r.wr(DATA + 212, STORAGE)
            # For the identity frame and a center at (5, 6, 7), x=3 is tangent.
            r.wf(STORAGE + 368 + 32 * which, 1, 0, 0, 1, distance)
            trace(r, "GetLocalToWorld__C" + SYSTEM + "R7CMatrix", 1)

            def corners():
                r.tracecall("corners", r.rr(4), r.rr(5))
                box = r.rr(3)
                r.wf(box + 4, 2, 3, 4)
                r.wf(box + 64, 5, 6, 7)

            r.at("SetCorners__7CVolBoxRC8CVector3T1", corners)
            trace(r, "TransformedCopy__7CVolBoxRC7IVolumeRC7CMatrix")
            return r.call("IsVisible__C" + SYSTEM + "R12CDrawContext", OBJECT, DATA), r.trace

        for which in (0, 5):
            for enabled, distance, visible in [(False, 4, 0), (True, 3, 1), (True, 2.5, 0)]:
                status, calls = self.compare("particlesystem", run)
                self.assertEqual(status, visible)
                self.assertEqual(len(calls), 3 if enabled else 0)
                if enabled:
                    self.assertEqual(calls[1], ("corners", OBJECT + 64, OBJECT + 80))

    def test_vertex_startup(self):
        glob = particle_symbols()
        entry = "__static_initialization_and_destruction_0"
        vertices = glob["_15CParticleSystem.m_PVerts"]

        def run(r):
            # The initializer's private symbol is repeated in other file records.
            r.entries[entry] = {"address": glob[entry]}
            r.u.mem_write(vertices, b"\xa5" * 128)
            r.wr(glob["_7CMatrix.s_ClassInit"], 1)
            trace(r, "__Q24EAGL12DrawTextured", 1)
            trace(r, "__Q24EAGL12DynamicModel", 1)

            def clear():
                r.tracecall("clear", r.rr(3), r.rr(4), r.rr(5))
                r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5))
                return r.rr(3)

            r.at("memset", clear)
            r.call(entry, start, priority)
            return r.trace, [r.rf(vertices + i * 32, 8) for i in range(4)]

        for start, priority in [(0, 65535), (1, 3), (1, 65535)]:
            calls, data = self.compare("particlesystem", run)
            if start and priority == 65535:
                self.assertEqual(calls[:1], [("__Q24EAGL12DrawTextured", glob["eagl_draw_tex"])])
                self.assertEqual(calls[1:5], [("__Q24EAGL12DynamicModel", glob["g_EAGL_ParticleModel" + k])
                                             for k in ("Init", "Draw", "DrawRot", "DrawFog")])
                self.assertEqual(calls[5:], [("clear", vertices + i * 32, 0, 32) for i in range(4)])
                self.assertEqual(data, [(0, 0, 0, 1, u, v, 0, 0)
                                        for u, v in [(0, 0), (1, 0), (1, 1), (0, 1)]])
            else:
                self.assertEqual(calls, [])
