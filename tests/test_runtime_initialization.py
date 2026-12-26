"""Isolated native PPC checks for startup, settings and rendering helpers."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run, ROOT


class RuntimeInitialization(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def machines(self, unit):
        folder = ROOT / "build/reconstruction/units" / unit
        if not (folder / "compiled.elf").exists():
            self.skipTest("Build " + unit)
        yield Run()
        yield Run(folder)

    def test_weapon_selectable(self):
        obj, core = 0x10010000, 0x10020000
        for r in self.machines("settings_selectable"):
            r.wr(obj, core)
            ammo = core + 0x31664 + 24
            for index in (0, 8, 15):
                r.wr(ammo + index * 12, 77)
                r.wr(ammo + index * 12 + 8, 0x12345678)
            for flag in (1, 0):
                r.call("SetIfCurrentWeaponSelectable__13CGameSettingsibi", obj, 77, flag, 1)
                for index in (0, 8, 15):
                    self.assertEqual(r.rd(ammo + index * 12 + 8),
                                     0x12345678 | (flag << 31 if index == 8 else 0))

    def test_dm_reset(self):
        core = 0x10020000
        for r in self.machines("shell_GameSettingsReset"):
            start = core + 0x32078
            r.u.mem_write(start - 4, b"\xaa" * 208)
            r.call("ResetDMStats__17SCoreGameSettings", core)
            self.assertEqual(bytes(r.u.mem_read(start - 4, 208)),
                             b"\xaa" * 4 + bytes(200) + b"\xaa" * 4)

    def test_tar_extension_defaults(self):
        obj = 0x10020000
        for r in self.machines("eagl_tar_extension_ctor"):
            r.u.mem_write(obj, b"\xaa" * 84)
            r.call("__Q24EAGL12TARExtension", obj)
            first = struct.unpack(">8I", r.u.mem_read(obj, 32))
            self.assertEqual(first, (0, 0, 0xaaaaaaaa, 2, 2, 0, 1, 1))
            self.assertEqual(r.rd(obj + 76), 0x00aaaaaa)
            self.assertEqual(r.rd(obj + 80), 0)

    def test_memory_pool_reset(self):
        obj, words = 0x10020000, 0x10021000
        for r in self.machines("memory_pool_reset"):
            r.wr(obj + 4, words)
            r.wr(obj + 12, 3)
            r.wr(obj + 16, 17)
            r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)))
            r.call("Reset__7MemPool", obj)
            self.assertEqual(bytes(r.u.mem_read(words, 16)), b"\xff" * 12 + bytes(4))
            self.assertEqual(r.rd(obj + 16), 0)
