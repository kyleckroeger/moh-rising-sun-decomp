"""GR8E69 particle probes. CPU only, with controlled engine calls and FIFO logging."""
import json
import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_procedural_particles import particle_symbols
from test_shortlist_partials import Run

ROOT = Path(__file__).resolve().parents[1]
PS, VT, DEF, CONTENTS, TABLE, VALUES, CTX, CAM, CAM_VT, FOG = [
    0x10020000 + i * 0x1000 for i in range(10)
]
IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)
FIFO = 0xCC008000


def addr(name):
    return ppc.symbols[name]["address"]


def setup(r):
    r.wr(PS, VT)
    r.wr(PS + 0x140, DEF)
    r.wr(DEF + 4, CONTENTS)
    r.wr(CONTENTS + 8, TABLE)
    for i in range(50):
        r.wr(TABLE + 4 * i, VALUES + i * 12)
    for i, v in enumerate((-2, -3, -5, 3, 5, 7, -6, -4, -2, 5, 8, 9), 7):
        r.wf(VALUES + i * 12 + 8, v)
    for i, v in {31: 1, 32: 2, 33: 3, 34: 4, 35: 1.5, 36: 2,
                 37: 0.125, 38: 0.5, 47: 0.25, 48: 0.75}.items():
        r.wf(VALUES + i * 12 + 8, v)
    for i in (22, 23, 24, 25, 26, 27, 28, 29, 39, 40, 41, 42, 43, 44, 45):
        r.wr(VALUES + i * 12 + 8, 2 * i)
    r.wf(PS + 0xD0, 2, -3, 1)
    r.wf(PS + 0xE0, 0.25, -0.5, -1)
    r.wf(PS + 0xF0, 2, -4, 0)
    r.wf(PS + 0x14C, 0, 11, 5, 15, 16)
    r.wf(addr("_7CScreen.m_sTickPerSecond"), 60)


def bounds(r, valid, moving):
    setup(r)
    r.wr(PS + 0x170, 0x20000000 if valid else 0)
    for offset in range(0x40, 0x90, 16):
        r.wf(PS + offset, 11, 12, 13, 17)
    r.slot(VT, 784, lambda: int(moving))
    r.at("GetCurrentTicks__10CPSManager", lambda: r.fw(1, 65.0))
    r.call("UpdateBoundingBox__15CParticleSystem", PS)
    return r.rd(PS + 0x170), r.rf(PS + 0x40, 20)


