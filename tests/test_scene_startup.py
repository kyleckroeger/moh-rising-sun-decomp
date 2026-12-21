"""Isolated PowerPC checks for scene and character startup, with external services stubbed."""

import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace
from test_static_initialization import INIT, addresses, manifest

NODE = 0x10100000
FILL = 0xA5A5A5A5


def words(run, address, count):
    return [run.rd(address + 4 * i) for i in range(count)]


def storage(unit):
    section, = [s for s in unit["sections"] if s["name"] == ".bss"]
    return int(section["address"], 16)


@unittest.skipUnless(ppc.Uc, "Install Unicorn for PowerPC comparisons")
class SceneStartup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, name):
        unit = manifest(name)
        path = native(unit["id"])
        if not (path / "compiled.elf").is_file():
            self.skipTest("Build " + unit["id"] + " first")
        for r in (Run(), Run(path)):
            # The same local INIT symbol appears in multiple original files.
            r.entries[INIT] = {"address": int(unit["functions"][0]["address"], 16)}
            yield r

    def test_entry_points_and_guards(self):
        for name in ("compartment", "CharacterState", "BotMan", "Soldier_object", "world_object",
                     "alarm", "GrenadeResponseBehavior", "objcreate", "draw_context", "light",
                     "projector", "collision"):
            with self.subTest(name=name):
                unit = manifest(name)
                init = int(unit["functions"][0]["address"], 16)
                entry = unit if len(unit["functions"]) == 2 else manifest(name + "Entry")
                path = native(entry["id"])
                if not (path / "compiled.elf").is_file():
                    self.skipTest("Build " + entry["id"] + " first")
                r = Run(path)
                wrapper = entry["functions"][-1]
                table, = [s for s in entry["sections"] if s["name"] == ".ctors"]
                self.assertEqual(r.rd(int(table["address"], 16)), int(wrapper["address"], 16))
                r.hooks[init] = lambda: r.tracecall("init", r.rr(3), r.rr(4))
                r.call(wrapper["name"])
                self.assertEqual(r.trace, [("init", 1, 65535)])
                for r in self.runs(name):
                    for target in unit["externals"].values():
                        r.hooks[int(target, 16)] = lambda: self.fail("guard reached a callee")
                    # Tag the first word of every named initialization destination.
                    data = [int(v, 16) for v in unit["externals"].values() if int(v, 16) >= 0x802F0000]
                    data += [int(s["address"], 16) for s in unit["sections"] if s["name"] == ".bss"]
                    for a in data:
                        r.wr(a, FILL)
                    r.call(INIT, 0, 65535)
                    r.call(INIT, 1, 65534)
                    self.assertTrue(all(r.rd(a) == FILL for a in data))

    def test_partition_registration_and_projector_array(self):
        unit = manifest("compartment")
        sym = addresses(unit)
        ctor = "__12CCompartment"
        reset = "Reset__Q211CLightCache11CLightBlock"
        for r in self.runs("compartment"):
            def clear():
                r.tracecall("clear", r.rr(4), r.rr(5))
                r.u.mem_write(r.rr(3), bytes(r.rr(5)))
                return r.rr(3)

            def register():
                r.tracecall("class", r.text(r.rr(3)), r.rr(4), r.rd(r.rr(4)))

            trace(r, ctor, 1)
            trace(r, reset, 1)
            r.at("memset", clear)
            r.at("Register__21IRegisterSerializablePCcP21IRegisterSerializable", register)
            r.u.mem_write(sym["g_Projectors"], b"\xa5" * 24)
            r.call(INIT, 1, 65535)
            expected = [(ctor, storage(unit))]
            for node, size in (("PartitionNode", 72), ("BranchNode", 80), ("LeafNode", 80)):
                table = sym["_vt.t20RegisterSerializable1Z" + str(len(node)) + node]
                expected += [("clear", 0, size), ("class", node, sym["g_register" + node], table)]
            expected.append((reset, sym["_11CLightCache.ms_CompartmentLights"]))
            expected.extend((reset, sym["_11CLightCache.ms_slots"] + i * 544) for i in range(4))
            self.assertEqual(r.trace, expected)
            self.assertEqual(r.rf(sym["g_Scale"], 4), (256, 256, 256, 1))
            self.assertEqual(words(r, sym["g_Projectors"], 6), [sym["g_ProjectorMem"], 0, 0, 32, 0, 0xFFFFFFFF])

    def test_all_pool_links_and_old_ownership(self):
        for name, key, count, stride in (("world_object", "g_cmpFactory", 4, 304),
                                         ("collision", "_10CCollision.ms_contactPool", 300, 48)):
            unit = manifest(name)
            pool = addresses(unit)[key]
            start = storage(unit)
            ctor = "__12CCompartment"
            for owned in (0, 1):
                for r in self.runs(name):
                    r.u.mem_write(start, b"\xa5" * (stride * count))
                    r.wr(pool, NODE, FILL, 99, 42, owned)
                    trace(r, "DWI_free", 1)
                    trace(r, "DWI_allocalign", 4)
                    trace(r, ctor, 1)
                    r.call(INIT, 1, 65535)
                    slots = [start + stride * i for i in range(count)]
                    expected = [(ctor, a) for a in slots] if name == "world_object" else []
                    if owned:
                        expected.append(("DWI_free", NODE))
                    self.assertEqual(r.trace, expected)
                    self.assertEqual(words(r, pool, 5), [start, start, count, 0, 0])
                    self.assertEqual([r.rd(a) for a in slots], slots[1:] + [0])
                    if name == "collision":
                        for a in slots:
                            self.assertEqual((r.rd(a + 12), r.rd(a + 28), r.rd(a + 44)),
                                             (0x3F800000, 0x3F800000, FILL))

    def test_map_sentinels_and_projector_pool(self):
        for name, size in (("CharacterState", 36), ("projector", 32)):
            unit = manifest(name)
            sym = addresses(unit)
            tree = sym["g_mapStates"] if name == "CharacterState" else storage(unit)
            for initialized in (0, 1):
                for r in self.runs(name):
                    r.wr(addr("_7CMatrix.s_ClassInit"), initialized)
                    trace(r, "InitClass__7CMatrix")
                    trace(r, "__builtin_new", 1, NODE)
                    r.u.mem_write(tree, b"\xa5" * 16)
                    r.u.mem_write(NODE, b"\xa5" * size)
                    if name == "projector":
                        r.u.mem_write(sym["g_ProjectorList"], b"\xa5" * 20)
                    r.call(INIT, 1, 65535)
                    expected = [("InitClass__7CMatrix",)] if name == "projector" and not initialized else []
                    self.assertEqual(r.trace, expected + [("__builtin_new", size)])
                    self.assertEqual(words(r, tree + 4, 2), [NODE, 0])
                    self.assertEqual(memory(r, tree + 12, 1), b"\0")
                    self.assertEqual(words(r, NODE, 4), [0, 0, NODE, NODE])
                    if name == "projector":
                        self.assertEqual(words(r, sym["g_ProjectorList"], 5), [0] * 5)

    def test_weak_links_and_partition_order(self):
        weak_table = addr("_vt.t7WeakPtr2Z14CSoldierObjecti8")
        for name in ("Soldier_object", "BotMan"):
            unit = manifest(name)
            sym = addresses(unit)
            for r in self.runs(name):
                if name == "Soldier_object":
                    partition = "__Q44EALA9Character8Skeleton9Partition"
                    draw = "__Q24EAGL12DrawTextured"
                    trace(r, partition, 1)
                    trace(r, draw, 1)
                    expected = [(partition, sym["_14CSoldierObject.m_partition" + suffix])
                                for suffix in ("Lower", "Upper", "Lipsynch")]
                    expected.append((draw, storage(unit)))
                    start, count, stride, offset = sym["g_lipSyncSoldier"], 32, 24, 0
                else:
                    trace(r, "__7CBotMan", 1)
                    expected = [("__7CBotMan", sym["g_BotMan"])]
                    start, count, stride, offset = sym["g_BotScript"], 7, 268, 228
                r.u.mem_write(start, b"\xa5" * (count * stride))
                r.call(INIT, 1, 65535)
                self.assertEqual(r.trace, expected)
                for i in range(count):
                    script = start + i * stride
                    if name == "BotMan":
                        self.assertEqual(words(r, script, 6), [sym["_vt.12BSGO_Soldier"], 0, 0, 0, 0, FILL])
                    link = script + offset
                    self.assertEqual(words(r, link, 6), [weak_table, 0, 0, 0, link, 0])

    def test_alarm_and_grenade_sentinels(self):
        for name, lists in (("alarm", [("g_alarms", 36, [0, 0])]),
                            ("GrenadeResponseBehavior", [("g_ActiveGrenades", 56, [0, 0, 0, 0xFFFFFFFF]),
                                                         ("g_RespondingAIs", 32, [0])])):
            sym = addresses(manifest(name))
            for r in self.runs(name):
                for key, size, _ in lists:
                    r.u.mem_write(sym[key], b"\xa5" * size)
                r.call(INIT, 1, 65535)
                for key, size, payload in lists:
                    base = sym[key]
                    self.assertEqual(words(r, base, 6), [0, 0, 0, 0, base + 16, base + 16])
                    # The extra three active-grenade argument words have no defined default.
                    self.assertEqual(words(r, base + 24, len(payload)), payload)
                    self.assertEqual(r.rd(base + size - 4), 1)

    def test_player_script_and_dump_container(self):
        sym = addresses(manifest("objcreate"))
        script = sym["g_BSGOPlayer"]
        ctor = "__20CDumpObjectContainer"
        for r in self.runs("objcreate"):
            trace(r, ctor, 1)
            r.u.mem_write(script, b"\xa5" * 76)
            r.call(INIT, 1, 65535)
            self.assertEqual(r.trace, [(ctor, sym["g_DumpObjectContainer"])])
            self.assertEqual(words(r, script, 19), [sym["_vt.11BSGO_Player"], 0, 0, 0, 0] +
                             [FILL] * 9 + [0] + [FILL] * 4)

    def test_light_direction_colors_and_untouched_alpha(self):
        unit = manifest("light")
        block = addresses(unit)["g_MOHLightBlock"]
        ctor = "__17CAnimLightManager"
        for r in self.runs("light"):
            trace(r, ctor, 1)
            r.u.mem_write(block, b"\xa5" * 112)
            r.call(INIT, 1, 65535)
            self.assertEqual(r.trace, [(ctor, storage(unit))])
            self.assertEqual(words(r, block, 28), [0] * 12 + [0, 0, 0, FILL] * 4)

    def test_draw_context_colors_and_matrix(self):
        sym = addresses(manifest("draw_context"))
        lookup = "GetRegisteredVar__Q24EAGL13DynamicLoaderPCcRb"
        state, array = "__Q24EAGL12GeoPrimState", "__Q24EAGL9DrawArray"
        for r in self.runs("draw_context"):
            def find_matrix():
                r.tracecall("lookup", r.text(r.rr(3)))
                return NODE

            r.at(lookup, find_matrix)
            trace(r, state, 1)
            trace(r, array, 1)
            base = sym["_19GlobalColorModifier.defaultScale"]
            r.u.mem_write(base, b"\xa5" * 120)
            r.call(INIT, 1, 65535)
            self.assertEqual(r.trace, [("lookup", "EAGL::ViewPort::gpModelViewMatrix"),
                                       (state, sym["sGeoPrimState"]), (array, sym["sDrawArray"])])
            self.assertEqual(r.rf(base, 16), (1,) * 4 + (0,) * 4 + (0, 0, 0, 1) * 2)
            self.assertEqual(words(r, sym["sVertColors"], 2), [0xFFFFFFFF] * 2)
            self.assertEqual(words(r, sym["sGeoPrim"], 6), [sym["rm_SingleDrawGouraud"], 0, FILL, FILL, 1, NODE])

    def test_empty_shadow_pass(self):
        from unicorn import UC_HOOK_MEM_WRITE

        path = native("compartment_draw_shadows")
        if not (path / "compiled.elf").is_file():
            self.skipTest("Build the shadow comparison first")
        # Only the original saves the stack backchain in its 56-byte frame.
        initial_sp = 0x10FF0000
        for r, expected in ((Run(), [(initial_sp - 56, 4, initial_sp)]), (Run(path), [])):
            stores = []
            r.u.hook_add(UC_HOOK_MEM_WRITE, lambda u, access, a, size, v, user: stores.append((a, size, v)))
            r.call("DrawShadows__12CCompartmentR12CDrawContext", NODE, NODE + 0x1000)
            self.assertEqual((r.rr(1), r.rr(3), r.rr(4)), (initial_sp, NODE, NODE + 0x1000))
            self.assertEqual(stores, expected)
