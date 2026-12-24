"""Boundary evidence for unsized entries and possible alignment."""

import hashlib
import json
import struct
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from audit import load_target
from dependencies import branch
from formats import Elf32
from sn_assembly import check_alignment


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
                check_alignment(image, entry - length, entry)
                self.assertEqual(entry % 16, 0)
                prev = int.from_bytes(executable(image, entry - length - 4, 4), "big")
                self.assertEqual(prev, 0x4e800020)
                self.assertEqual(executable(image, entry - length, length), bytes(length))
                self.assertNotEqual(executable(image, entry, 4), bytes(4))

    def test_skinning_operand_resolves_to_moved_fifo_table(self):
        for image, labels in self.inventory[:2]:
            start = labels["SkinGeneratePosAndNormalMatrices"]["address"]
            high, low = struct.unpack(">II", executable(image, start + 0x48, 8))
            self.assertEqual((high >> 16, low >> 16), (0x3dc0, 0x39ce))  # lis/addi r14
            table = ((high & 0xffff) << 16) + ((low & 0x7fff) - (low & 0x8000))
            symbol = labels["skin_constants"]
            self.assertEqual(table, symbol["address"])
            section = image.sections[symbol["section"]]
            self.assertEqual(section["name"], ".data")
            offset = table - section["address"]
            # Only the three words read by these routines, without inferring a table size.
            self.assertEqual(struct.unpack_from(">III", image.contents(section), offset),
                             (0xcc008000, 0x10000b00, 0x10000804))

    def test_skinning_windows_have_bounded_call_sites(self):
        for image, labels in self.inventory[:2]:
            outer = labels["SkinGeneratePosAndNormalMatrices"]["address"]
            inner = labels["SkinGenerateMatrices"]["address"]
            calls = {outer: [], inner: []}
            windows = {outer: 216, inner: 684}
            functions = [s for s in image.symbols() if s["type"] == 2 and s["size"]]
            for start, length in windows.items():
                # The window sits exactly between two independently sized functions.
                self.assertTrue(any(f["address"] + f["size"] == start for f in functions))
                self.assertTrue(any(f["address"] == start + length for f in functions))
                self.assertFalse(any(f["address"] < start + length and
                                     f["address"] + f["size"] > start for f in functions))
            for section in image.sections:
                if section["flags"] & 6 != 6:
                    continue
                for i, (word,) in enumerate(struct.iter_unpack(">I", image.contents(section))):
                    if word >> 26 not in (16, 18):
                        continue
                    pc = section["address"] + i * 4
                    edge = branch(word, pc)
                    for start, length in windows.items():
                        if start <= edge["target"] < start + length and not start <= pc < start + length:
                            self.assertEqual(edge["target"], start)
                            self.assertTrue(edge["linked"])
                            calls[start].append(pc)
            suffix = "_LitTextureObjectFog__FRQ212EAGLInternal9PCodeDataRQ212EAGLInternal10StaticData"
            expected = [labels["CompBlock000Moh3_" + kind + suffix]["address"] + 0x30
                        for kind in ("Skin", "PlayerSkin")]
            self.assertCountEqual(calls[outer], expected)
            self.assertEqual(calls[inner], [outer + 0x58])
            # The first return in the inner routine is followed by the second path.
            words = struct.unpack(">171I", executable(image, inner, windows[inner]))
            self.assertEqual([4 * i for i, w in enumerate(words) if w == 0x4e800020],
                             [0x1bc, 0x2a8])
            alternate = branch(words[6], inner + 24)
            self.assertTrue(alternate["conditional"])
            self.assertEqual(alternate["target"], inner + 0x1c0)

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
