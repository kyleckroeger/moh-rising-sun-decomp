"""GR8E69 mesh particle pool checks with stubbed services and list erasure."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJECT, DEFINITION, TABLE, RECORD, SENTINEL = [0x10100000 + i * 0x10000 for i in range(5)]
MESH = "18MeshParticleSystem"
BASE = "15IParticleSystem"


@unittest.skipUnless(ppc.Uc, "Install Unicorn to run PowerPC checks")
class MeshParticleLifetime(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, unit, body):
        path = native(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        result = body(Run())
        self.assertEqual(result, body(Run(path)))
        return result

    def test_priority_and_placement(self):
        def run(r):
            r.wr(DEFINITION + 4, RECORD, TABLE)
            r.wr(RECORD + 8, RECORD + 32)
            r.wr(RECORD + 36, RECORD + 64)
            r.wr(RECORD + 72, 7)
            r.slot(TABLE, 56, lambda: DEFINITION)
            r.slot(TABLE, 712, lambda: r.tracecall("init", r.rr(3), r.rr(4)))

            def allocate():
                r.tracecall("allocate", r.rr(3))
                return storage

            def place():
                r.tracecall("placement", r.rr(3), r.rr(4))
                return r.rr(4)

            def construct():
                r.wr(r.rr(3), TABLE)
                return r.rr(3)

            r.at("AllocSystem__" + MESH + "i", allocate)
            r.at("__nw__" + MESH + "UiPv", place)
            r.at("__" + MESH, construct)
            result = r.call("Create__" + MESH + "P12CParticleDef", DEFINITION)
            return result, r.trace

        for storage in (0, OBJECT):
            expected = [("allocate", 7)]
            if storage:
                expected += [("placement", 256, OBJECT), ("init", OBJECT, DEFINITION)]
            self.assertEqual(self.compare("meshparticlesystem", run), (storage, expected))

    def test_deinit_saves_next_before_destroy(self):
        def run(r):
            pool = addr("g_meshParticleSystemList")
            r.wr(pool, OBJECT, OBJECT, 0, 3, 3)
            for i in range(3):
                node = OBJECT + 272 * i
                r.wr(node, TABLE)
                r.wr(node + 240, 0 if i == 1 else 0x08000000)
                r.wr(node + 256, node + 272 if i < 2 else 0)

            def destroy():
                r.tracecall("destroy", r.rr(3))
                r.wr(r.rr(3) + 256, 0)

            r.slot(TABLE, 24, destroy)
            trace(r, "DWI_free", 1)
            r.call("DeInit__" + MESH)
            return r.trace, memory(r, pool, 20)

        self.assertEqual(self.compare("meshparticlesystem", run), (
            [("destroy", OBJECT), ("destroy", OBJECT + 544), ("DWI_free", OBJECT)], bytes(20)
        ))

    def test_constructors(self):
        def base(r):
            r.u.mem_write(OBJECT, b"\xa5" * 64)
            r.call("__" + BASE, OBJECT)
            return memory(r, OBJECT, 64)

        header = self.compare("particlesystemmanager", base)
        self.assertEqual(header[16:20], OBJECT.to_bytes(4, "big"))
        self.assertEqual(header[20:], bytes(36) + b"\xa5" * 8)

        def mesh(r):
            r.u.mem_write(OBJECT, b"\xa5" * 272)
            flag = addr("_7CMatrix.s_ClassInit")
            r.wr(flag, initialized)
            trace(r, "__" + BASE, 1)

            def init_matrix():
                r.tracecall("matrix")
                r.wr(flag, 1)

            def allocate():
                r.tracecall("allocate", r.rr(3))
                return SENTINEL

            r.at("InitClass__7CMatrix", init_matrix)
            r.at("__builtin_new", allocate)
            r.call("__" + MESH, OBJECT)
            return (r.trace, memory(r, OBJECT, 272), r.rd(SENTINEL), r.rd(SENTINEL + 4))

        for initialized in (0, 1):
            calls, data, left, right = self.compare("meshparticlesystem", mesh)
            self.assertEqual(calls.count(("matrix",)), 1 - initialized)
            self.assertEqual(calls[-1], ("allocate", 128))
            self.assertEqual((left, right), (SENTINEL, SENTINEL))
            self.assertEqual(int.from_bytes(data[212:216], "big"), SENTINEL)
            self.assertEqual(data[256:], b"\xa5" * 16)

    def test_destructors(self):
        def base(r):
            trace(r, "_._9IObserver", 2)
            r.call("_._" + BASE, OBJECT, 1)
            return r.trace, r.rd(OBJECT)

        calls, table = self.compare("particlesystemmanager", base)
        self.assertEqual((calls, table), ([("_._9IObserver", OBJECT, 1)], addr("_vt.10ISceneNode")))

        def mesh(r):
            r.wr(OBJECT + 212, SENTINEL)
            r.wr(OBJECT + 240, -1)
            trace(r, next(n for n in ppc.symbols if n.startswith("clear__Q24_STLt10_List_base2Z12MeshParticle")), 1)
            trace(r, "__builtin_delete", 1)
            trace(r, "_._" + BASE, 2)
            trace(r, "__dl__" + MESH + "Pv", 1)
            r.call("_._" + MESH, OBJECT, mode)
            return r.trace, r.rd(OBJECT + 240)

        for mode in (0, 1):
            calls, flags = self.compare("meshparticlesystem", mesh)
            self.assertEqual(flags, 0xF7FFFFFF)
            self.assertEqual(calls[1:3], [("__builtin_delete", SENTINEL), ("_._" + BASE, OBJECT, 0)])
            self.assertEqual(len(calls), 3 + mode)

    def test_clear_preserves_next_iterator(self):
        def run(r):
            nodes = [RECORD + i * 128 for i in range(count)]
            r.wr(OBJECT + 212, SENTINEL)
            ring = [SENTINEL] + nodes
            for i, node in enumerate(ring):
                r.wr(node, ring[(i + 1) % len(ring)], ring[i - 1])

            def erase():
                node = r.rd(r.rr(4))
                r.tracecall("erase", r.rr(3), node)
                r.wr(node, 0)

            r.at(next(n for n in ppc.symbols if n.startswith("ReleaseParticle__" + MESH)), erase)
            r.call("ReleaseParticles__" + MESH, OBJECT)
            return r.trace

        for count in (0, 1, 4):
            self.assertEqual(self.compare("meshparticlesystem", run),
                             [("erase", OBJECT + 208, RECORD + 128 * i) for i in range(count)])

    def setup_particles(self, r, values):
        r.wr(OBJECT + 212, SENTINEL, DEFINITION)
        r.wr(SENTINEL, SENTINEL, SENTINEL)
        r.wr(DEFINITION + 4, RECORD)
        r.wr(RECORD + 8, TABLE)
        for i in range(50):
            entry = RECORD + 256 + 16 * i
            r.wr(TABLE + i * 4, entry)
            r.wf(entry + 8, values.get(i, 0))
        for i in range(4):
            r.wf(OBJECT + 64 + i * 20, 1)
        r.at("sqrtf", r.sqrt)

    def test_mesh_emission(self):
        def run(r):
            self.setup_particles(r, {6: 2, 8: 1, 9: 1.5, 10: 2, 11: 3, 12: 4, 13: 1,
                                     14: 2, 15: 3, 17: dy, 20: 4, 26: 90, 32: 30,
                                     38: 3, 40: 7, 42: 1, 45: 1, 46: 0.5})
            r.wr(r.rd(TABLE + 12) + 8, 1)
            r.wf(OBJECT + 112, 7, 8, 9)
            r.wf(OBJECT + 228, timer, 2.5)

            def allocate():
                r.tracecall("allocate", r.rr(3))
                if not available:
                    return 0
                node = SENTINEL + 128
                r.wr(SENTINEL, node, node)
                r.wr(node, SENTINEL, SENTINEL)
                return node + 16

            def random():
                r.tracecall("random", r.fr(1), r.fr(2))
                r.fw(1, 0)

            r.at(next(n for n in ppc.symbols if n.startswith("AllocParticle__" + MESH)), allocate)
            r.at("MathFunRandomReal__Fff", random)
            r.fw(1, 0.5)
            r.call("AddParticles__" + MESH + "f", OBJECT)
            return r.trace, r.rf(OBJECT + 228, 2), r.rf(SENTINEL + 144, 28)

        for timer, available, dy in ((1, True, 1), (0, False, 0), (0, True, 0), (0, True, 2)):
            calls, state, particle = self.compare("meshparticlesystem", run)
            self.assertEqual(calls.count(("allocate", OBJECT + 208)), int(timer == 0))
            self.assertEqual(state, (0.5, 2.5 if timer else 2.0))
            if not timer and available:
                self.assertEqual(particle[:3], (9, 11, 13))
                self.assertEqual(particle[4:7], (0, 4 if dy else 0, 0))
                self.assertEqual(particle[24:], (1, -0.5, 3, 2))

    def test_mesh_step_expiry_and_bounds(self):
        first, second = SENTINEL + 128, SENTINEL + 256

        def run(r):
            self.setup_particles(r, {22: 4, 25: 0.5, 38: 2})
            mesh, data, part = TABLE + 512, TABLE + 768, TABLE + 1024
            r.wr(DEFINITION + 12, mesh)
            r.wr(mesh, data)
            r.wr(data + 32, part if slot == 0 else 0, part if slot == 1 else 0)
            r.wf(part + 152, 2)
            r.wr(SENTINEL, first, second)
            r.wr(first, second, SENTINEL)
            r.wr(second, SENTINEL, first)
            for node, life, x in ((first, 0.5, 100), (second, 1, 2)):
                r.wf(node + 16, x, -2, 0)
                r.wf(node + 32, 4, 0, 0)
                r.wf(node + 112, life, -1, 2, 3)

            def release():
                node = r.rd(r.rr(4))
                r.tracecall("release", node)
                r.wr(node, 0)

            r.at(next(n for n in ppc.symbols if n.startswith("ReleaseParticle__" + MESH)), release)
            r.fw(1, 0.5)
            r.call("UpdateParticles__" + MESH + "f", OBJECT)
            return r.trace, r.rf(OBJECT + 192), r.rf(OBJECT + 224, 1)[0], r.rf(second + 16, 28)

        for slot in (0, 1, None):
            calls, center, radius, particle = self.compare("meshparticlesystem", run)
            self.assertEqual(calls, [("release", first)])
            self.assertEqual(center, (2, -1, 0))
            self.assertAlmostEqual(radius, 5 ** 0.5 + (4.8 if slot is not None else 0), places=5)
            self.assertEqual(particle[4:7], (4, 0, 0))
            self.assertEqual(particle[24:], (0.5, -1, 3.5, 3))