def draw(r, rate, active, rotate, fog, throttle, mode):
    from unicorn import UC_HOOK_MEM_WRITE

    setup(r)
    r.u.mem_map(FIFO, 4096)
    r.wf(PS + 0x90, *IDENTITY)
    r.wf(PS + 0x80, 3, 4, 0)
    r.wr(PS + 0x160, 0x12345678)
    r.wf(PS + 0x164, 4, -4, 4)
    r.wr(PS + 0x170, 0x40000000 if active else 0)
    r.wr(CTX + 0xD4, CAM, FOG)
    r.wr(CAM, CAM_VT)
    r.wf(CAM + 0x40, 1)
    r.wr(FOG + 0x48, 1)
    r.wf(FOG + 0x50, 1, 0, 6)
    r.wr(VALUES + 3 * 12 + 8, rate)
    r.wr(VALUES + 4 * 12 + 8, 5)
    r.wr(VALUES + 30 * 12 + 8, mode)
    r.wr(VALUES + 46 * 12 + 8, int(not fog))
    r.slot(VT, 864, lambda: 1)
    r.slot(VT, 792, lambda: int(rotate))
    for offset, values in [(168, (0, 0, 0)), (184, (1, 0, 0)),
                           (192, (0, 0, 1)), (200, (0, 1, 0))]:
        r.slot(CAM_VT, offset, lambda v=values: r.wf(r.rr(4), *v))
    r.wr(addr("_7CMatrix.s_ClassInit"), 1)
    m = json.loads(ppc.unit_manifest("particlesystem").read_text())
    externals = dict(particle_symbols(), **{k: int(v, 16) for k, v in m["externals"].items()})
    r.wr(externals["g_bThrottleParticles.6061"], int(throttle))
    r.wf(externals["throttleThreshold.6062"], 0)
    r.wf(externals["missedFramesAverage.6063"], 0)
    r.wf(externals["g_frameDel"], 4)
    r.wf(externals["_7CScreen.m_sTickValue"], 1)
    for i in range(4):
        r.wf(externals["_15CParticleSystem.m_PVerts"] + 32 * i + 16, i / 4, i / 8)

    # Keep the particle recipe accesses and the linear fog calculation in the original.
    # The longer draft overlaps the entries for GetSeed and GetLocalToWorld.
    r.at("GetLocalToWorld__C15CParticleSystemR7CMatrix", lambda: r.wf(r.rr(4), *IDENTITY))
    for name in m["externals"]:
        if "EAGL" in name or name.startswith("GX"):
            if name.startswith("_"):
                continue
            r.at(name, lambda n=name: r.tracecall(n))
    r.at("GetState__Q24EAGL12DrawTextured", lambda: 0x10048000)
    r.at("Get__Q24EAGL6Device", lambda: 0x10049000)
    r.at("GetCurrentRenderContext__CQ24EAGL6Device", lambda: 0x1004A000)
    r.at("GetFogEnable__CQ24EAGL26RenderContextExtensionBaseRb", lambda: r.wr(r.rr(4), int(not fog)))
    r.at("SetFogEnable__Q24EAGL26RenderContextExtensionBaseb", lambda: r.tracecall("fog", r.rr(4)))
    r.at("SetAlphaBlendMode__Q24EAGL12GeoPrimStateQ24EAGL14AlphaBlendMode", lambda: r.tracecall("blend", r.rr(4)))
    r.at("GetSeed__C15CParticleSystem", lambda: r.rd(PS + 0x160))
    r.at("sqrtf", r.sqrt)
    r.at("GXBegin", lambda: r.tracecall("begin", r.rr(3), r.rr(4), r.rr(5)))

    def rotation():
        r.tracecall("rotation", r.fr(1), r.rf(r.rr(4)))
        r.wf(r.rr(3), 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)

    def fifo_write(cpu, access, address, size, value, data):
        if size == 4:
            value = struct.unpack(">f", struct.pack(">I", value & 0xFFFFFFFF))[0]
        r.tracecall("write", size, value)

    r.at("BuildRot__7CMatrixRC8CVector3f", rotation)
    r.u.hook_add(UC_HOOK_MEM_WRITE, fifo_write, begin=FIFO, end=FIFO + 3)
    r.call("Render__15CParticleSystemR12CDrawContext", PS, CTX)
    return (r.trace, r.rd(externals["g_CurrentSeed"]), r.rf(PS + 0x148, 1),
            r.rf(externals["g_fSizeScale"], 1), r.rd(externals["g_FogValue"] + 12),
            r.rf(externals["throttleThreshold.6062"], 2))


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class ParticleDrawing(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check_pair(self, unit, fn, *args):
        path = ppc.built_unit(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build comparison " + unit)
        expected = ppc.normalized(fn(Run(), *args))
        actual = ppc.normalized(fn(Run(path), *args))
        self.assertEqual(expected, actual)
        return actual

    def test_bounds(self):
        for valid in (True, False):
            for moving in (True, False):
                with self.subTest(valid=valid, moving=moving):
                    flags, vectors = self.check_pair("particlesystem", bounds, valid, moving)
                    self.assertEqual(flags, 0x20000000)
                    self.assertEqual(vectors[3::4], (17.0,) * 5)
                    if not valid:
                        self.assertEqual(vectors[8:11], (-9.5, -30, -12))
                        self.assertEqual(vectors[12:15], (24, 12, 28))

    def test_render(self):
        for args in [(2, True, False, True, False, 0), (3, False, True, False, True, 1),
                     (0, True, False, False, False, 2)]:
            with self.subTest(args=args):
                trace, seed, distance, _, _, _ = self.check_pair("particlesystem", draw, *args)
                self.assertEqual(distance, (25.0,))
                count = sum(v[3] for v in trace if v[0] == "begin")
                self.assertEqual(count, {2: 24, 3: 8, 0: 0}[args[0]])
                self.assertEqual(sum(v[0] == "write" for v in trace), count * 9)
                expected = 0x12345678
                for _ in range((count // 4) * 11):
                    expected = (expected * 1103515245 + 12345) & 0xFFFFFFFF
                self.assertEqual(seed, expected)

    def test_linear_fog(self):
        def query(r, mode, distance):
            r.wr(CTX + 0xD8, FOG)
            r.wr(FOG + 0x48, mode)
            r.wf(FOG + 0x50, 1, 0, 9)
            r.fw(1, distance)
            return r.call("GetFogValue__12CDrawContextfRf", CTX, PS), r.rf(PS, 1)[0]

        for mode, distance, expected in [(0, 6, 0), (1, 0, 0), (1, 3, 0.25), (1, 16, 1),
                                         (1, float("nan"), 0)]:
            with self.subTest(mode=mode, distance=distance):
                self.assertEqual(self.check_pair("draw_context", query, mode, distance),
                                 (int(expected > 0), expected))
