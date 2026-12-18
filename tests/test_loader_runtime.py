"""Isolated PowerPC comparisons for the GR8E69 file loader and small-object pools."""

import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

EXACT = ppc.ROOT / "build/reconstruction/units"
BUF, AUX, SETTINGS = 0x10020000, 0x10040000, 0x10080000


def addr(name):
    return ppc.symbols[name]["address"]


def data(r, a, size):
    return bytes(r.u.mem_read(a, size))


def repository(r, mvd):
    table = addr("g_toilet") + (0x178 if mvd else 0x16c)
    group = "MVD" if mvd else ""
    # Capacity five, with both initial keys hashing to the last slot.
    r.wr(table, AUX, 5, 0)
    for slot in range(5):
        r.wr(AUX + 8 * slot, -1, 0)
    find = "TLT_IsFileIn" + group + "Repository__FPc"
    put = "TLT_InsertFileIn" + group + "Repository__FPc"
    first = BUF + (4 - BUF) % 5
    assert r.call(find, first) == 0
    for i in range(3):
        key = first + 5 * i
        r.call(put, key)
        assert r.rd(table + 8) == i + 1
        position = AUX + 8 * ((4 + i) % 5)
        assert r.rd(position) == key == r.rd(position + 4)
        assert r.call(find, key) == 1
        assert r.call(find, key + 5) == 0
    return data(r, AUX, 40)


def capacity(r, mvd):
    loader = addr("g_toilet")
    r.wr(loader + 0x118, BUF)
    r.wr(loader + 0x14c, BUF + 4)
    r.wr(addr("MVDExists"), int(mvd))
    r.at("BIG_count", lambda: 52 if r.rr(3) == BUF else 53)
    allocations = iter([AUX, AUX + 4096])
    r.at("DWI_allocalign", lambda: r.tracecall("alloc", r.rr(4), r.rr(5), r.rr(6))
         or next(allocations))
    assert r.call("TLT_Load_InitRepository__Fv") == 1
    sizes = [53, 97] if mvd else [53]
    assert r.trace == [("alloc", (n + 2) * 8, 16, 1024) for n in sizes]
    for i, n in enumerate(sizes):
        table = loader + 0x16c + 12 * i
        entries = r.rd(table)
        assert entries == AUX + 4096 * i + 8
        assert r.rd(table + 4) == n and r.rd(table + 8) == 0
        assert r.rd(entries - 8) == r.rd(entries + 8 * n) == 0xfffffffe
        assert all(r.rd(entries + 8 * j) == 0xffffffff for j in range(n))
    return r.trace, data(r, loader + 0x16c, 24), data(r, AUX, 5000)


def by_value(r, wanted):
    loader = addr("g_toilet")
    r.wr(loader + 0x160, BUF, BUF + 36, 3)
    for i in range(3):
        record = AUX + i * 64
        r.wr(BUF + i * 12, 13 if i != 1 else 14, 2, record)
        r.wr(record, record + 8, record + 20)
        r.wr(record + 28, i)
    # Supply a non-null previous entry to check that the first match still wins.
    result = r.call("TLT_FindNextResourceByTypeAndVal__F13TLTResourceIDiiP24LevelFileContentsStruct_",
                    13, 1, wanted, BUF + 12)
    assert result == {0: BUF, 2: BUF + 24}.get(wanted, 0)
    return result


def relocation(r, key):
    archive = addr("g_toilet") + 0x184
    r.wr(archive, BUF)
    r.wr(BUF + 16, 3)
    for i, entry in enumerate([-4, 20, 30]):
        r.wr(BUF + 24 + 12 * i, entry, AUX + 64 * i, i + 1)
    r.wr(SETTINGS, key, 0xdeadbeef, 0xdeadbeef)
    ok = r.call("GetRelocationTable__C8CRtcFileR15RelocationTable", archive, SETTINGS)
    expected = {-4: (AUX, 1), 20: (AUX + 64, 2), 30: (AUX + 128, 3)}
    assert ok == int(key in expected)
    assert (r.rd(SETTINGS + 4), r.rd(SETTINGS + 8)) == expected.get(key, (0, 0))
    assert r.call("TLT_GetRelocationTable__Fi", key) == r.rd(SETTINGS + 4)
    return data(r, SETTINGS, 12)


