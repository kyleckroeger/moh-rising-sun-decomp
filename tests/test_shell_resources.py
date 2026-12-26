"""Run the original and source-built UI routines in isolation with Unicorn."""

import itertools
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from test_frontend_screens import addr, memory, OBJ, PKG, ENG, BUTTON, CORE, EXTRA
from test_feng_animation_lists import copy_stubs

EXACT = ppc.ROOT / "build/reconstruction/units"
FENG = "14CFengInterface"
SHELL = "12ShellManager"
POINT = "TransformPoint__CQ24EAGL9TransformRC6COORD4R6COORD4"


def resources(r, mode):
    # Exercise both maps, including repeated font and texture requests. The
    # allocator, disc, asset construction and destruction are outside this unit.
    cursor = 0x10100000

    def allocate(size):
        nonlocal cursor
        ptr = cursor
        cursor += (size + 31) & ~31
        return ptr

    def asset():
        r.tracecall("allocate", r.rr(4), r.rr(5))
        return allocate(r.rr(4))

    def read():
        r.tracecall("load", r.rr(3), r.text(r.rr(4)))
        return CORE

    def extension():
        dst = r.rr(3)
        name = r.text(r.rr(5)) + "." + r.text(r.rr(6))
        r.cstring(dst, name)
        return len(name)

    copy_stubs(r)
    r.string_stubs()
    r.at("__builtin_new", lambda: allocate(r.rr(3)))
    r.at("__builtin_delete", lambda: None)
    r.at("DWI_alloc", asset)
    r.at("TLT_GetPauseBigFile__Fv", lambda: ENG)
    r.at("TLT_LoadFileFromBigFile__FPcPCcPi", read)
    r.at("sprintf", extension)
    r.at("__7CSpriteP9ShapeFile", lambda: r.rr(3))
    r.at("__5CFontPc", lambda: r.rr(3))
    r.at("_._5CFont", lambda: r.tracecall("font", r.rr(3)))
    r.at("_._7CSprite", lambda: r.tracecall("sprite", r.rr(3)))
    r.wr(addr("_7CScreen.m_sVideoMode"), mode)
    r.call("__11ShellLoader", OBJ)
    assert r.call("Startup__11ShellLoader", OBJ) == 0 and r.rd(OBJ) == ENG
    r.cstring(EXTRA, "menu.fng")
    r.wr(BUTTON, 0, 1)
    assert r.call("LoadPackage__11ShellLoaderPCcPPUcRb", OBJ, EXTRA, BUTTON, BUTTON + 4) == CORE
    assert r.rd(BUTTON) == CORE and r.rd(BUTTON + 4) == 0

    for i, (name, kind) in enumerate([("a\\flag.bmp", 1), ("flag.tga", 1),
                                     ("FEFont12.fnt", 2), ("FEFont12.ttf", 2), ("tiny", 2)]):
        filename = EXTRA + 128 * i
        r.cstring(filename, name)
        r.wr(BUTTON + i * 24, i, filename, kind, 0, 0, 0xfeed)
    load = "LoadResources__11ShellLoaderP9FEPackagelP17FEResourceRequest"
    assert r.call(load, OBJ, PKG, 5, BUTTON) == 1
    handles = [r.rd(BUTTON + i * 24 + 16) for i in range(5)]
    assert handles[0] == handles[1] and handles[2] == handles[3] and len(set(handles)) == 3
    assert [r.rd(BUTTON + i * 24 + 20) for i in range(5)] == [0, 0, mode, mode, 0]
    assert [t[2] for t in r.trace if t[0] == "load"] == ["menu.fng", "flag.gsh", "FEFont12.gfn", "tiny.gfn"]
    assert r.call("Shutdown__11ShellLoader", OBJ) == 0
    assert r.trace[-3:] == [("font", handles[2]), ("font", handles[4]), ("sprite", handles[0])]
    r.call("_._11ShellLoader", OBJ, 0)
    assert sum(t[0] in ("font", "sprite") for t in r.trace) == 3
    return r.trace


def drawable(r, context, resource):
    copy_stubs(r)
    r.u.mem_write(BUTTON + 32, struct.pack(">HH", context, 0))
    r.wr(BUTTON + 36, resource, 0, EXTRA)
    r.wr(EXTRA, 128, 96, 160, 200)
    r.wf(EXTRA + 28, 7.0, -3.0, 9.0)
    r.wf(EXTRA + 56, 2.0, 4.0, 1.0, 0.25, 0.5, 0.75, 1.0)
    for base in [96, 160]:
        r.wf(OBJ + base + context * 96 + 64, 0.5, 0.5, 0.25, 1.0)
    r.at(POINT, lambda: r.tracecall("point", r.rr(3), r.rf(r.rr(4), 4)))


