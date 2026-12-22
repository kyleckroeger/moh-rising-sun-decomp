"""Isolated GR8E69/native EAGL loader checks with stubbed external services.

Requires the original, the local reconstruction and comparison ELFs, and Unicorn.
"""

import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run, BASE, ROOT

RESOLVE = "Resolve__Q24EAGL13DynamicLoader"
CTOR = "__Q24EALA10EAGLLoaderPvUibT1PCc"
LOAD = "LoadFromMemory__Q24EALA10EAGLLoaderPvUiT1PCc"
LOCAL = "_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa."


UNITS = ROOT / "build/reconstruction/units"
LOCAL_RESOLVE = "EAGLResolveSymbol_" + LOCAL[:-1] + "PCcRb"


def address(name):
    return ppc.symbols[name]["address"]


def strings(r):
    r.string_stubs()

    def compare():
        n = r.rr(5)
        a, b = r.text(r.rr(3))[:n], r.text(r.rr(4))[:n]
        return (a > b) - (a < b)

    r.at("strncmp", compare)


def resolve(r, mode):
    loader, handle, other, elf, sections, strings_base, symbols, rel, data, node = (
        0x10010000 + 0x1000 * i for i in range(10)
    )
    strings(r)
    r.wr(loader, 0 if mode == "null" else handle, 0, 0, 0x1002A000)
    r.wr(handle, other, 0, strings_base, int(mode == "done"), 9, symbols, sections, elf)
    r.wr(address("_4EAGL.hashhead"), handle)
    r.u.mem_write(elf + 48, struct.pack(">H", 3))
    r.wr(sections + 40 + 16, data)
    names = ("local", "other", "callback", "pool", "RUNTIME_ALLOC::owned", "missing",
             "unsupported", "RUNTIME_ALLOC::borrowed", "RUNTIME_ALLOC::empty")
    for i, name in enumerate(names):
        r.cstring(strings_base + i * 64, name + "\0\x7fMesh")
        r.u.mem_write(symbols + i * 16, struct.pack(
            ">IIIBBH", i * 64, 4 if i == 0 else 0, 0, 7 if i == 6 else 1, 0, int(i == 0)
        ))

    # Little-endian REL records and target words, as consumed after Initialize.
    table = [(0, t) for t in (*range(13), 17)]
    table += [(i, 2) for i in (1, 2, 3, 4, 4, 5, 5, 6, 7, 8)]
    for i, (symbol, kind) in enumerate(table):
        r.u.mem_write(rel + 8 * i, struct.pack("<II", i * 4, symbol * 256 + kind))
        r.u.mem_write(data + 4 * i, struct.pack("<I", 0x12340002 if kind != 4 else 0x08000003))
    r.wr(sections + 80 + 4, 9, 0, 0, rel, len(table) * 8, symbols, data)

    def lookup():
        assert r.rr(3) == other
        name = r.text(r.rr(4))
        r.tracecall("lookup", name)
        return 0x10040000 if name == "other" else 0

    def search(index, match, result):
        name = r.text(r.rr(index))
        r.tracecall(match, name)
        r.wr(r.rr(index + 1), int(name == match))
        return result

    def create():
        name = r.text(r.rr(3))
        assert r.rr(4) == loader and r.rd(r.rr(6)) == 0
        r.tracecall("create", name, r.text(r.rr(7)))
        r.wr(r.rr(5), 77)
        r.wr(r.rr(6), int(name != "borrowed"))
        return 0 if name == "empty" else 0x10070000

    def message():
        fmt = r.text(r.rr(4))
        r.tracecall("message", fmt, r.text(r.rr(5)) if "%s" in fmt else None)

    def allocate():
        assert (r.rr(3), r.rr(4)) == (16, 0)
        r.tracecall("new")
        return node

    r.at("dlsym__FPvPCc", lookup)
    r.wr(handle + 0x42C, r.callback(0x80001040, lambda: search(3, "callback", 0x10050000)))
    r.at("Search__Q24EAGL10SymbolPoolPCcRb", lambda: search(4, "pool", 0x10060000))
    r.callback(0x80001080, create)
    r.at("FindConstructor__Q24EAGL27RuntimeAllocConstructorPoolPCc",
         lambda: 0x80001080 if r.text(r.rr(4)) == "Mesh" else 0)
    r.at("FindDestructor__Q24EAGL27RuntimeAllocConstructorPoolPCc", lambda: 0x80001090)
    r.wr(address("_12EAGLInternal.EAGLMalloc"), r.callback(0x800010A0, allocate))
    r.at("PrintMessage__4EAGLiPCce", message)
    r.at("RunConstructors__Q24EAGL13DynamicLoader",
         lambda: r.tracecall("run", r.rd(handle + 12), r.rd(loader + 44)))

    r.call(RESOLVE, loader)
    r.call(RESOLVE, loader)  # A second call must leave the swapped records alone.
    return (r.trace, r.rd(loader + 44), r.rd(loader + 12),
            struct.unpack(">4I", r.u.mem_read(node, 16)),
            tuple(r.rd(data + i * 4) for i in range(len(table))),
            bytes(r.u.mem_read(symbols, len(names) * 16)), bytes(r.u.mem_read(rel, len(table) * 8)))


