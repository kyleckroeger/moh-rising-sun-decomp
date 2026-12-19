"""Run GR8E69 and native helpers in isolation with optional Unicorn.

The tests supply a simulated retrace, static allocations and external services.
They check memory and call ordering without starting the game.
"""

import struct
import unittest
from pathlib import Path

import test_explosion_grenade as ppc

ROOT = Path(__file__).resolve().parents[1]
UNITS = ROOT / "build/reconstruction/units"
OBJ = 0x10010000
NPC = 0x10020000
PLAYER = 0x10030000


def address(name):
    return ppc.symbols[name]["address"]


def memory(run, start, size):
    return bytes(run.u.mem_read(start, size))


class FrontlineHelpers(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if ppc.Uc is None or not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires GR8E69 and optional Unicorn")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, cases, execute):
        path = UNITS / unit
        if not (path / "compiled.elf").exists():
            self.skipTest("Run reconstruct.py first")
        for case in cases:
            with self.subTest(case=case):
                for code in (None, path):
                    with self.subTest(image="original" if code is None else "native"):
                        execute(ppc.Run(code), *case)

    def test_screen_swap(self):
        from unicorn import UC_HOOK_MEM_READ

        def execute(r, previous, current, next_frame, delay):
            swap = address("g_bSwap")
            last = address("g_WaitFrameNum")
            frame = address("_7CScreen.m_sFrameNum")
            r.wr(last, previous)
            r.wr(frame, current)
            r.wr(swap, 0)
            self.assertEqual(r.call("Flip__7CScreen", OBJ), 0)
            self.assertEqual(r.rd(swap), 1)

            # A retrace can release Wait after several spins. The frame
            # counter can also change between the elapsed and saved reads.
            if not delay:
                r.wr(swap, 0)
            reads = {swap: 0, frame: 0}

            def on_read(uc, access, location, size, value, user_data):
                reads[location] += 1
                if location == swap and reads[swap] == delay + 1:
                    r.wr(swap, 0)
                if location == frame and reads[frame] == 2:
                    r.wr(frame, next_frame)

            for location in reads:
                r.u.hook_add(UC_HOOK_MEM_READ, on_read, begin=location, end=location)
            r.at("Update__6CFaderf", lambda: r.tracecall("fade", r.fr(1), r.rd(last)))
            elapsed = (current - previous) & 0xFFFFFFFF
            single = struct.unpack(">f", struct.pack(">f", elapsed))[0]
            self.assertEqual(r.call("Wait__7CScreen", OBJ), elapsed)
            self.assertEqual(reads, {swap: delay + 1, frame: 2})
            self.assertEqual(r.trace, [("fade", single, next_frame)])
            self.assertEqual(r.rd(last), next_frame)

        self.check(
            "screen_swap",
            [
                (11, 11, 11, 0),
                (10, 15, 16, 2),
                (0xFFFFFFFE, 1, 2, 3),
                (1, 0, 0, 1),
            ],
            execute,
        )

    def test_device_init(self):
        def execute(r, fill):
            # Include unchanged bytes surrounding all four embedded devices
            # and the contiguous global port arrays and last-good byte.
            size = 0x23C0
            pattern = bytes([fill])
            expected = bytearray(pattern * (size + 8))
            r.u.mem_write(OBJ - 4, bytes(expected))
            for i in range(4):
                start = 4 + i * 0x8EC
                expected[start] = 0xFF
                expected[start + 0x8DC : start + 0x8EC] = bytes(16)
            expected[4 + 0x23B0] = 0
            struct.pack_into(">III", expected, 4 + 0x23B4, 1, 0, 0)

            ports = address("g_port_state_prev")
            self.assertEqual(address("g_port_state_cur"), ports + 16)
            self.assertEqual(address("g_port_last_known_good"), ports + 32)
            r.u.mem_write(ports - 4, pattern * 40)
            self.assertEqual(r.call("__14CDeviceManager", OBJ), OBJ)
            self.assertEqual(memory(r, OBJ - 4, size + 8), bytes(expected))
            self.assertEqual(
                memory(r, ports - 4, 40),
                pattern * 4 + bytes(32) + b"\xff" + pattern * 3,
            )

        self.check("device_init", [(0xA5,), (0x5A,)], execute)

    def test_weapon_factory_init(self):
        def execute(r, npc_result, player_result):
            npc = address("g_pStaticObjectMuzzleFlashNPC")
            player = address("g_pStaticObjectMuzzleFlashPlayer")
            sentinel = 0x77777777
            r.wr(npc, sentinel)
            r.wr(player, sentinel)
            r.wr(OBJ + 0x3C, sentinel, 0, sentinel)
            for stage in (
                "LoadWeaponParameters",
                "LoadWeaponGUISprites",
                "LoadWeaponObjects",
            ):
                r.at(
                    stage + "__14CWeaponFactory",
                    lambda stage=stage: r.tracecall(stage, r.rr(3)),
                )
            r.at(
                "Init__18CGameObjectFactoryiif",
                lambda: r.tracecall(
                    "pool", r.rr(3), r.rr(4), r.rr(5), r.fr(1), r.rd(OBJ + 0x40)
                ),
            )
            allocations = iter((npc_result, player_result))

            def allocate():
                r.tracecall(
                    "allocate",
                    r.rr(3),
                    r.rr(4),
                    r.rr(5),
                    r.rd(OBJ + 0x40),
                    r.rd(npc),
                    r.rd(player),
                )
                return next(allocations)

            r.at(
                "AllocateStaticObject__20CStaticObjectFactoryiiP10PickupInfo", allocate
            )
            r.call("Init__14CWeaponFactory", OBJ)
            self.assertEqual(
                r.trace,
                [
                    ("LoadWeaponParameters", OBJ),
                    ("LoadWeaponGUISprites", OBJ),
                    ("LoadWeaponObjects", OBJ),
                    ("pool", OBJ + 0x20, 976, 150, 0.0, 0),
                    ("allocate", 0xB095BE01, 0xFFFFFFFF, 0, 1, sentinel, sentinel),
                    ("allocate", 0xAE37DA9C, 0xFFFFFFFF, 0, 1, npc_result, sentinel),
                ],
            )
            self.assertEqual((r.rd(npc), r.rd(player)), (npc_result, player_result))
            self.assertEqual(
                memory(r, OBJ + 0x3C, 12), struct.pack(">III", sentinel, 1, sentinel)
            )

        self.check(
            "weapon_factory_init", [(NPC, PLAYER), (0, PLAYER), (NPC, 0)], execute
        )

    def test_camera_dtor(self):
        def execute(r, script, flags):
            slot = OBJ + 0x2B0
            sentinel = 0xA5A5A5A5
            r.wr(slot - 4, sentinel, script, sentinel)
            r.at(
                "DestroyBSObject__FP8BSObject",
                lambda: r.tracecall("script", r.rr(3), r.rd(OBJ), r.rd(slot)),
            )
            r.at(
                "_._9IObserver",
                lambda: r.tracecall(
                    "observer", r.rr(3), r.rr(4), r.rd(OBJ), r.rd(slot)
                ),
            )
            r.call("_._7CCamera", OBJ, flags)
            expected = []
            if script:
                expected.append(("script", script, address("_vt.7CCamera"), script))
            expected.append(("observer", OBJ, flags, address("_vt.10ISceneNode"), 0))
            self.assertEqual(r.trace, expected)
            self.assertEqual(
                memory(r, slot - 4, 12), struct.pack(">III", sentinel, 0, sentinel)
            )

        self.check("camera_dtor", [(0, 0), (0, 2), (PLAYER, 0), (PLAYER, 1)], execute)


if __name__ == "__main__":
    unittest.main()
