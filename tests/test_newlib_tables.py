"""PowerPC checks of Newlib tables and the GR8E69 wide-string boundary cases."""
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import addr, memory, native

SOURCE, OUTPUT = 0x10100000, 0x10110000


@unittest.skipUnless(ppc.Uc, "Install Unicorn to run PowerPC checks")
class LibraryTables(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check_pair(self, name, body):
        path = native("newlib_" + name)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + name + " first")
        values = []
        for candidate in (None, path):
            machine = ppc.Run(candidate)
            machine.rw(13, addr("_SDA_BASE_"))
            machine.rw(2, addr("_SDA2_BASE_"))
            values.append(body(machine))
        self.assertEqual(*values)
        return values[0]

    def test_float_power_intervals(self):
        # The normalized base chooses different table entries in these intervals.
        for x, y in [(1.125, 3.0), (1.5, -2.25), (1.875, 1.25), (-1.5, 3.0)]:
            def evaluate(r):
                r.fw(1, x)
                r.fw(2, y)
                r.call("powf")
                return r.fr(1)

            with self.subTest(x=x, y=y):
                self.assertAlmostEqual(self.check_pair("ef_pow", evaluate), math.pow(x, y), places=5)

    def test_case_conversion(self):
        def lower(r):
            r.u.mem_write(SOURCE, b"MaP-3\0X")
            self.assertEqual(r.call("strlwr", SOURCE), SOURCE)
            return memory(r, SOURCE, 7)

        self.assertEqual(self.check_pair("strlwr", lower), b"map-3\0X")
        checks = [(0, 0), (3, 0), (4, 1)]
        for n, difference in checks:
            def compare(r):
                r.u.mem_write(SOURCE, b"AbCd\0")
                r.u.mem_write(OUTPUT, b"aBcc\0")
                return r.call("strncasecmp", SOURCE, OUTPUT, n)
            self.assertEqual(self.check_pair("strncasecmp", compare), difference)

        def same(r):
            r.u.mem_write(SOURCE, b"AbC\0")
            r.u.mem_write(OUTPUT, b"aBc\0")
            return r.call("strcasecmp", SOURCE, OUTPUT)

        self.assertEqual(self.check_pair("strcasecmp", same), 0)
        printable = self.check_pair("isprint", lambda r: [bool(r.call("isprint", x)) for x in range(128)])
        self.assertEqual(printable, [32 <= i < 127 for i in range(128)])

    def test_wide_strings(self):
        for length in range(5):
            text = b"".join(struct.pack(">H", 0x100 + i) for i in range(length))

            def count(r):
                r.u.mem_write(SOURCE, text + b"\0\0")
                return r.call("wcslen", SOURCE)

            self.assertEqual(self.check_pair("wcslen", count), length)
            for limit in (0, 2, 5):
                def copy(r):
                    r.u.mem_write(SOURCE, text + b"\0\0")
                    r.u.mem_write(OUTPUT, b"\xFF" * 12)
                    self.assertEqual(r.call("wcsncpy", OUTPUT, SOURCE, limit), OUTPUT)
                    return memory(r, OUTPUT, 12)

                expected = text[:limit * 2] + (b"\0\0" if length < limit else b"")
                with self.subTest(length=length, limit=limit):
                    self.assertEqual(self.check_pair("wcsncpy", copy), expected.ljust(12, b"\xFF"))
