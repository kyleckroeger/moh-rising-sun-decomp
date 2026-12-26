"""Isolated PowerPC checks of the package and keyboard event dispatchers.

Requires the pinned GR8E69 target, compiled source units and optional Unicorn.
The hash and sound calls are stubbed. No audio is played.
"""
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import BUTTON, OBJ, common, hash_name
from test_shortlist_partials import Run

EXACT = Path(__file__).resolve().parents[1] / "build/reconstruction/units"

COMMON = [
    ("TypeKey", 14),
    ("TypeKeyBack", 15),
    ("TypeKeyEnd", 16),
    ("ToggleOff", 0),
    ("ToggleOn", 1),
    ("ProjectorOn", 2),
    ("ProjectorScreenUp", 3),
    ("CodeAccept", 4),
    ("CodeReject", 5),
    ("SliderUp", 6),
    ("SliderDown", 7),
    ("PaperPU", 8),
    ("DrumBack", 9),
    ("DrumMvmt", 10),
    ("DrumSelect", 11),
    ("Checkbox", 12),
    ("PaperPULarge", 13),
    ("Button_Highlight", 10),
]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class HandlerSounds(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def dispatch(self, unit, entry, keyboard):
        path = EXACT / unit
        if not (path / "compiled.elf").is_file():
            self.skipTest("Build " + unit + " first")
        if keyboard:
            table = COMMON + [("Button_Accept", None)]
        else:
            table = COMMON + [("Button_Pressed", 11), ("Button_Accept", 11), ("Pad_Back", 9)]
        outputs = dict(table)
        if keyboard:
            outputs["DrumSelect"] = None

        original, native = Run(), Run(path)
        for run in (original, native):
            common(run)
        hashes = [("hash", name) for name, _ in table]
        events = list(outputs) + ["Button_Pressed", "Pad_Back", "Unknown", "TypeKey"]
        for event in events:
            with self.subTest(event=event):
                sound = outputs.get(event)
                expected = hashes + ([] if sound is None else [("sound", sound)])
                for run in (original, native):
                    run.trace.clear()
                    result = run.call(entry, OBJ, hash_name(event), BUTTON)
                    self.assertEqual(result, 0)
                    self.assertEqual(run.trace, expected)
                hashes = []

    def test_package(self):
        self.dispatch("frontend_packageHandler", "HandleSoundEvent__14PackageHandlerUiP8FEObject", False)

    def test_keyboard(self):
        self.dispatch(
            "frontend_handlerVirtualKeyboard",
            "HandleSoundEvent__22HandlerVirtualKeyboardUiP8FEObject",
            True,
        )
