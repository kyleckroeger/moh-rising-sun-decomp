"""GR8E69 LoadImage.cpp probes with stubbed disc and string services."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

BUFFER, LENGTH = 0x10100000, 0x10101000


@unittest.skipUnless(ppc.Uc, "Install Unicorn for PowerPC probes")
class LoadImage(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def pair(self, unit, probe):
        path = native(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        result = probe(Run())
        self.assertEqual(result, probe(Run(path)))
        return result

    def test_read(self):
        def run(r):
            def open_file():
                r.wr(r.rr(4) + 52, 97)
                return opened

            r.at("DVDConvertPathToEntrynum", lambda: entry)
            r.at("DVDFastOpen", open_file)
            trace(r, "__builtin_vec_new", 1, BUFFER)
            r.at("DVDSafeRead__FP11DVDFileInfoPvii", lambda: count)
            trace(r, "DVDClose")
            ptr = r.call("LoadGameConfigFile__FRi", LENGTH)
            return ptr, r.rd(LENGTH), r.trace

        for entry, opened, count in [(-1, 1, 128), (2, 0, 128), (2, 1, 97), (2, 1, 128)]:
            valid = entry >= 0 and opened
            expected = [("__builtin_vec_new", 128), ("DVDClose",)] if valid else []
            self.assertEqual(self.pair("moh_read_config", run),
                             (BUFFER if valid and count == 128 else 0, 128 if valid else 0, expected))

    def test_sku(self):
        def run(r):
            r.cstring(BUFFER, text)
            r.string_stubs()

            def find_char():
                offset = r.text(r.rr(3)).find(chr(r.rr(4)))
                return 0 if offset < 0 else r.rr(3) + offset

            r.at("strchr", find_char)
            r.at("strcasecmp", lambda: int(r.text(r.rr(3)).lower() != r.text(r.rr(4)).lower()))
            result = r.call("GetSkuType__FPUci", BUFFER, 128)
            return result, memory(r, BUFFER, 128)

        for value, expected in [("us", 0), ("muLti", 1), ("fre", 2), ("ger", 3), ("spa", 4),
                                ("kr", 5), ("tw", 6), ("jp", 7), ("other", 0)]:
            text = "[other]\r\n[Game]\r\nsku=  " + value + "\r\n"
            sku, data = self.pair("moh_sku", run)
            self.assertEqual((sku, data[-1]), (expected, 10))

    def test_filename(self):
        def run(r):
            r.wr(addr("g_SkuType"), sku)
            r.string_stubs()

            def format_string():
                fmt = r.text(r.rr(4))
                if fmt == "%s%s":
                    fmt = r.text(r.rr(5)) + r.text(r.rr(6))
                elif "%d" in fmt:
                    fmt %= (r.rr(5), r.rr(6))
                r.cstring(r.rr(3), fmt)
                return len(fmt)

            r.at("sprintf", format_string)
            r.at("strlwr", lambda: r.cstring(r.rr(3), r.text(r.rr(3)).lower()))
            r.call("BuildLoadingScreenFileName__FPcibN22iii", BUFFER, 1, 0, 1, none, 2, 4, language)
            return r.text(BUFFER)

        for sku, language, none, expected in [
            (1, 3, 0, "dataita/loading/vict2_4.gsh"),
            (1, 2, 1, "dataspa/loading/start.gsh"),
            (1, -1, 1, "data/loading/undef.gsh"),
            (0, 3, 0, "data/loading/vict2_4.gsh"),
        ]:
            self.assertEqual(self.pair("moh_load_image", run), expected)
