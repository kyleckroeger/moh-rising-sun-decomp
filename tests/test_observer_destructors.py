"""Run the GR8E69 observer, object and sound destructors with stubbed base calls."""
import json
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import addr, native

OBJECT = 0x10100000
CONFIG = Path(__file__).resolve().parents[1] / "config" / "GR8E69"


@unittest.skipUnless(ppc.Uc, "Install Unicorn to run PowerPC checks")
class ObserverDestructors(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

        # The files that own the destructors are found by symbol, because units merge.
        cls.owners = {}
        for name in json.loads((CONFIG / "project.json").read_text())["units"]:
            unit = json.loads((CONFIG / name).read_text())
            cls.owners.update({f["name"]: unit["id"] for f in unit["functions"] if f["name"].startswith("_._")})

    def run_pair(self, destructor, flags, expected, table=None):
        name = self.owners[destructor]
        path = native(name)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + name + " first")
        for candidate in (None, path):
            with self.subTest(name=destructor, flags=flags, compiled=candidate is not None):
                r = ppc.Run(candidate)
                r.u.mem_write(OBJECT, b"\xAA" * 256)
                events = []

                def service(symbol):
                    def record():
                        args = (r.rr(3),) if symbol.startswith(("__dl__", "__builtin_delete")) else (r.rr(3), r.rr(4))
                        events.append((symbol, *args))
                    return record

                for symbol in ppc.symbols:
                    if symbol != destructor and symbol.startswith(("_._", "__dl__", "__builtin_delete")):
                        r.at(symbol, service(symbol))
                r.call(destructor, OBJECT, flags)
                self.assertEqual(events, expected)
                if table:
                    offset, symbol = table
                    self.assertEqual(bytes(r.u.mem_read(OBJECT + offset, 4)), addr(symbol).to_bytes(4, "big"))

    def test_weak_pointer_forwarding(self):
        destructors = sorted(n for n in self.owners if n.startswith("_._t7WeakPtr2Z"))
        self.assertEqual(len(destructors), 9)
        for destructor in destructors:
            for flags in (0, 1, 2):
                self.run_pair(destructor, flags, [("_._9IObserver", OBJECT, flags)])

    def test_script_subjects(self):
        for flags in (0, 1, 2, 3):
            base = [("_._8ISubject", OBJECT, flags)]
            for cls in ("10BSGO_Basic", "11BSGO_Player"):
                self.run_pair("_._" + cls, flags, base)
            self.run_pair("_._10BSGO_Dummy", flags, [("_._9IObserver", OBJECT + 20, 2)] + base)
            for kind, offset in (("Destructable", 32), ("Anim", 24), ("Soldier", 228), ("Tank", 228)):
                expected = [("_._9IObserver", OBJECT + offset, 2), ("_._8ISubject", OBJECT, 0)]
                cls = "BSGO_" + kind
                if flags & 1:
                    expected.append(("__dl__" + str(len(cls)) + cls + "Pv", OBJECT))
                self.run_pair("_._" + str(len(cls)) + cls, flags, expected)

    def test_sound_bases(self):
        for kind, table in (("10SoundEvent", (32, "_vt.10SoundEvent")), ("12SoundEmitter", (0, "_vt.12SoundEmitter"))):
            for flags in (0, 1, 2, 3):
                calls = [("__builtin_delete", OBJECT)] if flags & 1 else []
                self.run_pair("_._" + kind, flags, calls, table)
