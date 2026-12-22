"""AI-assisted GR8E69 campaign probes. See docs/research/mac-port-pathing.md
and mac-port-hit-credit.md. No disc inputs are needed for the reader tests.
"""

import csv
import os
import struct
import tempfile
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from mac_port.disc import Disc, Image


class TestCampaignReader(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name) / "image"

    def test_sparse_reads(self):
        """An omitted CISO block must not shift the next block in logical space."""
        block = 2**21
        with self.path.open("wb") as f:
            f.write(b"CISO" + struct.pack("<I", block) + bytes((1, 0, 1)))
            f.seek(32768 + block - 2)
            f.write(b"abcd")
            f.truncate(32768 + 2 * block)
        image = Image(self.path)
        self.assertEqual(image.read(block - 2, 4), b"ab\0\0")
        self.assertEqual(image.read(2 * block - 2, 4), b"\0\0cd")
        self.assertEqual(image.read(block - 2, block + 4), b"ab" + bytes(block) + b"cd")

    def test_incomplete_image(self):
        header = b"CISO" + struct.pack("<I", 2**21) + bytes((1,))
        self.path.write_bytes(header.ljust(32768, b"\0"))
        with self.assertRaisesRegex(ValueError, "Truncated"):
            Image(self.path)

    def test_executable_identity(self):
        """A plausible header alone must not admit another executable."""
        header = bytearray(0x440)
        header[:8] = b"GR8E69\1\0"
        header[28:32] = bytes.fromhex("c2339f3d")
        name = b"MOH3RDVD.ELF\0"
        size = 24 + len(name)
        struct.pack_into(">II", header, 0x424, len(header), size)
        root = struct.pack(">III", 0x01000000, 0, 2)
        entry = struct.pack(">III", 0, len(header) + size, 4)
        self.path.write_bytes(header + root + entry + name + b"test")
        self.assertEqual(Disc(self.path, 2, b"test").number, 2)
        with self.assertRaisesRegex(ValueError, "differs from the pinned target"):
            Disc(self.path, 2, b"fake")

    def test_identity_and_bounds(self):
        header = bytearray(0x440)
        header[:8] = b"GR8E69\0\0"
        header[28:32] = bytes.fromhex("c2339f3d")
        self.path.write_bytes(header)
        self.assertEqual(Image(self.path).read(0, 8), header[:8])
        with self.assertRaises(ValueError):
            Image(self.path).read(0x43F, 2)
        with self.assertRaisesRegex(ValueError, "Disc 2"):
            Disc(self.path, 2, b"")


