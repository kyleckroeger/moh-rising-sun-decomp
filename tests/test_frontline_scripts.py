"""Optional original/native PowerPC checks for script arguments and side effects.

Uses the pinned GR8E69 image and Unicorn, with external game calls stubbed.
"""

import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run


def native(name):
    directory = ppc.ROOT / "build/reconstruction/units" / name
    if name == "script_add_player_ammo":
        directory = ppc.BASE / ("compare_" + name)
    if not (directory / "compiled.elf").is_file():
        raise unittest.SkipTest("Run reconstruct.py and comparisons.py first")
    return directory


class FrontlineScripts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ppc.ROOT / "orig/GR8E69/MOH3RDVD.ELF").is_file():
            raise unittest.SkipTest("Requires Unicorn and the pinned original")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, unit, execute):
        candidate = native(unit)
        original = execute(Run())
        self.assertEqual(original, execute(Run(candidate)))
        return original

    def test_ammo_inventory_and_thrown_fallback(self):
        player, obj, weapon = 0x10030000, 0x10040000, 0x10050000
        vt, handler, text = 0x10060000, 0x10070000, 0x10080000
        crc = 0xABCD1234

        def execute(r):
            stack, slots = r.script([crc, 0x10003, notify, message])
            r.wr(player, vt)
            r.wr(player + 3704, weapon)
            r.u.mem_write(player + 4314, b"\x00\x03")
            r.wr(weapon + 776, crc if source != "mismatch" else 0)
            r.wr(obj + 748, 0 if source == "empty" else weapon)
            r.wr(obj + 1008, 0x80)
            r.wr(ppc.symbols["g_pPopUpMessageHandler"]["address"], handler)
            r.at("GetPlayer__C6CScenei", lambda: player)
            r.at(
                "GetWeaponByCRC__C13CPlayerObjecti",
                lambda: obj if source in ("inventory", "empty") else 0,
            )
            r.at("AddAmo__7CWeapons", lambda: r.tracecall("add", r.rr(3), r.rr(4)))
            r.at("IsSelectable__C19CPlayerWeaponObject", lambda: selectable)
            r.at("DoneReloading__19CPlayerWeaponObject", lambda: r.tracecall("reload"))

            def get_string():
                r.tracecall("string", r.rr(3), r.rr(4))
                return text

            r.at("GetString__17CUserMessageTablei", get_string)
            r.at(
                "appendMessageToPrompt__FPCci",
                lambda: r.tracecall("append", r.rr(3), r.rr(4)),
            )
            r.at(
                "displayPromptBuffer__Fsf",
                lambda: r.tracecall("display", r.rr(3), r.fr(1)),
            )
            r.at("GetCurrentWeapon__C13CPlayerObject", lambda: current)
            r.slot(vt, 256, lambda: r.tracecall("event", r.rr(4), r.rr(5), r.rr(6)))
            r.at(
                "CycleWeapon__13CPlayerObjectii",
                lambda: r.tracecall("cycle", r.rr(4), r.rr(5)),
            )
            r.call("BIFunc_AddPlayerAmmo__FPPiPv", stack, 0)
            return r.rd(stack) - slots, r.rd(obj + 944), r.rd(obj + 1008), r.trace

        for source, selectable, notify, message, current in (
            ("inventory", 0, 1, 81, 0),
            ("inventory", 0, 1, -1, weapon),
            ("inventory", 0, 0, 81, 0),
            ("inventory", 1, 1, 81, weapon),
            ("empty", 0, 1, 81, 0),
            ("thrown", 0, 1, 81, 0),
            ("mismatch", 0, 1, 81, 0),
        ):
            with self.subTest(
                source=source, message=message, notify=notify, current=current
            ):
                popped, state, flags, calls = self.compare(
                    "script_add_player_ammo", execute
                )
                self.assertEqual(popped, 0)
                self.assertEqual(
                    ("add", weapon, 3) in calls, source in ("inventory", "thrown")
                )
                enable = source == "inventory" and notify and not selectable
                self.assertEqual(flags, 0x20000080 if enable else 0x80)
                self.assertEqual(("display", 3, -1.0) in calls, enable and message >= 0)
                switch = source == "inventory" and not current
                self.assertEqual(state, 3 if switch else 0)
                self.assertEqual(("event", 164, 0, 0) in calls, switch)
                if switch:
                    self.assertEqual(calls[-1], ("cycle", 1, 0))

    def test_blink_state_timing(self):
        obj, vt, soldier = 0x10030000, 0x10040000, 0x10050000

        def execute(r):
            stack, slots = r.script([state])
            r.wr(obj, vt)
            r.slot(vt, 352, lambda: soldier)
            r.wf(soldier + 3996, *([33.0] * 6))
            r.call("BIFunc_SetBlinkState__FPPiPv", stack, obj)
            return r.rd(stack) - slots, r.rf(soldier + 3996, 6)

        for state in range(-1, 10):
            with self.subTest(state=state):
                popped, timing = self.compare("script_set_blink_state", execute)
                self.assertEqual((popped, timing[0]), (0, 0.0))
                if state in (0, 8):
                    self.assertEqual(timing[1:], (0.0, 0.0, 0.0, 86400.0, 0.0))
