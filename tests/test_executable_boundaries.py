"""Evidence for unsized entries and possible alignment. No matching credit."""

import hashlib
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from audit import load_target
from formats import Elf32


def auxiliary(name):
    spec = json.loads((ROOT / "config/GR8E69/target.json").read_text())
    path = ROOT / "orig/GR8E69" / name
    if not path.is_file():
        raise unittest.SkipTest("Requires the local disc executables")
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != spec["files"][name]["sha256"]:
        raise ValueError("Auxiliary executable differs")
    return Elf32(data)


def executable(image, address, length):
    [section] = [s for s in image.sections if s["flags"] & 6 == 6
                 and s["address"] <= address < address + length <= s["address"] + s["size"]]
    offset = address - section["address"]
    return image.contents(section)[offset:offset + length]


def unique_labels(image):
    names = {}
    for symbol in image.symbols():
        if symbol["section"] and symbol["name"]:
            name = symbol["name"]
            names[name] = symbol if name not in names else None
    return names


class ExecutableBoundaries(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires the local disc executables")
        cls.images = [load_target()[1], auxiliary("MOH3RDC.ELF"), auxiliary("STUBRDVD.ELF")]
        cls.inventory = [(image, unique_labels(image)) for image in cls.images]

    def test_two_names_share_return_before_hardware_init(self):
        for image, labels in self.inventory:
            [section] = [s for s in image.sections if s["name"] == ".init"]
            hardware = labels["__init_hardware"]
            self.assertEqual(hardware["address"] + hardware["size"], section["address"] + section["size"])
            address = hardware["address"] - 4
            for name in ("__premain", "__init_vm"):
                sym = labels[name]
                self.assertEqual((sym["type"], sym["size"], sym["binding"]), (0, 0, 1))
                self.assertEqual((sym["section"], sym["address"]), (section["index"], address))
            self.assertEqual(int.from_bytes(executable(image, address, 4), "big"), 0x4e800020)

    def test_register_saves_and_restores_have_shared_tails(self):
        for image, labels in self.inventory:
            for prefix in ("_savegpr_", "_restgpr_"):
                entries = [labels[prefix + str(i)] for i in range(14, 32)]
                start = entries[0]["address"]
                for i, entry in enumerate(entries):
                    self.assertEqual((entry["address"], entry["size"]), (start + 4*i, 76 - 4*i))
                self.assertEqual(len(executable(image, start, 76)), 76)

    def test_zero_runs_after_returns_are_alignment_candidates(self):
        for i, (image, labels) in enumerate(self.inventory):
            copy_entry = labels["DBcallback"]["address"] - 136
            server = labels["snFileserver"]["address"]
            for entry, length in ((copy_entry, (4, 4, 8)[i]), (server, 8)):
                self.assertEqual(entry % 16, 0)
                prev = int.from_bytes(executable(image, entry - length - 4, 4), "big")
                self.assertEqual(prev, 0x4e800020)
                self.assertEqual(executable(image, entry - length, length), bytes(length))
                self.assertNotEqual(executable(image, entry, 4), bytes(4))

    def test_skinning_windows_in_second_program(self):
        for name, start, length, different in (
            ("SkinGenerateMatrices", 0x801eb9ec, 684, 0),
            ("SkinGeneratePosAndNormalMatrices", 0x801eb800, 216, 1),
        ):
            (main, first), (other, second) = self.inventory[:2]
            self.assertEqual((first[name]["address"], first[name]["size"]), (start, 0))
            self.assertNotEqual(start, second[name]["address"])
            a = executable(main, start, length)
            b = executable(other, second[name]["address"], length)
            self.assertEqual(sum(x != y for x, y in zip(a, b)), different)
            self.assertEqual(int.from_bytes(a[-4:], "big"), 0x4e800020)
