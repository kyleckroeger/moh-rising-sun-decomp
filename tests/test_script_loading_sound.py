"""Isolated GR8E69 class-file relocation and script emitter selection tests."""

import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

ROOT = Path(__file__).resolve().parents[1]
NAME, OUT, INFO, CODE, BASE = 0x10020000, 0x10030000, 0x10100000, 0x10200000, 0x10300000


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class ScriptLoadSoundTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def machines(self, unit):
        path = ROOT / "build/reconstruction/units" / unit
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        for candidate in (None, path):
            with self.subTest(unit=unit, native=bool(candidate)):
                yield Run(candidate)

    def test_class_loading(self):
        for mode in ["local", "inherit", "missing", "parent_error"]:
            for r in self.machines("script_file_read_class"):
                self.load_class(r, mode)

    def load_class(self, r, mode):
        # Construct the two little-endian inputs. Let the target's scalar and
        # pointer ChangeEndian implementations do the actual conversions.
        def put(address, fmt, *values):
            r.u.mem_write(address, struct.pack("<" + fmt, *values))

        parent = mode in ("inherit", "parent_error")
        slot = int(mode != "local")
        obj = INFO + 100
        r.cstring(NAME, "unit")
        put(obj + 88, "HBBII", 1, 0, 255, 2, 264)
        r.u.mem_write(obj + 100, b"\xff" * 64)
        put(INFO + 264, "II", 272, 276)
        r.cstring(INFO + 272, "abc")
        r.cstring(INFO + 276, "hello")
        level = INFO + 284
        put(level + 12, "H", 3 if parent else 1)
        put(level + 20, "HHB", 12, 1, slot)
        bases = level + 28
        states = bases + 4 * (1 + slot)
        if parent:
            put(states, "iii", 42, -2, -1)
            r.cstring(CODE + 36, "base")
        state = states + (12 if parent else 4)
        put(state, "IIIHBBB", 13, 0, 0, 9, 0, 1, 1)
        put(state + 20, "IHBB", 47, 270, 7, 8)
        put(state + 28, "IIHBB", 67, 0x12345678, 5, 9, 10)
        put(CODE + 100, "IIII", 1, 2, 0x11223344, 0xAABBCCDD)

        def load_parent():
            self.assertEqual((r.text(r.rr(3)), r.rr(4)), ("base", 1))
            r.wr(r.rr(5), BASE)
            r.wr(BASE, BASE + 128)
            r.wr(BASE + 88, 1 << 16)
            r.wr(BASE + 128, BASE + 256, 0, BASE + 264)
            r.wr(BASE + 256, BASE + 512)
            r.wr(BASE + 268, BASE + 640)
            return 37 if mode == "parent_error" else 0

        calls = []

        def lookup():
            calls.append(r.rr(3))
            self.assertEqual(r.rr(4), obj)
            return int(r.rr(3) in {0, 31, 32, 511})

        r.string_stubs()
        r.at("sprintf", lambda: r.cstring(r.rr(3), r.text(r.rr(4)) % r.text(r.rr(5))))
        files = {"unit.sin": INFO, "unit.cbs": CODE}
        r.at("TLT_LoadFileFromLevelBigFile__FPCcPi", lambda: files[r.text(r.rr(3))])
        r.at("BSFileLoadClass__FPCcbPP14BSClass_struct", load_parent)
        r.at("BSUtilComputeClassMemoryRequirements__FP14BSClass_struct", lambda: 476)
        r.at("BSFindAnyEventHandler__FUsP14BSClass_struct", lookup)
        status = r.call("BSFileReadClass__FPCcbT1PP14BSClass_struct", NAME, 1, 0, OUT)
        self.assertEqual(r.rd(OUT), obj)
        self.assertEqual(r.rd(obj), level)
        self.assertEqual(r.rd(obj + 96), INFO + 264)
        self.assertEqual(r.text(r.rd(INFO + 268)), "hello")
        self.assertEqual((r.rd(level), r.rd(level + 8)), (bases, states))
        self.assertEqual(r.rd(states), state)
        self.assertEqual((r.rd(state + 4), r.rd(state + 8)), (state + 20, state + 28))
        self.assertEqual((r.rd(state + 20), r.rd(state + 24)), (47, 0x010E0708))
        self.assertEqual((r.rd(state + 32), r.rd(state + 36)), (0x12345678, 0x0005090A))
        if mode in ("missing", "parent_error"):
            self.assertEqual(status, 5 if mode == "missing" else 37)
            self.assertEqual(calls, [])
            return
        self.assertEqual(status, 0)
        if parent:
            self.assertEqual((r.rd(states + 4), r.rd(states + 8)), (BASE + 640, 0))
            self.assertEqual(r.rd(bases), BASE + 512)
        self.assertEqual((r.rd(obj + 76), r.rd(obj + 80), r.rd(obj + 84)), (INFO, CODE, 476))
        self.assertEqual(r.rd(bases + slot * 4), CODE + 108)
        self.assertEqual((r.rd(CODE + 108), r.rd(CODE + 112)), (0x11223344, 0xAABBCCDD))
        self.assertEqual(calls, list(range(512)))
        mask = [r.rd(obj + 100 + i * 4) for i in range(16)]
        self.assertEqual(mask, [0x80000001, 1] + [0] * 13 + [0x80000000])

    def test_event_emitter(self):
        for attached, soldier, dialog, handle in [
            (False, False, True, 0),
            (True, False, True, 71),
            (True, True, False, 72),
            (True, True, True, 73),
        ]:
            for r in self.machines("script_sound_from_trigger"):
                node = NAME if attached else 0
                r.wr(NAME, BASE)
                r.slot(BASE, 352, lambda: NAME if soldier else 0)
                r.wf(OUT, 1.0, -2.0, 3.0)
                r.at("__21ScriptSoundAliasEvent", lambda: r.wr(r.rr(3) + 32, BASE + 512))
                r.at("__27ScriptDialogSoundAliasEvent", lambda: r.wr(r.rr(3) + 32, BASE + 768))
                r.at("_._9IObserver", lambda: None)
                r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), 4.0, 5.0, 6.0))
                r.at("SetSceneNode__21SceneNodeSoundEmitterP10ISceneNode",
                     lambda: r.tracecall("node", r.rr(4)))
                r.at("SetPosition__20PositionSoundEmitterRC8CVector3",
                     lambda: r.tracecall("fixed", *r.rf(r.rr(4))))

                def send():
                    event = r.rr(3)
                    self.assertEqual((r.rd(event + 16), r.rd(event + 20)), (INFO, 8))
                    self.assertEqual(r.rd(event + 36), 42)
                    return handle

                table = BASE + (768 if soldier and dialog else 512)
                r.slot(table, 40, lambda: r.tracecall("emitter", r.rd(r.rr(3) + 32)))
                r.slot(table, 16, send)
                result = r.call(
                    "PlaySoundFromTriggerOrObject2__FP13TriggerObjectP8BSObjectPvUiiR8CVector3b",
                    CODE, INFO, node, 42, 8, OUT, dialog,
                )
                self.assertEqual(result, handle or 0xFFFFFFF4)
                first = ("node", NAME) if attached else ("fixed", 5.0, 3.0, 9.0)
                self.assertEqual(r.trace, [first, ("emitter", table)])

    def test_weapon_bring_in(self):
        for r in self.machines("script_weapon_bring_in"):
            stack, slots = r.script([NAME])
            r.wr(NAME + 0x2EC, INFO)

            def weapon_type():
                self.assertEqual(r.rr(3), INFO)
                return 73

            def send():
                event = r.rr(3)
                self.assertEqual(r.rd(event + 60), 73)
                self.assertEqual(r.u.mem_read(event + 16, 12), bytes(12))
                self.assertEqual(r.rf(event + 52, 1), (1.0,))
                return 45

            r.at("GetWeaponSoundType__C7CWeapon", weapon_type)
            r.at("SendEvent__22ChangeWeaponSoundEvent", send)
            r.call("BIFunc_PlayWeaponBringInSound__FPPiPv", stack, 0)
            self.assertEqual((r.rd(stack), r.rd(slots)), (slots, 45))
