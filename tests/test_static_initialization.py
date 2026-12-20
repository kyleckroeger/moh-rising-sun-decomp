"""PowerPC checks of the GR8E69 startup ABI with stubbed constructors and allocation."""
import json
import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_sound_controls import Run, native, trace

CONFIG = Path(__file__).resolve().parents[1] / "config/GR8E69"
INIT = "__static_initialization_and_destruction_0"


def manifest(unit):
    return json.loads((CONFIG / ("startup_" + unit + ".json")).read_text())


def addresses(data):
    return {name: int(value, 16) for name, value in data["externals"].items()}


class StartupTables(unittest.TestCase):
    def test_entries_are_scoped_to_their_initializers(self):
        by_file = {}
        for name in json.loads((CONFIG / "project.json").read_text())["units"]:
            if not name.startswith("startup_"):
                continue
            unit = json.loads((CONFIG / name).read_text())
            scope = unit["original_file"], unit["original_file_index"]
            by_file.setdefault(scope, []).append(unit)
        self.assertTrue(by_file)
        # A linked .ctors entry can still call a separately measured initializer.
        # Require its standalone comparison in the same original file scope.
        for name in json.loads((CONFIG / "comparisons.json").read_text())["units"]:
            if not name.startswith("comparisons/startup_"):
                continue
            unit = json.loads((CONFIG / name).read_text())
            scope = unit["original_file"], unit["original_file_index"]
            self.assertIn(scope, by_file)
            self.assertEqual(unit["comparison_functions"], [INIT])
            self.assertEqual(unit["context_units"], [])
            by_file[scope].append(unit)
        for scope, units in by_file.items():
            with self.subTest(scope=scope):
                functions = [f for u in units for f in u["functions"]]
                self.assertEqual(len(functions), 2)
                self.assertTrue(all(f["binding"] == 0 for f in functions))
                init, = [f for f in functions if f["name"] == INIT]
                entry, = [u for u in units if any(f["name"].startswith("_GLOBAL_.I.") for f in u["functions"])]
                table, = [s for s in entry["sections"] if s["name"] == ".ctors"]
                self.assertEqual(table["size"], 4)
                if len(units) == 2:
                    self.assertIn(INIT, entry["local_externals"])
                    self.assertEqual(entry["externals"][INIT], init["address"])


