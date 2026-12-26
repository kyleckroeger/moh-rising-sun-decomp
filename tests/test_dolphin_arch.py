"""Source provenance and synthetic hardware tests for the SDK assembly fragments."""

import hashlib
import json
import os
import re
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run

CONFIG = ROOT / "config/GR8E69"
UNITS = ROOT / "build/reconstruction/units"


def definitions(text, names):
    """Hash whole definitions in manifest order, ignoring line endings and trailing spaces."""
    bodies = []
    for name in names:
        pattern = (r'^(?:__declspec\(section "\.init"\) )?(?:static )?asm [\w* ]+ '
                   + re.escape(name) + r"\([^;{}]*\)\s*\{[\s\S]*?^}")
        body, = re.findall(pattern, text, re.MULTILINE)
        bodies.append("\n".join(line.rstrip() for line in body.splitlines()))
    return hashlib.sha256("\n".join(bodies).encode()).hexdigest()


class SDKAssemblySources(unittest.TestCase):
    def test_pinned_assembly_definitions(self):
        reference = os.environ.get("DOLSDK2004_ROOT")
        provenance = json.loads((CONFIG / "dolphin-source.json").read_text())
        project = json.loads((CONFIG / "project.json").read_text())
        count = size = 0
        for item in provenance["files"]:
            if "assembly_definitions_sha256" not in item:
                continue
            source = ROOT / item["path"]
            with self.subTest(path=item["path"]):
                manifest = source.stem + ".json"
                self.assertIn(manifest, project["units"])
                unit = json.loads((CONFIG / manifest).read_text())
                self.assertEqual(unit["source"], item["path"])
                self.assertEqual(unit["category"], "restored_library")
                self.assertEqual(unit["upstream"], {
                    "repository": provenance["repository"], "commit": provenance["commit"],
                    "path": item["upstream_path"],
                })
                names = [f["name"] for f in unit["functions"]]
                # A whole file also holds C functions; the record lists its assembly ones.
                if "assembly_functions" in item:
                    self.assertLessEqual(set(item["assembly_functions"]), set(names))
                    names = item["assembly_functions"]
                digest = definitions(source.read_text(), names)
                self.assertEqual(digest, item["assembly_definitions_sha256"])
                if reference:
                    original = Path(reference) / item["upstream_path"]
                    self.assertEqual(hashlib.sha256(original.read_bytes()).hexdigest(),
                                     item["upstream_sha256"])
                    self.assertEqual(definitions(original.read_text(), names), digest)
                count += len(names)
                size += sum(f["size"] for f in unit["functions"] if f["name"] in names)
        self.assertEqual((count, size), (61, 3576))

    def test_reboot_handoff_from_prime(self):
        unit = json.loads((CONFIG / "OSReboot.json").read_text())
        provenance = json.loads((CONFIG / "frontline-library-source.json").read_text())
        record, = (f for f in provenance["files"] if f["path"] == unit["source"])
        item, = record["additional_sources"]
        self.assertEqual(unit["additional_upstream"], {
            "repository": item["repository"], "commit": item["commit"], "path": item["upstream_path"],
        })
        self.assertEqual(unit["functions"][0], {
            "name": "Run", "address": "0x8025b500", "size": 16, "binding": 0,
        })
        digest = definitions((ROOT / unit["source"]).read_text(), ["Run"])
        self.assertEqual(digest, item["assembly_definitions_sha256"])
        if os.environ.get("PRIME_ROOT"):
            original = Path(os.environ["PRIME_ROOT"]) / item["upstream_path"]
            self.assertEqual(hashlib.sha256(original.read_bytes()).hexdigest(), item["upstream_sha256"])
            # GR8E69's function is local. Keep the complete definition otherwise.
            scoped = original.read_text().replace("asm void Run(", "static asm void Run(")
            self.assertEqual(definitions(scoped, ["Run"]), digest)


