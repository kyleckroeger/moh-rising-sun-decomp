"""Optional original/native PowerPC tests for script, scene, AI and UI work.

The pinned original and Unicorn are required. The tested routines run in
isolation with the external game calls stubbed or recorded.
"""

import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from test_sound_controls import native as native_unit


def native(name):
    path = native_unit(name)
    if not (path / "compiled.elf").is_file():
        raise unittest.SkipTest("Run reconstruct.py and comparisons.py first")
    return path


def address(symbol):
    return ppc.symbols[symbol]["address"]


def snapshot(r, start, count):
    return bytes(r.u.mem_read(start, count))


class FrontlineMid(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ppc.ROOT / "orig/GR8E69/MOH3RDVD.ELF").is_file():
            raise unittest.SkipTest("Requires Unicorn and the pinned original")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, name, execute):
        candidate = native(name)
        original = execute(Run())
        self.assertEqual(original, execute(Run(candidate)))
        return original

    def test_thread_context(self):
        thread, obj, level, inst = 0x10020000, 0x10030000, 0x10040000, 0x10050000
        basic, vtable, node = 0x10060000, 0x10070000, 0x10080000
        saved = (
            "g_piCodeBase",
            "g_piStackTop",
            "g_piFrame",
            "g_piIP",
            "g_piGlobals",
            "g_ppsteStateEntries",
            "g_pBSObject",
            "g_pbmtThread",
            "g_pObj",
            "g_iCurrentBIFIndex",
        )

        def execute(r):
            for i, name in enumerate(saved):
                r.wr(address(name), 100 + i)
            r.wr(obj + 32, basic if has_node else 0)
            r.wr(basic, vtable)
            r.slot(vtable, 40, lambda: node)
            r.wr(level, 7, 0, 8)
            r.wr(thread, 1, 2, 3, inst, 0, level, 0, 0x120003)
            r.wr(inst, 0x12340006, 0xABCD0006)

            def step():
                r.tracecall("step", *(r.rd(address(k)) for k in saved))
                r.wr(address("g_iCurrentBIFIndex"), 23)
                r.wr(address("g_piIP"), r.rd(address("g_piIP")) + 4)
                r.wr(address("g_iStopThread"), int(len(r.trace) == 2))

            r.wr(address("g_bocfOpCodeFuncs") + 6 * 4, r.callback(0x10090000, step))
            ret = r.call(
                "BSExecuteThread__FP8BSObjectP22BSMachineThread_struct", obj, thread
            )
            self.assertEqual(r.rd(address("g_iStopThread")), 0)
            self.assertEqual([r.rd(address(k)) for k in saved], list(range(100, 110)))
            return ret, r.rd(thread + 12), r.rd(thread + 28), r.trace

        for has_node in (False, True):
            ret, ip, flags, trace = self.compare("script_thread_execute", execute)
            self.assertEqual((ret, ip, flags), (0, inst + 8, 0x120002))
            self.assertEqual(
                trace[0],
                (
                    "step",
                    7,
                    2,
                    1,
                    inst,
                    3,
                    8,
                    obj,
                    thread,
                    node if has_node else 0,
                    109,
                ),
            )

    def test_popups(self):
        from unicorn import UC_HOOK_MEM_WRITE

        obj = 0x10030000

        def execute(r):
            r.u.mem_write(obj, b"\xca" * 80)
            r.wr(address("g_bCoopMultiplayer"), coop)
            r.wr(address("g_bInMultiplayerMode"), mp)
            r.wf(address("_7CScreen.m_sWidthScale"), width)
            r.wf(address("_7CScreen.m_sHeightScale"), height)
            r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)))
            # Both IDs finish at -1. Record the two halfword writes to distinguish their order.
            writes = []
            r.u.hook_add(UC_HOOK_MEM_WRITE,
                         lambda u, access, a, size, v, user: writes.append((a - obj, size)),
                         begin=obj + 26, end=obj + 29)
            r.call(symbol, obj)
            self.assertEqual(writes, [(28, 2), (26, 2)])
            return snapshot(r, obj, 80)

        for name, symbol in (
            ("popup_message_ctor", "__12PopUpMessage"),
            ("popup_message_reset", "Reset__12PopUpMessage"),
        ):
            for coop, mp, duration in (
                (0, 0, 5.0),
                (0, 1, 1.0),
                (1, 0, 3.5),
                (1, 1, 3.5),
            ):
                for width, height in ((1.25, 1.5), (1.0, 1.0), (0.5, 0.75),
                                      (1.75, 0.0), (1.0625, 0.984375)):
                    with self.subTest(name=name, coop=coop, multiplayer=mp, width=width, height=height):
                        data = self.compare(name, execute)
                        y = int(3 * height)
                        self.assertEqual(struct.unpack_from(">HH", data, 2), (int(320 * width), y))
                        self.assertEqual(struct.unpack_from(">HH", data, 18), (y, int(89 * height)))
                        self.assertEqual(struct.unpack_from(">f", data, 8)[0], duration)
                        self.assertEqual(data[26:78], b"\xff" * 4 + bytes(48))

    def test_quaternion_trace_and_largest_diagonal(self):
        obj, mat = 0x10030000, 0x10040000

        def execute(r):
            for i in range(3):
                r.wf(mat + 16 * i, *rows[i])
            r.at("sqrtf", r.sqrt)
            r.at("Normalize__11CQuaternion", lambda: r.tracecall("normalize", r.rr(3)))
            r.call("SetFromMatrix__11CQuaternionRC7CMatrix", obj, mat)
            return snapshot(r, obj, 16), r.trace

        for rows in (
            ((1, 0, 0), (0, 1, 0), (0, 0, 1)),
            ((1, 0, 0), (0, -1, 0), (0, 0, -1)),
            ((-1, 0, 0), (0, 1, 0), (0, 0, -1)),
            ((-1, 0, 0), (0, -1, 0), (0, 0, 1)),
            ((0, 1, 0), (0, 0, 1), (1, 0, 0)),
            ((0.8, -0.6, 0), (0.6, 0.8, 0), (0, 0, 1)),
        ):
            data, calls = self.compare("quaternion_from_matrix", execute)
            self.assertEqual(calls, [("normalize", obj)])
            self.assertAlmostEqual(
                sum(v * v for v in struct.unpack(">4f", data)), 1.0, places=5
            )

    def test_compartment_planes(self):
        obj, header, bounds, planes = 0x10030000, 0x10040000, 0x10050000, 0x10060000

        def execute(r):
            r.wr(obj + 168, header)
            r.wr(header + 76, bounds)
            r.wf(bounds + 12, 2, 3, 4, 1, 0, 0, 0, 1, 0, 0, 0, 1, x, 0, 0)
            r.wr(address("g_pFrustum"), planes if active else 0)
            r.wf(planes + 9 * 32, 1, 0, 0, 1, 0)
            return r.call("IsVisible__C12CCompartmentR12CDrawContext", obj, 0)

        for active, x, visible in (
            (False, 0, 0),
            (True, -3, 1),
            (True, 2, 1),
            (True, 3, 0),
        ):
            self.assertEqual(self.compare("compartment_is_visible", execute), visible)

    def test_static_frame_events(self):
        obj = 0x10030000

        def execute(r):
            r.wr(obj + 536, 0x2000000 if reverse else 0)
            r.wr(obj + 564, 77, 0, end, 5)
            r.wf(obj + 580, 0.25)
            r.wr(obj + 584, 2, start)
            r.at(
                "TriggerScriptEvent__13CStaticObjectUsPvb",
                lambda: r.tracecall("event", r.rr(4)),
            )
            r.fw(1, 4.0)
            r.call("AnimUpdate__13CStaticObjectf", obj)
            return snapshot(r, obj + 564, 28), r.trace

        for reverse, start, end, expected in (
            (0, 4, 0, 1),
            (1, 1, 0, 4),
            (0, 2, 4, 3),
            (1, 3, 1, 1),
        ):
            data, events = self.compare("scene_StaticObjectAnimUpdate", execute)
            self.assertEqual(struct.unpack_from(">I", data, 24)[0], expected)
            self.assertEqual(events, [("event", 77)] if end else [])

    def test_soldier_expression_and_timer(self):
        obj = 0x10030000

        def execute(r):
            r.wr(obj + 732, done)
            r.wr(obj + 3964, 2, 5)
            r.wf(
                obj + 3972,
                blend,
                0.2,
                0.6,
                0.8,
                rate,
                0.3,
                timer,
                2,
                4,
                0.5,
                0.25,
                0.125,
            )
            r.wr(obj + 4036, 1)
            r.at(
                "UpdateAnimation__11CAnimObjectf", lambda: r.tracecall("base", r.fr(1))
            )
            r.at("MathFunRandomReal__Fff", lambda: r.fw(1, 3.0))
            r.at(
                "Update__14CJawControllerf",
                lambda: r.tracecall("jaw", r.rr(3), r.fr(1)),
            )
            r.fw(1, 1.0)
            r.call("UpdateAnimation__14CSoldierObjectf", obj)
            return snapshot(r, obj + 3964, 76), r.trace

        for done, blend, rate, timer in (
            (0, 0, 0, 0),
            (1, 0.4, 0.5, 0),
            (0, 0.1, -0.5, 2),
        ):
            data, events = self.compare("scene_SoldierUpdateAnimation", execute)
            self.assertEqual(data[-4:], bytes(4))
            self.assertEqual(events, [("base", 1.0), ("jaw", obj + 4264, 1.0)])

    def test_light_radius_and_position(self):
        obj, rec = 0x10030000, 0x10040000

        def execute(r):
            r.wf(rec + 16, 1.5, -2.0, 4.25)
            r.u.mem_write(rec + 46, struct.pack(">h", radius))
            r.wr(obj + 228, 0xFFFFFFFF)
            r.at("__6CLight", lambda: obj)
            r.at(
                "SetPosition__6CLightRC8CVector3",
                lambda: r.tracecall("pos", *r.rf(r.rr(4), 4)),
            )
            r.call("__18CPropertyAnimLightP24MOH_animatedLight_Struct", obj, rec)
            return r.rf(obj + 220, 1)[0], r.rd(obj + 224), r.rd(obj + 228), r.trace

        for radius in (128, 0, -16):
            result = self.compare("light_transforms", execute)
            self.assertEqual(
                result, (radius / 16, rec, 0x7FFF, [("pos", 1.5, -2.0, 4.25, 1.0)])
            )

    def test_yaw(self):
        obj = 0x10030000

        def execute(r):
            r.wr(address("_7CMatrix.s_ClassInit"), 1)
            r.wf(obj + offset, 3.0)
            r.wf(obj + transform + 48, 4, 3, 2, 1)
            r.at(
                "SetPos__7CMatrixRC8CVector3",
                lambda: r.tracecall("position", *r.rf(r.rr(4))),
            )
            r.at(
                "BuildRot__7CMatrixRC8CVector3f",
                lambda: r.tracecall("turn", *r.rf(r.rr(4)), r.fr(1)),
            )
            r.at("__as__7CMatrixRC7CMatrix", lambda: r.rr(3))
            r.at("Multiply__7CMatrixRC7CMatrixT1", lambda: r.tracecall("multiply"))
            r.fw(1, angle)
            r.call(symbol, obj)
            return r.rf(obj + offset, 1)[0], r.trace

        for name, symbol, offset, transform in (
            ("player_yaw", "Yaw__13CPlayerObjectf", 628, 80),
            ("scene_AnimObjectYaw", "Yaw__11CAnimObjectf", 344, 208),
        ):
            for angle in (0.5, -8.0, 14.25):
                heading, calls = self.compare(name, execute)
                expected = 3.0 + angle
                if offset == 344:
                    expected = math.remainder(expected, 2 * math.pi)
                self.assertAlmostEqual(heading, expected, places=5)
                self.assertEqual(calls[-1], ("position", 4, 3, 2))

    def test_collision_visitor(self):
        checker, node, vt, volume, vvt = (
            0x10030000,
            0x10040000,
            0x10050000,
            0x10060000,
            0x10070000,
        )

        def execute(r):
            r.wr(node, vt)
            r.wr(volume, vvt)
            r.wr(checker + 96, 1, ignore)
            r.wf(checker + 104, 100, 70)
            r.wr(checker + 116, node if skip else 0)
            r.at("__10CCollision", lambda: r.rr(3))
            r.at("_._10CCollision", lambda: None)
            r.slot(vt, 232, lambda: kind)
            r.slot(vt, 144, lambda: volume)

            def test():
                r.wf(r.rr(5) + 12, 0.25)
                return 2

            r.slot(vvt, 72, test)
            hit = r.call(
                "Visit__24MechanicCollisionCheckerR10ISceneNode", checker, node
            )
            return hit, r.rf(checker + 108, 1)[0]

        for kind, ignore, skip, hit in (
            (0, 0, 0, 1),
            (0, 0, 1, 0),
            (14, 0, 0, 0),
            (15, 1, 0, 0),
            (17, 0, 0, 1),
        ):
            self.assertEqual(
                self.compare("ai_MechanicCollisionVisit", execute),
                (hit, 25 if hit else 70),
            )