@unittest.skipUnless(ppc.Uc, "Install Unicorn to run PowerPC checks")
class StaticInitialization(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def instance(self, name):
        unit = manifest(name)
        binary = native(unit["id"])
        if not (binary / "compiled.elf").exists():
            self.skipTest("Build the linked units first")
        r = Run(binary)
        table, = [s for s in unit["sections"] if s["name"] == ".ctors"]
        entry = unit["functions"][-1]
        self.assertEqual(r.rd(int(table["address"], 16)), int(entry["address"], 16))
        return r, entry["name"], addresses(unit)

    def test_screen_entry_and_fog(self):
        r, entry, symbols = self.instance("ScreenEntry")
        init = symbols[INIT]
        r.callback(init, lambda: r.tracecall("init", r.rr(3), r.rr(4)))
        r.call(entry)
        self.assertEqual(r.trace, [("init", 1, 65535)])

        binary = native("startup_Screen")
        if not (binary / "compiled.elf").exists():
            self.skipTest("Build the screen initializer comparison first")
        fog = ppc.symbols["g_fog"]["address"]
        initial = bytes([0xa5]) * 72
        expected = bytearray(initial)
        for offset in (12, 44):
            struct.pack_into(">f", expected, offset, 1.0)
        struct.pack_into(">II", expected, 64, 0, 255)
        for run in (Run(), Run(binary)):
            # The local INIT symbol is repeated in other original files.
            run.entries[INIT] = {"address": init}
            run.u.mem_write(fog, initial)
            run.call(INIT, 1, 65534)
            run.call(INIT, 0, 65535)
            self.assertEqual(run.u.mem_read(fog, 72), initial)
            run.call(INIT, 1, 65535)
            self.assertEqual(run.u.mem_read(fog, 72), expected)

    def test_pool_mode_priority_name_and_size(self):
        r, entry, symbols = self.instance("LinearBlend")
        constructor = "__Q34EALA9Character13PoolAllocatorPCcUi"
        trace(r, constructor, 3)
        size, = [a for n, a in symbols.items() if n.endswith(".size")]
        pool, = [a for n, a in symbols.items() if n.endswith(".g_allocator")]
        r.wr(size, 1024)
        r.call(INIT, 1, 65534)
        r.call(INIT, 0, 65535)
        self.assertEqual(r.trace, [])
        r.call(entry)
        (name, target, label, capacity), = r.trace
        self.assertEqual((name, target, r.text(label), capacity),
                         (constructor, pool, "Task Pool (LinearBlend)", 1024))

    def test_schedule_and_popup_order(self):
        r, entry, symbols = self.instance("bsbifunc")
        trace(r, "__10BSSchedule", 1)
        trace(r, "__12PopUpMessage", 1)
        r.call(entry)
        names = ["DistanceToTarget", "TargetSearch", "TargetCheck", "CorpseSearch",
                 "CheckObjectsInsideRange", "CheckObjectsOutsideRange",
                 "CheckObjectsInsideAngularRange", "CheckObjectsOutsideAngularRange", "Position"]
        expected = [symbols["g_" + name + "Schedule"] for name in names]
        expected += [symbols["g_CheckObjects" + side + "RangeSchedule_Secondary"]
                     for side in ("Inside", "Outside")]
        self.assertEqual(r.trace, [("__10BSSchedule", a) for a in expected] +
                         [("__12PopUpMessage", symbols["g_popUpMessage"])])

    def test_empty_loader_trees(self):
        r, entry, symbols = self.instance("EAGLLoader")
        nodes = (0x10100000, 0x10100100)
        sizes = []

        def allocate():
            sizes.append(r.rr(3))
            return nodes[len(sizes) - 1]

        r.at("__builtin_new", allocate)
        r.call(entry)
        self.assertEqual(sizes, [36, 24])
        for suffix, node in zip((".g_mapByFilename", ".g_mapByPointer"), nodes):
            tree, = [address for name, address in symbols.items() if name.endswith(suffix)]
            self.assertEqual((r.rd(tree + 4), r.rd(tree + 8)), (node, 0))
            self.assertEqual((r.rd(node + 4), r.rd(node + 8), r.rd(node + 12)), (0, node, node))

    def test_direction_vectors_and_pass_offsets(self):
        r, entry, symbols = self.instance("FEButtonMap")
        directions = symbols["DirectionVectors"]
        offsets = symbols["PassOffsets"]
        for base, size in [(directions, 64), (offsets, 40)]:
            r.u.mem_write(base, b"\xa5" * size)
        for args in [(0, 65535), (1, 65534)]:
            r.call(INIT, *args)
            self.assertEqual(bytes(r.u.mem_read(directions, 64)), b"\xa5" * 64)
            self.assertEqual(bytes(r.u.mem_read(offsets, 40)), b"\xa5" * 40)
        r.call(entry)
        d = 0.70711
        self.assertEqual(bytes(r.u.mem_read(directions, 64)), struct.pack(
            ">16f", 0, -1, d, -d, 1, 0, d, d, 0, 1, -d, d, -1, 0, -d, -d
        ))
        self.assertEqual(bytes(r.u.mem_read(offsets, 40)), struct.pack(
            ">10f", 0, 0, 640, 0, -640, 0, 0, 480, 0, -480
        ))

    def test_fade_colours(self):
        r, entry, symbols = self.instance("fader")
        r.call(entry)
        for name, value in [("BLACK", 0x000000FF), ("WHITE", 0xFFFFFFFF), ("GREY", 0x808080FF)]:
            self.assertEqual(r.rd(symbols["_6CFader." + name]), value)

    def test_camera_matrix_guard_and_origin(self):
        for initialized in (0, 1):
            r, entry, symbols = self.instance("camera")
            r.wr(symbols["_7CMatrix.s_ClassInit"], initialized)
            trace(r, "InitClass__7CMatrix")
            trace(r, "GetSlot__7CMatrixUi", 2)
            r.call(entry)
            calls = [] if initialized else [("InitClass__7CMatrix",)]
            calls.append(("GetSlot__7CMatrixUi", symbols["g_WorldToCamera"], 0))
            self.assertEqual(r.trace, calls)
            origin = bytes(r.u.mem_read(symbols["g_CameraPosition"], 16))
            self.assertEqual(origin, struct.pack(">4f", 0, 0, 0, 1))

    def test_particle_manager_before_definition_map(self):
        r, entry, symbols = self.instance("particlesystemmanager")
        node = 0x10100000
        tree = symbols["g_particleDefs"]
        r.u.mem_write(node, b"\xa5" * 24)
        r.u.mem_write(tree, b"\xa5" * 16)
        trace(r, "__10CPSManager", 1)

        def allocate():
            r.trace.append(("new", r.rr(3)))
            return node

        r.at("__builtin_new", allocate)
        r.call(entry)
        self.assertEqual(r.trace, [("__10CPSManager", symbols["s_singleton"]), ("new", 24)])
        self.assertEqual((r.rd(tree + 4), r.rd(tree + 8)), (node, 0))
        self.assertEqual((r.rd(node + 4), r.rd(node + 8), r.rd(node + 12)), (0, node, node))

    def test_slot_hash_destinations(self):
        r, entry, symbols = self.instance("SaveSlotPopup")
        labels = []

        def hash_label():
            labels.append(r.text(r.rr(3)))
            return 1000 + len(labels)

        r.at("FEHashUpper__FPCc", hash_label)
        r.call(entry)
        self.assertEqual(labels, ["Label%d" % i for i in range(20)])
        base = symbols["g_uSlotLabels"]
        self.assertEqual([r.rd(base + i * 4) for i in range(20)], list(range(1001, 1021)))

    def test_operation_registrations(self):
        unit = manifest("Operations")
        binary = native(unit["id"])
        if not (binary / "compiled.elf").exists():
            self.skipTest("Build the linked units first")
        r = Run(binary)
        symbols = addresses(unit)
        names = [
            "AnimationOperation", "MessageOperation", "TransitionOperation", "CompoundOperation",
            "SequenceOperator", "RandomOperator", "SelectionOperator", "MatrixBlendOperator",
            "LinearBlendOperator", "TurnOperator", "ScriptOperator", "AuthoredTransitionOperator",
            "SimpleOperand", "WeightedOperand", "MatrixBlendOperand", "TurnOperand",
        ]
        sizes = []
        registered = []

        def clear():
            sizes.append(r.rr(5))
            r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5))
            return r.rr(3)

        def register():
            registered.append((r.text(r.rr(3)), r.rr(4)))

        r.at("memset", clear)
        r.at("Register__21IRegisterSerializablePCcP21IRegisterSerializable", register)
        r.call(INIT, 1, 65535)
        self.assertEqual(sizes, [40, 4, 20, 16, 4, 4, 12, 36, 24, 12, 12, 12, 8, 12, 16, 20])
        self.assertEqual(registered, [("EALA::Character::" + name, symbols["g_register" + name])
                                      for name in names])

    def test_search_pool_initializes_every_node_before_linking(self):
        r, entry, symbols = self.instance("SearchNode")
        node = "__15CAreaSearchNode"
        link = "Init__23CAreaSearchNodePoolInit"
        trace(r, node, 1)
        trace(r, link, 1)
        r.call(entry)
        start = symbols["s_rsnAreaAStarSearchNodePool"]
        pool = symbols["s_AStarSearchNodePoolInit"]
        self.assertEqual(r.trace, [(node, start + 64 * i) for i in range(1228)] + [(link, pool)])
        self.assertEqual((r.rd(pool), r.rd(pool + 4)), (start, 1228))