def construct(r, directory, success, owns):
    loader, dynamic, data, shapes, names = (0x10030000 + i * 0x1000 for i in range(5))
    init = address(LOCAL + "g_pEAGLInitMap")
    strings(r)
    # Two A001 entries exercise duplicate keys and a negative bucket remainder.
    r.wr(shapes + 8, 2, 0, 0x41303031, 0x100, 0x41303031, 0x200)
    candidates = (("moh_tar_1", 0x10091000), ("moh_tar_2", 0), ("irrelevant", 0x10093000))

    def zero():
        assert r.rr(4) == 0
        r.tracecall("zero", r.rr(5))
        r.u.mem_write(r.rr(3), bytes(r.rr(5)))
        return r.rr(3)

    def create():
        r.tracecall("loader", *[r.rr(i) for i in range(3, 9)])
        return dynamic if success else 0

    def next_symbol():
        assert r.text(r.rr(4)) == "EAGL::TAR"
        i = r.rd(r.rr(5))
        if i == len(candidates):
            return 0
        name, value = candidates[i]
        r.cstring(names + 32 * i, name)
        r.wr(r.rr(5), i + 1)
        r.wr(r.rr(6), names + 32 * i, 0, value, 0)
        return 1

    def resolve_map():
        base = r.rd(init)
        count = r.rd(base)
        entries = []
        for i in range(count):
            entry = base + 4 + i * 12
            key, value, link = struct.unpack(">iII", r.u.mem_read(entry, 12))
            bucket = key % 4096 if key >= 0 else -((-key) % 4096)
            head = r.rd(base + 0xC004 + bucket * 4)
            entries.append((key, value, link - base if link else None, head - base))
        r.tracecall("resolve", entries)

    r.wr(address("_12EAGLInternal.EAGLMalloc"), r.callback(0x80001080, lambda: dynamic))
    r.at("__Q24EAGL13DynamicLoaderPvUiT1bPFPCcRb_Pv", create)
    r.at("memset", zero)
    r.at("GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol", next_symbol)
    r.at("FindConstructor__Q24EAGL15ConstructorPoolPCc", lambda: 0x80001440)
    r.at("FindDestructor__Q24EAGL15ConstructorPoolPCc", lambda: 0x80001460)
    r.at("RemoveType__Q24EAGL15ConstructorPoolPCc", lambda: r.tracecall("remove", r.text(r.rr(4))))
    r.at("AddType__Q24EAGL15ConstructorPoolPCcPFPvPQ24EAGL13DynamicLoaderPCc_vPFPv_v",
         lambda: r.tracecall("add", r.text(r.rr(4)), r.rr(5), r.rr(6)))
    r.at(RESOLVE, resolve_map)
    r.at("__builtin_delete", lambda: r.tracecall("free", r.rr(3)))
    r.call(CTOR, loader, data, 32, int(owns), 0x10088000, shapes if directory else 0)
    return r.trace, bytes(r.u.mem_read(loader, 16)), r.rd(init)


def load(r, cached, separate):
    result, data, loader, sentinel, node = (0x10040000 + i * 0x1000 for i in range(5))
    r.wr(address(LOCAL + "g_mapByPointer") + 4, sentinel)
    if cached:
        r.wr(sentinel + 4, node)
        r.wr(node + 16, data, loader)
        r.wr(loader, 9)

    def allocate():
        r.tracecall("allocate", r.text(r.rr(3)), r.rr(4), r.rr(5))
        return loader

    def insert():
        r.tracecall("insert", r.rd(r.rr(6)), r.rd(r.rr(6) + 4))
        r.wr(r.rr(3), node)

    r.at("DWI_alloc", allocate)
    r.at(CTOR, lambda: r.tracecall("create", *[r.rr(i) for i in range(3, 9)]))
    r.hooks[0x8029064C] = insert  # PointerMap's hinted insert_unique.
    if separate:
        r.call(LOAD, result, data, 64, 0x100a0000, 0x100b0000)
    else:
        r.call("LoadFromMemory__Q24EALA10EAGLLoaderPvUiPCc", result, data, 64, 0x100b0000)
    return r.trace, r.rd(result), r.rd(loader), r.rd(node + 20)