def pools(r, _):
    table = addr("g_smallPool")
    r.wr(addr("g_maxSmallSize"), 16)
    r.wr(addr("g_numSmallPools"), 2)
    r.wr(table, BUF, AUX, 64, 2, 62, 2)
    r.wr(table + 24, BUF + 1024, AUX + 8, 32, 1, 31, 4)
    r.wr(AUX, 0x80000000, 1, 1)
    alloc = "allocSmall__FPCcii"
    release = "freeSmall__FPv"
    assert r.call(alloc, 0, 17, 0) == 0
    for expected in (BUF + 31 * 8, BUF + 32 * 8, BUF + 1024, 0):
        assert r.call(alloc, 0, 8, 0) == expected
    assert [r.rd(table + n) for n in (16, 40)] == [64, 32]
    assert r.call(release, BUF + 512) == 0
    assert r.call(release, BUF + 32 * 8) == 1
    assert r.rd(AUX + 4) == 1 and r.rd(table + 16) == 63
    assert r.call(release, BUF + 1024) == 1
    assert r.call(alloc, 0, 9, 0) == BUF + 1024
    return data(r, table, 48), data(r, AUX, 12)


def strings(r):
    r.string_stubs()

    def fmt():
        pattern = r.text(r.rr(4))
        args = []
        for reg, spec in enumerate(pattern.split("%")[1:], 5):
            args.append(r.text(r.rr(reg)) if spec[0] == "s" else r.rr(reg))
        text = pattern % tuple(args)
        r.cstring(r.rr(3), text)
        return len(text)

    r.at("sprintf", fmt)
    r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)) or r.rr(3))
    r.at("strcat", lambda: r.cstring(r.rr(3), r.text(r.rr(3)) + r.text(r.rr(4))) or r.rr(3))
    r.at("strcasecmp", lambda: int(r.text(r.rr(3)).lower() != r.text(r.rr(4)).lower()))


def language(r, _):
    strings(r)
    table = addr("g_systemFileData")
    r.wr(addr("g_GameSettings"), SETTINGS)
    r.wr(SETTINGS, 1)
    r.u.mem_write(SETTINGS + 0x31664, bytes([2, 3]))
    r.cstring(BUF, "fr")
    r.cstring(BUF + 16, "dir@")
    r.cstring(BUF + 32, "alias")
    r.wr(addr("g_LanguageDir") + 4, BUF)
    r.wr(addr("szTLT_PromptFileDir"), BUF + 16)
    r.wr(addr("szTLT_PromptAliasFileName"), BUF + 32)
    blocks = iter(AUX + i * 256 for i in range(9))
    r.at("DWI_alloc", lambda: next(blocks))
    r.at("DWI_free", lambda: r.tracecall("free", r.rr(3)))
    r.at("__builtin_vec_delete", lambda: r.tracecall("delete", r.rr(3)))
    r.call("TLT_InitLang__Fv")
    names = [r.text(r.rd(table + 12 * i)) for i in range(6)]
    assert names == ["dir@fr@prompts.off", "dir@fr@prompts.str", "alias",
                     "2@fr@2_3.off", "2@fr@2_3.str", "2@2_3.als"]
    for i in range(6):
        r.wr(table + 12 * i + 4, BUF + 256 + i, 77)
    r.call("TLT_InitLang__Fv")
    assert not r.trace
    r.u.mem_write(SETTINGS + 0x31665, b"\x04")
    r.call("TLT_InitLang__Fv")
    assert r.trace == [event for i in (3, 4, 5)
                       for event in (("free", BUF + 256 + i), ("delete", AUX + i * 256))]
    for i in range(6):
        assert r.rd(table + 12 * i + 8) == (77 if i < 3 else 0)
    return r.trace, data(r, table, 72), [r.text(r.rd(table + 12 * i)) for i in range(6)]


