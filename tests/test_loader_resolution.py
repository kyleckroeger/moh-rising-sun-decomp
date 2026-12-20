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


def load(r, cached):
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
    r.call(LOAD, result, data, 64, 0x100a0000, 0x100b0000)
    return r.trace, r.rd(result), r.rd(loader), r.rd(node + 20)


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
        folder = BASE / "compare_loading_DynamicLoaderResolve"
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
        folder = BASE / "compare_loading_EAGLLoaderCtor"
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
        for cached in (True, False):
            trace, result, refs, stored = self.compare(folder, load, cached)
            self.assertEqual((result, refs, stored), (0x10042000, 10 if cached else 1, 0x10042000))
            self.assertEqual([e[0] for e in trace], [] if cached else ["allocate", "create", "insert"])