def resolve_local(r, populated, key):
    table, name, out = 0x10020000, 0x10040000, 0x10040100
    r.wr(address(LOCAL + "g_pEAGLInitMap"), table if populated else 0)
    r.cstring(name, key)
    # The signed remainder for shape_A001 selects a slot before buckets.
    h = -1966466461
    bucket = table + 4 + 4096 * 12 - ((-h) % 4096) * 4
    r.wr(bucket, table + 4)
    r.wr(table, 3, h + 4096, 0x1100, table + 16, h, 0x1200, table + 28, h, 0x1300, 0)
    r.wr(out, 7)
    result = r.call(LOCAL_RESOLVE, name, out)
    return result, r.rd(out)


def tar(r, source):
    data, loader, symbol, shape = (0x10060000 + i * 0x1000 for i in range(4))
    strings(r)
    r.cstring(symbol, "other" if source == "other" else "moh_tar_test")
    r.u.mem_write(data + 4, b"A001")
    r.wr(data + 28, 1, 2, 3)
    r.wr(address(LOCAL + "oldTARConstructor"), r.callback(0x80001300, lambda: r.tracecall("other")))

    def lookup(kind, arg):
        r.tracecall(kind, r.text(r.rr(arg)))
        r.wr(r.rr(arg + 1), int(kind == source))
        return shape if kind == source else 0

    def get_addr():
        r.tracecall("loader", r.text(r.rr(5)))
        assert r.text(r.rr(4)) == "SHAPE"
        if source == "loader":
            r.wr(r.rr(6), shape)
        return int(source == "loader")

    def create():
        r.tracecall("create", r.rr(4))
        r.u.mem_write(r.rr(3), bytes(88))
        return r.rr(3)

    r.at(LOCAL_RESOLVE, lambda: lookup("local", 3))
    r.at("Search__Q24EAGL10SymbolPoolPCcRb", lambda: lookup("pool", 4))
    r.at("GetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv", get_addr)
    r.at("__Q24EAGL3TARPC5SHAPE", create)
    r.at("GetShape__CQ24EAGL3TAR", lambda: 0)
    for key in ("U", "V"):
        r.at("SetClampMode" + key + "__Q24EAGL12TARExtensionQ24EAGL11GCClampMode",
             lambda k=key: r.tracecall(k, r.rr(4)))
    r.at("SetFilterMode__Q24EAGL3TARQ24EAGL10FilterMode", lambda: r.tracecall("filter", r.rr(4)))
    r.call("TARConstructor_" + LOCAL[:-1] + "PvPQ24EAGL13DynamicLoaderPCc", data, loader, symbol)
    failed = address(LOCAL + "failed_shape")
    return r.trace, failed + r.rd(failed + 20)