def system_files(r, _):
    strings(r)
    loader = addr("g_toilet")
    table = addr("g_systemFileData")
    r.wr(addr("g_GameSettings"), SETTINGS)
    r.u.mem_write(SETTINGS + 0x31664, b"\x05")
    r.cstring(BUF, "global")
    r.wr(addr("szTLT_LocGlobalFile"), BUF)
    for i, path in enumerate(["cached", "NoNe", "missing", "new"]):
        location = AUX + 64 * i
        r.cstring(location, path)
        r.wr(table + 12 * i, location, BUF if i == 0 else 0, 0)

    def mount():
        r.tracecall("mount", r.text(r.rr(3)), r.rr(5))
        r.wr(r.rr(6), 1)
        return 1

    def load():
        path = r.text(r.rr(3))
        r.tracecall("load", path)
        return 0 if path == "missing" else BUF + 8

    r.at("FILESYS_addbigsync", mount)
    r.at("FILE_loadz", load)
    r.at("FILE_size", lambda: 512)
    for _ in range(2):
        assert r.call("TLT_Async_LoadSystem__Fv") == 0
    assert r.trace == [("mount", "global", 100), ("mount", "data\\Localize\\5.viv", 100),
                       ("load", "missing"), ("load", "new"), ("load", "missing")]
    assert r.rd(table + 44) == 512
    return r.trace, data(r, loader + 312, 8), data(r, table, 72)


def normal(r, case):
    strings(r)
    path, ignore = case
    r.wr(addr("g_toilet") + 16, 1)
    r.call("TLT_ForceLoadFileNormalLocked__Fb", ignore)
    r.cstring(BUF, path)
    r.at("DebugMsg__FPCce", lambda: r.tracecall("locked", r.text(r.rr(4))))
    r.at("strchr", lambda: r.rr(3) + path.index(":") if ":" in path else 0)
    r.at("FILE_sizez", lambda: 37)
    r.at("FILE_loadz", lambda: r.tracecall("load", r.text(r.rr(3)), r.rr(4)) or SETTINGS)
    result = r.call("TLT_LoadFileNormal__FPCcPii", BUF, AUX, 2)
    expected = [] if ignore else [("locked", path)]
    if path:
        expected.append(("load", path.split(":", 1)[-1], 1026))
    assert r.trace == expected and r.rd(AUX) == (37 if path else 0)
    assert result == (SETTINGS if path else 0)
    return r.trace, result


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class LoaderRuntime(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def paired(self, unit, fn, cases):
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_repository_wraparound(self):
        for mvd, suffix in [(False, ""), (True, "_mvd")]:
            self.paired(EXACT / ("toilet_insert" + suffix), repository, [mvd])
            self.paired(ppc.BASE / ("compare_toilet_find" + suffix), repository, [mvd])

    def test_repository_capacity(self):
        self.paired(ppc.BASE / "compare_toilet_init_repository", capacity, [False, True])

    def test_resource_values(self):
        self.paired(ppc.BASE / "compare_toilet_find_value", by_value, [0, 1, 2, 99])

    def test_relocation(self):
        for name in ("rtc_lookup", "toilet_relocation"):
            self.paired(EXACT / name, relocation, [-4, 1, 20, 30, 40])

    def test_small_pools(self):
        self.paired(EXACT / "game_sys_memory_dwi", pools, [None])

    def test_language_cache(self):
        self.paired(EXACT / "toilet_system", language, [None])

    def test_system_files(self):
        self.paired(EXACT / "toilet_system", system_files, [None])

    def test_normal_load(self):
        self.paired(EXACT / "toilet_normal", normal, [("", 0), ("a:b:c", 0), ("data", 1)])