class ArchitectureRun(Run):
    """Intercept only the machine-state, time-base and cache operations used below."""

    def hook(self, u, pc, size, data):
        if pc in self.hooks:
            return super().hook(u, pc, size, data)
        word = self.rd(pc)
        register = (word >> 21) & 31
        op = word & 0xFC1FFFFF
        blocks = {0x7C001BAC: "dcbi", 0x7C0018AC: "dcbf", 0x7C00186C: "dcbst",
                  0x7C001FAC: "icbi"}
        barriers = {0x44000002: "sc", 0x7C0004AC: "sync", 0x4C00012C: "isync"}
        if op == 0x7C0000A6:  # mfmsr
            self.rw(register, self.msr)
        elif op == 0x7C000124:  # mtmsr
            self.msr = self.rr(register)
        elif op in (0x7C0D42E6, 0x7C0C42E6):  # mftbu, mftb
            self.rw(register, next(self.high if op == 0x7C0D42E6 else self.low))
        elif word in blocks:
            self.tracecall(blocks[word], self.rr(3))
        elif word in barriers:
            self.tracecall(barriers[word])
        else:
            return super().hook(u, pc, size, data)
        u.reg_write(ppc.R.UC_PPC_REG_PC, pc + 4)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class SDKArchitecture(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        if not (UNITS / unit / "compiled.elf").is_file():
            self.skipTest("Build the SDK fragments first")
        for image in (None, UNITS / unit):
            with self.subTest(unit=unit, native=image is not None):
                yield ArchitectureRun(image)

    def test_hardware_init_enables_fp_before_sdk_calls(self):
        calls = ("__OSPSInit", "__OSFPRInit", "__OSCacheInit")
        for r in self.runs("OSInitHardware"):
            for name in calls:
                r.at(name, lambda name=name: r.tracecall(name, r.msr))
            for old in (0x12348001, 0xFEDC3234):
                r.trace.clear()
                r.msr = old
                r.call("__init_hardware")
                self.assertEqual(r.msr, old | 0x2000)
                self.assertEqual(r.trace, [(name, old | 0x2000) for name in calls])

    def test_reboot_barriers_then_transfer_to_entrypoint(self):
        for r in self.runs("OSReboot"):
            entry = 0x81300000
            r.rw(3, entry)
            r.u.reg_write(ppc.R.UC_PPC_REG_LR, 0x10001000)
            r.u.emu_start(r.entries["Run"]["address"], entry, count=4)
            self.assertEqual(r.trace, [("sync",), ("isync",)])
            self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_LR), entry)
            self.assertEqual(r.u.reg_read(ppc.R.UC_PPC_REG_PC), entry)

    def test_interrupt_state_preserves_other_bits(self):
        for r in self.runs("OSInterruptState"):
            for old in (0x12348765, 0xFEDC1234):
                for action, args, enabled in (("Disable", (), False), ("Enable", (), True),
                                              ("Restore", (0,), False), ("Restore", (1,), True)):
                    r.msr = old
                    self.assertEqual(r.call("OS" + action + "Interrupts", *args), (old >> 15) & 1)
                    self.assertEqual(r.msr, (old & ~0x8000) | (enabled << 15))

    def test_time_base_retries_on_rollover(self):
        for r in self.runs("OSTimeBase"):
            r.high, r.low = iter([4, 5, 5, 5]), iter([0xFFFFFFFF, 3, 7])
            self.assertEqual(r.call("OSGetTime"), 5)
            self.assertEqual(r.rr(4), 3)
            self.assertEqual(r.call("OSGetTick"), 7)

    def test_cache_ranges_and_barriers(self):
        for r in self.runs("OSCacheOperations"):
            for name, op, end in (("DCInvalidateRange", "dcbi", []),
                                  ("DCFlushRange", "dcbf", [("sc",)]),
                                  ("DCStoreRange", "dcbst", [("sc",)]),
                                  ("DCFlushRangeNoSync", "dcbf", []),
                                  ("DCStoreRangeNoSync", "dcbst", []),
                                  ("ICInvalidateRange", "icbi", [("sync",), ("isync",)])):
                for offset, size, blocks in ((0, 0, 0), (0, 32, 1), (31, 1, 1), (31, 2, 2), (5, 65, 3)):
                    start = 0x10080000 + offset
                    r.trace.clear()
                    r.call(name, start, size)
                    expected = [(op, start + 32 * i) for i in range(blocks)]
                    self.assertEqual(r.trace, expected + (end if size else []))
