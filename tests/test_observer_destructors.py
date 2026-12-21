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

    def run_pair(self, name, flags, expected, table=None):
        path = native(name)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + name + " first")
        unit = json.loads((CONFIG / (name + ".json")).read_text())
        destructor, = unit["functions"]
        for candidate in (None, path):
            with self.subTest(name=name, flags=flags, compiled=candidate is not None):
                r = ppc.Run(candidate)
                r.u.mem_write(OBJECT, b"\xAA" * 256)
                events = []

                def service(symbol):
                    def record():
                        args = (r.rr(3),) if symbol.startswith(("__dl__", "__builtin_delete")) else (r.rr(3), r.rr(4))
                        events.append((symbol, *args))
                    return record

                for symbol in unit["externals"]:
                    if symbol.startswith(("_._", "__dl__", "__builtin_delete")):
                        r.at(symbol, service(symbol))
                r.call(destructor["name"], OBJECT, flags)
                self.assertEqual(events, expected)
                if table:
                    offset, symbol = table
                    self.assertEqual(bytes(r.u.mem_read(OBJECT + offset, 4)), addr(symbol).to_bytes(4, "big"))

    def test_weak_pointer_forwarding(self):
        paths = sorted(CONFIG.glob("weak_*_dtor.json"))
        self.assertEqual(len(paths), 9)
        for path in paths:
            for flags in (0, 1, 2):
                self.run_pair(path.stem, flags, [("_._9IObserver", OBJECT, flags)])

    def test_script_subjects(self):
        for flags in (0, 1, 2, 3):
            base = [("_._8ISubject", OBJECT, flags)]
            for kind in ("basic", "player"):
                self.run_pair("bsgo_" + kind + "_dtor", flags, base)
            self.run_pair("bsgo_dummy_dtor", flags, [("_._9IObserver", OBJECT + 20, 2)] + base)
            for kind, offset in (("Destructable", 32), ("Anim", 24), ("Soldier", 228), ("Tank", 228)):
                expected = [("_._9IObserver", OBJECT + offset, 2), ("_._8ISubject", OBJECT, 0)]
                cls = "BSGO_" + kind
                if flags & 1:
                    expected.append(("__dl__" + str(len(cls)) + cls + "Pv", OBJECT))
                self.run_pair("bsgo_" + kind.lower() + "_dtor", flags, expected)

    def test_sound_bases(self):
        for kind, table in (("event", (32, "_vt.10SoundEvent")), ("emitter", (0, "_vt.12SoundEmitter"))):
            for flags in (0, 1, 2, 3):
                calls = [("__builtin_delete", OBJECT)] if flags & 1 else []
                self.run_pair("sound_" + kind + "_base_dtor", flags, calls, table)