def image(r, case):
    ui, context, kind = case
    drawable(r, context, ENG if kind != "missing" else 0)
    r.at("printf", lambda: r.tracecall("warning", r.text(r.rr(3))))
    r.at("GenerateXformMatrix__" + ui + "PQ24EAGL9TransformP9FEObjDataUs",
         lambda: r.tracecall("matrix", r.rr(5), r.rr(6)))
    r.at("PostMult__Q24EAGL9TransformRCQ24EAGL9Transform", lambda: r.tracecall("view", r.rr(4)))
    r.at("__7CSpritePCcQ27CSprite15ESpriteLoadType", lambda: r.rr(3))
    r.at("_._7CSprite", lambda: None)

    def draw():
        packed = r.rd(r.rr(5))
        assert memory(r, r.rr(5), 16) == struct.pack(">I", packed) * 4
        assert packed == (0x50188064 if context else 0xa06080c8)
        if kind == "image":
            assert r.rf(r.rr(6), 8) == (0.25, 0.5, 0.75, 0.5, 0.75, 1.0, 0.25, 1.0)
        r.tracecall("quad", r.rf(r.rr(4), 16), packed)

    r.at("DrawQuad__7CSpriteP6COORD4PQ24EAGL6ColourP6COORD2", draw)
    r.at("DrawQuadNoTex__7CSpriteP6COORD4PQ24EAGL6Colour", draw)

    def untextured():
        assert (r.rr(4), r.rr(5)) == (4, 5)
        vertices = [r.rr(3) + 24 * i for i in range(4)]
        assert all(r.rd(v + 20) == 0xa06080c8 for v in vertices)
        r.tracecall("quad", [r.rf(v + 8) for v in vertices])

    r.at("DrawPolyNoTex__7CSpriteP15_spritepolyvertiQ27CSprite13EPolyPrimType", untextured)
    if kind == "simple" and ui == FENG:
        r.call("Render__14CFengInterfaceP13FESimpleImage", OBJ, BUTTON)
    elif kind == "simple":
        r.call("RenderSimpleImage__12ShellManagerP13FESimpleImage", OBJ, BUTTON)
    else:
        r.call("RenderImage__" + ui + "P7FEImage", OBJ, BUTTON)
    if kind == "missing":
        assert r.trace == [("warning", "RenderImage: NULL sprite!\n")]
    else:
        assert [t[0] for t in r.trace] == ["matrix", "view"] + ["point"] * 4 + ["quad"]
    return r.trace


def string(r, case):
    ui, context, mode, flag = case
    drawable(r, context, ENG)
    r.wr(BUTTON + 40, flag)
    r.wr(BUTTON + 104, 5)
    r.wr(addr("_7CScreen.m_sVideoMode"), mode)
    r.at("Convert__C12FEWideStringPc", lambda: r.cstring(r.rr(4), "text"))
    r.at("SetColor__5CFontG6CColor", lambda: r.tracecall("color", r.rd(r.rr(4))))
    r.at("SetScale__5CFontff", lambda: r.tracecall("scale", r.fr(1), r.fr(2)))
    r.at("SetJustification__5CFontUi", lambda: r.tracecall("justify", r.rr(4)))
    r.at("DrawText__5CFontffPCc", lambda: r.tracecall("draw", r.fr(1), r.fr(2), r.text(r.rr(4))))
    r.call("RenderString__" + ui + "P8FEString", OBJ, BUTTON)
    assert r.trace[0][2] == (7.0, -3.0, 9.0 if ui == SHELL else 0.0, 1.0)
    expected = 0x50188064 if context and ui == SHELL else 0xa06080c8
    assert r.trace[-4] == ("color", expected)
    x = 1.52 if mode and (ui == FENG or not flag) else 2.0
    assert ppc.normalized(r.trace[-3]) == ("scale", x, 4.6 if mode else 4.0)
    assert r.trace[-2:] == [("justify", 10), ("draw", 7.0, -3.0, "text")]
    return ppc.normalized(r.trace)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class ShellResources(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def compare(self, unit, fn, cases):
        if not (unit / "compiled.elf").exists():
            self.skipTest("Build " + unit.name + " first")
        for case in cases:
            with self.subTest(unit=unit.name, case=case):
                self.assertEqual(fn(Run(), case), fn(Run(unit), case))

    def test_loader_caches(self):
        self.compare(EXACT / "shell_loader", resources, [0, 1])

    def test_image_renderers(self):
        for ui, unit in [(FENG, "frontend_FengInterfaceDraw"), (SHELL, "frontend_shellManager")]:
            self.compare(EXACT / unit, image, itertools.product([ui], [0, 2], ["missing", "image"]))
        self.compare(EXACT / "frontend_FengInterfaceDraw", image,
                     itertools.product([FENG], [0, 2], ["simple"]))
        self.compare(EXACT / "frontend_shellManager", image,
                     itertools.product([SHELL], [0, 2], ["simple"]))

    def test_string_renderers(self):
        for ui, unit in [(FENG, EXACT / "frontend_FengInterfaceDraw"), (SHELL, ppc.built_unit("frontend_shellManager"))]:
            self.compare(unit, string, itertools.product([ui], [0, 2], [0, 1], [0, 1]))
