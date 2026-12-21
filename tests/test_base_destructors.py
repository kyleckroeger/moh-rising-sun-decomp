"""Isolated PowerPC checks for GR8E69 base tables and the MemStack cursor."""

import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run


OBJ, BASE = 0x10010000, 0x10020000


def address(symbol):
    return ppc.symbols[symbol]["address"]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class BaseDestructors(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def machines(self, unit):
        where = "comparisons" if unit.startswith("compare_") else "reconstruction/units"
        folder = ROOT / "build" / where / unit
        if not (folder / "compiled.elf").exists():
            self.skipTest("Build " + unit + " first")
        yield Run()
        yield Run(folder)

    def test_empty_callbacks_and_backchain(self):
        for unit, name, depth in [
            ("null_archive_deallocator", "NullDeallocateArchiveBuffer__FPv", 0),
            ("compare_shrink_area_mesh", "ShrinkAreaMesh__Fv", 224),
        ]:
            for r in self.machines(unit):
                sp = 0x10ff0000
                r.wr(OBJ, 0x12345678)
                r.u.mem_write(sp - 224, b"\xa5" * 224)
                r.call(name, OBJ)
                self.assertEqual((r.rr(1), r.rd(OBJ)), (sp, 0x12345678))
                frame = bytearray(b"\xa5" * 224)
                if depth and not r.candidate_ranges:
                    frame[:4] = sp.to_bytes(4, "big")
                self.assertEqual(r.u.mem_read(sp - 224, 224), frame)

    def test_lookup_zero_and_nonzero_indices(self):
        for r in self.machines("compare_string_table_lookup"):
            self.assertEqual(r.call("LookupString__15StringTableImpli", 0, 0), 0)
            r.wr(OBJ, address("_vt.15StringTableImpl"), BASE)
            r.wr(BASE, 4, 0xbad, 0x111, 0x222, 0x333)
            for index in (1, 2, 3):
                self.assertEqual(r.call("LookupString__15StringTableImpli", OBJ, index), 0x111 * index)

    def test_table_before_conditional_delete(self):
        # Derived stream and loader destructors install the base table too.
        cases = [
            ("CardScanTaskDtor", "Q211CMemoryCard8ScanTask", 0, None),
            ("FEObjectCallbackDtor", "16FEObjectCallback", 0, None),
            ("SerializeAnyDtor", "Q29Serialize3Any", 0, None),
            ("SerializeInputDtor", "Q29Serialize2In", 0, "Q29Serialize3Any"),
            ("IGameObjectDtor", "11IGameObject", 4, None),
            ("CUIObjectDtor", "9CUIObject", 0, None),
            ("CameraShakeDtor", "Q213CPlayerObject12CCameraShake", 32, None),
            ("MohLoaderDtor", "9MohLoader", 96, None),
            ("MohLoaderGcDtor", "11MohLoaderGc", 96, "9MohLoader"),
        ]
        for unit, key, offset, base in cases:
            with self.subTest(unit=unit):
                table = address("_vt." + (base or key))
                for r in self.machines(unit):
                    r.at("__builtin_delete", lambda: r.tracecall("delete", r.rr(3), r.rd(OBJ + offset)))
                    for mode in range(4):
                        r.trace.clear()
                        r.u.mem_write(OBJ - 4, b"\xa5" * 108)
                        r.call("_._" + key, OBJ, mode)
                        expected = [("delete", OBJ, table)] if mode & 1 else []
                        self.assertEqual(r.trace, expected)
                        self.assertEqual(r.rd(OBJ + offset), table)
                        self.assertEqual(r.rd(OBJ + offset - 4), 0xa5a5a5a5)
                        self.assertEqual(r.rd(OBJ + offset + 4), 0xa5a5a5a5)

    def test_profile_select_secondary_table(self):
        for r in self.machines("handler_profile_select_dtor"):
            r.at("_._14PackageHandler", lambda: r.tracecall(
                "package", r.rr(3), r.rr(4), r.rd(OBJ + 76), r.rd(OBJ + 80)))
            for mode in (0, 3):
                r.trace.clear()
                r.wr(OBJ + 76, 0, 0)
                r.call("_._20HandlerProfileSelect", OBJ, mode)
                self.assertEqual(r.trace, [("package", OBJ, mode, address("_vt.20HandlerProfileSelect"),
                                            address("_vt.Q211CMemoryCard8ScanTask"))])

    def test_stack_exact_fit_overflow_and_alignment(self):
        for r in self.machines("compare_memstack_alloc"):
            for cursor, size, alignment, result, after in [
                (0, 4, 1, BASE, 4), (4, 8, 4, BASE + 4, 12),
                (5, 16, 16, BASE + 16, 32), (5, 17, 16, 0, 5),
                (25, 0, 8, BASE + 32, 32), (25, 1, 8, 0, 25),
            ]:
                r.wr(OBJ, BASE, BASE + cursor, 32)
                self.assertEqual(r.call("Alloc__8MemStackii", OBJ, size, alignment), result)
                self.assertEqual((r.rd(OBJ), r.rd(OBJ + 4), r.rd(OBJ + 8)), (BASE, BASE + after, 32))