class CampaignChecks:
    """Each disc can be tested independently against the same pinned ELF."""

    @classmethod
    def setUpClass(cls):
        filename = os.environ.get(f"MOHRS_DISC{cls.number}")
        if not filename:
            raise unittest.SkipTest(f"Set MOHRS_DISC{cls.number} to a local image")
        if not ppc.Uc:
            raise unittest.SkipTest("Requires Unicorn")
        _, original = ppc.load_target()
        cls.disc = Disc(filename, cls.number, original.data)
        cls.addClassCleanup(setattr, ppc, "original", ppc.original)
        cls.addClassCleanup(setattr, ppc, "symbols", ppc.symbols)
        ppc.original = original
        ppc.symbols = {s["name"]: s for s in original.symbols() if s["section"]}
        from mac_port import hit_credit, pathing

        cls.pathing = pathing
        cls.hits = hit_credit
        cls.addClassCleanup(hit_credit.load_level.cache_clear)
        cls.addClassCleanup(pathing.addr.cache_clear)

    def trace(self, name, cases, count):
        rows = list(cases)
        self.assertEqual(len(rows), count, name)
        if os.environ.get("MOHRS_WRITE_TRACES") == "1":
            directory = ppc.ROOT / "scratch" / "mac-port" / f"disc{self.number}"
            directory.mkdir(parents=True, exist_ok=True)
            with (directory / f"{name}.csv").open("w", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
                writer.writeheader()
                writer.writerows(rows)
        return rows

    def test_navigation_layouts(self):
        expected = {1: [42, 0, 710, 2671, 1978, 686], 2: [1320, 481, 575]}[self.number]
        rows = self.trace("layouts", self.pathing.inventory(self.disc), len(expected))
        self.assertEqual([row["areas"] for row in rows], expected)
        self.assertEqual(
            sum(row["paired_transitions"] for row in rows), 6 if self.number == 1 else 2
        )

    def test_buddy_bumps(self):
        self.trace("bump", self.pathing.bump(self.disc), 6)

    def test_stall_recovery(self):
        rows = self.trace("stalls", self.pathing.stalls(self.disc), 16)
        for row in rows:
            if row["input"] in ("steady", "alternating"):
                self.assertAlmostEqual(row["displacement_before_end"], 1.2, places=3)
            if row["outcome"] == "set_position":
                self.assertAlmostEqual(
                    row["jump_distance"] + row["displacement_before_end"],
                    row["first_waypoint_distance"],
                    places=2,
                )

    def test_door_height(self):
        """Compare identical source offsets in native and vertically translated scenes."""
        records = (
            row
            for level in self.pathing.BUDDY_LEVELS[self.number]
            for row in self.pathing.doors(self.disc, level)
        )
        rows = self.trace("doors", records, 30 if self.number == 1 else 114)
        for mode in ("original", "rebased"):
            subset = [x for x in rows if x["model"] == mode]
            observed = (sum(x["found"] for x in subset), sum(x["setup"] == 0 for x in subset))
            expected = {
                1: {"original": (12, 1), "rebased": (8, 1)},
                2: {"original": (57, 41), "rebased": (46, 0)},
            }
            self.assertEqual(observed, expected[self.number][mode])
        if self.number == 1:
            hotel = [x for x in rows if x["level"] == 5 and x["angle_deg"] == 90]
            self.assertEqual([(x["setup"], x["z_only_setup"]) for x in hotel], [(0, 0)] * 2)
            cave = [x for x in rows if x["cell"] == 1974 and x["angle_deg"] == 180]
            self.assertEqual([x["output_network"] for x in cave], [0, 3])
            self.assertEqual([x["xy_from_player"] for x in cave], [1.5057, 8.1606])
        if self.number == 2:
            carrier = [x for x in rows if x["level"] == 9 and x["model"] == "original"]
            self.assertEqual(len(carrier), 49)
            failed = [x for x in carrier if x["setup"] == 0]
            self.assertEqual(len(failed), 41)
            self.assertEqual(len({x["door"] for x in failed}), 6)
            self.assertTrue(all(x["z_only_setup"] == 1 for x in failed))
            example = [x for x in rows if x["cell"] == 143 and x["angle_deg"] == 180]
            self.assertEqual([x["setup"] for x in example], [0, 1])
            self.assertEqual([x["output_network"] for x in example], [0, 1])
            self.assertLess(example[0]["xy_from_player"], 3)
            self.assertGreater(example[1]["xy_from_player"], 6)

    def test_hit_credit_and_medals(self):
        rows = self.trace("hits", self.hits.scenarios(self.disc), 53 if self.number == 1 else 4)
        if self.number == 2:
            self.assertEqual(
                [(x["hits"], x["has_medal_after"]) for x in rows], [(85, 1), (84, 0)] * 2
            )
            self.assertEqual(
                [
                    (x["timer_before_last"], x["counter_before_last"], x["event40_group_counts"])
                    for x in rows
                ],
                [(0, 0, "1/2/3/1/2/3"), (0, 3, "1/2/3/4/5/6")] * 2,
            )
        else:
            self.assertEqual(
                [x["event40_group_counts"] for x in rows[:6]], ["1/2", "1/1", "1/1"] * 2
            )
            crossing = [x for x in rows if x["case"].startswith("cross_shotguns_")]
            self.assertEqual([x["last_hit_credit"] for x in crossing], [0, 3, 1, 1])
            self.assertLess(crossing[1]["timer_before_last"], 0)
            self.assertEqual(
                [(x["hits"], x["has_medal_after"]) for x in rows[:6]],
                [(74, 0), (75, 1), (75, 1)] * 2,
            )


class TestCampaignDisc1(CampaignChecks, unittest.TestCase):
    number = 1

    def test_pistol_pete_routes(self):
        self.trace("routes", self.pathing.routes(self.disc), 18)

    def test_buddy_zone_backtracking(self):
        self.trace("buddy_zones", self.pathing.zones(self.disc), 12)

    def test_tank_trigger_membership(self):
        self.trace("tank", self.pathing.tank(self.disc), 3)


class TestCampaignDisc2(CampaignChecks, unittest.TestCase):
    number = 2