def file_cache(r, in_level, hit):
    result, name, data, resource, sentinel, node = (0x10080000 + i * 0x1000 for i in range(6))
    map_name = "g_mapByPointer" if in_level else "g_mapByFilename"
    r.wr(address(LOCAL + map_name) + 4, sentinel)
    r.wr(sentinel + 4, node if hit else 0)
    r.cstring(name, "level")
    r.wr(node + 16, data if in_level else name, resource if in_level else name + 5, 0, 0, resource)
    if hit:
        r.wr(resource, 5)

    def read():
        r.tracecall("read", r.text(r.rr(3)))
        r.wr(r.rr(4), 64)
        return data

    def insert():
        r.wr(r.rr(3), node)

    r.at("TLT_LoadFileNormal__FPCcPii", read)
    r.at("TLT_LoadFileFromLevelBigFile__FPCcPi", read)
    r.at("DWI_alloc", lambda: resource)
    r.at(CTOR, lambda: r.tracecall("create", r.rr(4), r.rr(5), r.rr(6)))
    r.at("__builtin_delete", lambda: None)
    r.at("memcmp", lambda: 0)
    r.hooks[0x8029064C] = insert
    r.hooks[0x80290BF4] = insert
    # STLport's string construction and copy functions.
    r.hooks[0x8027E2BC] = lambda: r.wr(r.rr(3), name, name + 5, name + 6)
    r.hooks[0x8027E344] = lambda: r.wr(r.rr(3), name, name + 5, name + 6)
    r.call("LoadFromFile__Q24EALA10EAGLLoaderPCcb", result, name, int(in_level))
    return r.trace, r.rd(result), r.rd(resource)


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class LoaderResolution(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, folder, fn, *args):
        if not (folder / "compiled.elf").exists():
            self.skipTest("Build " + folder.name)
        expected = fn(Run(), *args)
        actual = fn(Run(folder), *args)
        self.assertEqual(expected, actual)
        return actual

    def test_resolve(self):
        folder = ppc.built_unit("loading_DynamicLoaderResolve")
        for mode in ("null", "done", "live"):
            with self.subTest(mode=mode):
                trace, done, head, de, words, symbols, _ = self.compare(folder, resolve, mode)
                if mode != "live":
                    self.assertFalse(trace)
                    continue
                self.assertEqual(trace[-1], ("run", 1, 0))
                self.assertEqual(done, 1)
                self.assertEqual(head, 0x10019000)
                self.assertEqual(de, (0x80001090, 0x10070000, 77, 0x1002A000))
                self.assertEqual(trace.count(("message", "   %s\n", "missing")), 1)
                self.assertEqual(trace.count(("new",)), 1)
                self.assertEqual(words[14:19], (0x22380002, 0x22390002, 0x223A0002,
                                                0x223B0002, 0x223B0002))
                self.assertEqual(symbols[13::16], bytes([0, 2, 3, 4, 5, 0, 0, 5, 5]))

    def test_construct(self):
        folder = ROOT / "build/reconstruction/units/eagl_loader_ctor"
        for directory, success, owns in [(True, True, False), (False, True, True),
                                         (False, False, True), (False, False, False)]:
            with self.subTest(directory=directory, success=success, owns=owns):
                trace, _, active = self.compare(folder, construct, directory, success, owns)
                self.assertEqual(active, 0)
                if success:
                    self.assertEqual(trace[-1], ("add", "EAGL::TAR", 0x80001440, 0x80001460))
                    entries = next(t[1] for t in trace if t[0] == "resolve")
                    self.assertEqual(len(entries), 3 if directory else 1)
                    self.assertEqual(entries[0], (593047870, 0x10091000, None, 4))
                    if directory:
                        self.assertEqual(entries[-1], (-1966466461, 0x10033200, 16, 28))
                else:
                    self.assertEqual(("free", 0x10032000) in trace, owns)

    def test_memory_cache(self):
        folder = ROOT / "build/reconstruction/units/eagl_loading_eagl_loader_memory"
        for cached, separate in ((True, True), (True, False), (False, True), (False, False)):
            trace, result, refs, stored = self.compare(folder, load, cached, separate)
            self.assertEqual((result, refs, stored), (0x10042000, 10 if cached else 1, 0x10042000))
            self.assertEqual([e[0] for e in trace], [] if cached else ["allocate", "create", "insert"])
            if not cached:
                self.assertEqual(trace[1][-2:], (0x100A0000 if separate else 0, 0x100B0000))

    def test_file_cache(self):
        for in_level, hit in ((True, True), (False, True), (True, False), (False, False)):
            trace, result, refs = self.compare(UNITS / "eagl_loader_file", file_cache, in_level, hit)
            self.assertEqual((result, refs), (0x10083000, 6 if hit else 1))
            self.assertEqual(("read", "level") in trace, in_level or not hit)
            self.assertEqual(("create", 0x10082000, 64, int(not in_level)) in trace, not hit)

    def test_temporary_symbols(self):
        for present, name in ((True, "shape_A001"), (False, "shape_A001"), (True, "missing")):
            result = self.compare(UNITS / "eagl_loader_resolve_symbol", resolve_local, present, name)
            self.assertEqual(result, (0x1200, 1) if present and name != "missing" else (0, 0))

    def test_tar_dispatch(self):
        for route in ("local", "pool", "loader", "missing", "other"):
            trace, fallback = self.compare(UNITS / "eagl_loader_tar", tar, route)
            if route == "other":
                self.assertEqual(trace, [("other",)])
                continue
            lookup = [("local", "shape_A001"), ("pool", "shape_A001"), ("loader", "shape_A001")]
            self.assertEqual(trace[:-4], lookup[:{"local": 1, "pool": 2}.get(route, 3)])
            self.assertEqual(trace[-4:], [("create", fallback if route == "missing" else 0x10063000),
                                         ("U", 1), ("V", 2), ("filter", 3)])
