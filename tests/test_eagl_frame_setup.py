"""Isolated PowerPC tests of EAGL frame, material, profiler and startup paths.

The target and the candidate see the same inputs and stubbed subsystem boundaries.
These tests do not exercise GX hardware, clock precision or the game runtime.
"""

import json
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run


def sym(name):
    return ppc.symbols[name]["address"]


def words(r, address, count):
    return tuple(r.rd(address + 4 * i) for i in range(count))


def replay_clock(r, name, readings, samples):
    # Both images read TBL inline. Observe the target register immediately
    # after each mftb and replay the same sample at the candidate's next PC.
    for offset, register in readings:
        pc = r.entries[name]["address"] + offset
        assert r.rd(pc - 4) == 0x7c0c42e6 | (register << 21)
        if r.candidate_ranges:
            hook = lambda *_, n=register: r.rw(n, samples.pop(0))
        else:
            hook = lambda *_, n=register: samples.append(r.rr(n))
        r.u.hook_add(ppc.UC_HOOK_CODE, hook, begin=pc, end=pc)


def setup_frame(r, tv, aa, alpha, old_size):
    context, mode, old = 0x10020000, 0x10030000, 0x10040000
    private = "_Q212EAGLInternal20RenderContextPrivate."
    extension = "_Q24EAGL22RenderContextExtension."
    r.wf(context + 84, 317, 224)
    r.wr(context + 100, -1, -1, -1, -1, old_size)
    r.wr(context + 184, old if old_size else 0, 0, 0, 0x4000)
    r.wr(context + 232, 1)
    r.wr(sym(private + "gRenderMode"), mode if tv == -1 else 0)
    r.u.mem_write(sym(private + "gOverScanYAdjust"), b"\0\x07")
    r.wr(sym(private + "gFrameBuffersInitialized"), bool(old_size))
    r.wr(sym(private + "gVSyncCallbackRefCount"), 0)
    r.wr(sym(extension + "gVolatileBuffers"), 0, 0, 4096, 0)
    r.wr(sym("_Q24EAGL26RenderContextExtensionBase.gEnableDestinationAlpha"), alpha)

    def adjust():
        r.tracecall("overscan", r.rr(3), r.rr(4), r.rr(5), r.rr(6))
        r.u.mem_write(r.rr(4) + 4, struct.pack(">7H", 640, 448, 480, 0, 0, 640, 480))
        r.u.mem_write(r.rr(4) + 25, bytes([aa]))

    def allocate():
        r.tracecall("alloc", r.rr(3), r.text(r.rr(4)) if r.rr(4) else "")
        return next(blocks)

    blocks = iter(0x10100000 + i * 0x100000 for i in range(6))
    r.wr(sym("_12EAGLInternal.EAGLMalloc"), r.callback(0x80001000, allocate))
    r.wr(sym("_12EAGLInternal.EAGLFree"),
         r.callback(0x80001004, lambda: r.tracecall("free", r.rr(3), r.rr(4))))
    r.at("VIGetTvFormat", lambda: tv)
    r.at("GXAdjustForOverscan", adjust)
    r.at("GXInit", lambda: 0x10900000)
    r.at("GXGetYScaleFactor", lambda: r.fw(1, 2.0))
    r.at("GXSetDispCopyYScale", lambda: r.tracecall("scale", r.fr(1)))
    r.at("GXSetViewport", lambda: r.tracecall("viewport", *(r.fr(i) for i in range(1, 7))))
    r.at("OSPanic", lambda: r.tracecall("panic", r.rr(4)))
    r.at("PrintMessage__4EAGLiPCce", lambda: r.tracecall("print", r.text(r.rr(4))))
    for name, count in (
        ("VISetBlack", 1), ("MEM_fill", 3), ("DCStoreRange", 2), ("VIConfigure", 1),
        ("DCInvalidateRange", 2), ("GXSetMisc", 2), ("GXSetDispCopyGamma", 1),
        ("GXSetCopyClear", 0), ("VISetPostRetraceCallback", 1), ("GXSetDrawSyncCallback", 1),
        ("GXSetBreakPtCallback", 1), ("OSInitMessageQueue", 3), ("OSSendMessage", 1),
        ("GXSetScissor", 4), ("GXSetDispCopySrc", 4), ("GXSetDispCopyDst", 2),
        ("GXSetCopyFilter", 4), ("GXSetPixelFmt", 2), ("GXSetDither", 1),
        ("GXCopyDisp", 2), ("VISetNextFrameBuffer", 1), ("VIFlush", 0), ("VIWaitForRetrace", 0),
    ):
        r.at(name, lambda n=name, c=count: r.tracecall(n, *(r.rr(3 + i) for i in range(c))))
    result = r.call("SetupFrameBuffers__Q24EAGL13RenderContext", context)
    return result, r.trace, words(r, context + 92, 2), r.rd(context + 116), r.rd(context + 184)


def process_pcode(r, changed, use_default):
    data, prim, stream, buffer = 0x10020000, 0x10021000, 0x10022000, 0x10023000
    dest, cache, fixed, variable = 0x10024000, 0x10025000, 0x10026000, 0x10027000
    a, b, block = 0x10028000, 0x10029000, 0x1002a000
    r.wr(prim, 0, 0 if use_default else stream, 3, a, 2, b, 1, block)
    r.wr(b, 0, 11)
    r.wr(block, 0xfffe0000)
    r.wr(data + 8, 0x1212, 0, dest, cache, 2, fixed, variable, stream)
    r.wr(buffer, 0x10050000, 0x10050003)
    r.wr(cache, a + 16, b)
    r.wr(sym("_Q24EAGL7GeoPrim.gLastIdentifier"), 0 if changed else 0x1212, -2)
    r.wr(sym("_12EAGLInternal.CurrentVariation"), 2)
    r.wr(sym("_Q24EAGL12RenderMethod.gCleanUpFunction"),
         r.callback(0x80001000, lambda: r.tracecall("cleanup")))
    # Vary slot 0, upload two slots, reserve one fixed and one variable range,
    # dirty texture 3, set the display list and select byte indices for position.
    code = bytes.fromhex("01 02 00 00000008 03 0004 0103 ff00 05 0007 05 0000 00 "
                         "06 0104 ff00 04 03 07 10090000 00000100 08 09 00")
    r.u.mem_write(stream, code)
    ext = "__Q24EAGL22RenderContextExtension"
    r.at("GetCurrentVolatileBuffer" + ext, lambda: buffer)
    r.at("StartDataStuffing" + ext + "PvUi", lambda: r.tracecall("start", r.rr(3), r.rr(4)))
    r.at("StuffData" + ext + "PCvUi", lambda: r.tracecall("stuff", r.rr(3), r.rr(4)))
    r.at("StopDataStuffing" + ext, lambda: r.tracecall("stop"))
    r.call("ProcessPCode__12EAGLInternalRQ212EAGLInternal9PCodeDataPQ24EAGL7GeoPrimi",
           data, prim, -1 if use_default else 2)
    return (r.trace, words(r, data, 48), words(r, dest, 2), words(r, cache, 2),
            r.rd(fixed), r.rd(variable), r.rd(buffer + 4), r.rd(prim + 12))


def draw_region(r, draw_pass, average, highlight, x, total):
    region, name = 0x10020000, 0x10020180
    extent = 0x10020200
    p = "_Q24EAGL14ProfilerRegion."
    r.wf(sym(p + "gScreenWidth"), 320, 10, 80)
    r.wr(sym(p + "gHighlightPos"), 3 if highlight else 0)
    r.wr(sym(p + "gBufferHead"), 29)
    r.wr(sym("_Q24EAGL8Profiler.gAverageMode"), average)
    r.wr(sym("FONTstand"), 0x10040000)
    r.wr(sym("TIMERhz"), 100)
    r.wr(region, name)
    r.wf(region + 136, *range(32), total)
    r.wr(region + 268, 0xff123456)
    r.wr(region + 288, 3)
    r.cstring(name, "frame")
    r.wf(extent, 32)

    def rect():
        for i, v in enumerate((-2, -4, 60, 12)):
            r.wf(r.rr(5 + i), v)

    def shape():
        for i, v in enumerate((0, 0, 320, 240, 0, 1)):
            r.wf(r.rr(4 + i), v)

    def draw():
        fmt = r.text(r.rr(4))
        value = r.text(r.rr(5)) if fmt == "%s" else r.rr(5) if fmt == ".%02d" else r.fr(3)
        r.tracecall(fmt, r.fr(1), r.fr(2), value)

    r.at("GetShape__CQ24EAGL8ViewPortRfN51", shape)
    r.at("FONT_getrecta", rect)
    r.at("FONT_drawtextfa", draw)
    r.at("TIMER_gettick", lambda: 8)
    suffix = "__Q24EAGL11DrawGouraud"
    r.at("Begin" + suffix + "Q24EAGL13PrimitiveType", lambda: r.tracecall("begin", r.rr(4)))
    r.at("AddVertex" + suffix + "RC6COORD3RCQ24EAGL6Colour",
         lambda: r.tracecall("vertex", r.rf(r.rr(4), 3), r.rd(r.rr(5))))
    r.at("End" + suffix, lambda: r.tracecall("end"))
    r.at("InternalFlush" + suffix, lambda: r.tracecall("flush"))
    r.fw(1, x)
    r.fw(2, 80)
    r.call("DrawRegion__Q24EAGL14ProfilerRegionffUiiRf", region, 3, draw_pass, extent)
    return r.trace, r.rf(extent, 1)[0]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class FrameSetup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, run, *args):
        if (ROOT / "config/GR8E69" / (unit + ".json")).exists():
            path = ROOT / "build/reconstruction/units" / unit
        else:
            path = ppc.built_unit(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("requires local build of " + unit)
        expected = ppc.normalized(run(Run(), *args))
        self.assertEqual(ppc.normalized(run(Run(path), *args)), expected)
        return expected

    def test_framebuffer_cold_and_resize(self):
        for tv, aa, alpha, size in ((0, 0, 0, 0), (1, 0, 1, 0), (2, 1, 1, 4), (-1, 0, 0, 500000)):
            result, trace, depth, capacity, buffer = self.check(
                "eagl_rendercontext_framebuffers", setup_frame, tv, aa, alpha, size)
            self.assertEqual(result, 0xffffffff)
            self.assertEqual(depth, (16, 16) if aa else (24, 24))
            self.assertEqual(capacity, max(size, 320 * 480 * 2))
            self.assertEqual(trace[1 if tv != -1 else 0][-1], {0: 16, 1: 0, 2: 16, -1: 7}[tv])
            self.assertEqual(trace[-2:], (("VIWaitForRetrace",),) * 2)
            self.assertIn(("GXCopyDisp", buffer, 1), trace)
            self.assertEqual(("GXSetDither", 1) in trace, bool(alpha and not aa))
            self.assertFalse(any(t[0] == "panic" for t in trace))

    def test_pcode_upload_hit_and_miss(self):
        for changed, default in ((True, False), (False, False), (False, True)):
            trace, state, dest, cache, fixed, variable, end, source = self.check(
                "eagl_process_pcode", process_pcode, changed, default)
            self.assertEqual(state[3], 0 if default else 0xfffffffe)
            self.assertEqual(state[44:48], (int(changed or default), changed, 0, default))
            self.assertEqual(state[10:12], (0x10090000, 0x100))
            self.assertEqual(state[15], 1)
            self.assertEqual(state[29], 1)
            self.assertEqual(cache, (source, 0x10029000))
            self.assertEqual((variable - fixed, end - variable), (64, 64))
            if changed:
                self.assertEqual(dest, (0x10050020, 0x1005002c))
                self.assertEqual(trace, (("cleanup",), ("start", dest[0], 18),
                                         ("stuff", source, 12), ("stuff", cache[1], 6), ("stop",)))
            else:
                self.assertFalse(trace)

    def test_overlay_geometry_and_text(self):
        for draw_pass, average, highlight, x, total in (
            (0, False, True, 200, 80), (0, False, False, 310, 48), (1, True, False, 50, 80),
            (1, False, False, 50, 96), (2, False, True, 200, 8), (2, False, False, 10, 16),
            (2, False, True, 310, 512),
        ):
            trace, extent = self.check("eagl_profiler_draw_region", draw_region, draw_pass,
                                       average, highlight, x, total)
            self.assertEqual(extent, 32 + (total if draw_pass == 0 else 0))
            self.assertIn(("flush",), trace)
            if draw_pass == 1:
                self.assertEqual(len(trace), 7 if average else 67)
            if draw_pass == 2:
                self.assertEqual(trace[1][0], ".%02d" if total == 8 else "%.1f" if total == 16 else "%.0f")

    def test_raw_keys_and_backwards_pointer_bits(self):
        def evaluate(r, time, start, fields):
            obj, anim, dest = 0x10030000, 0x10031000, 0x10032000
            keys = anim + (12 if fields == 1 else 16)
            r.wr(obj + 12, anim, start)
            r.u.mem_write(anim + 4, struct.pack(">HHBB", 40, 3, fields, 8))
            # The forward search can inspect one key beyond the last payload.
            for i in range(4):
                r.wf(keys + i * 8, i * 10)
            r.at("Decode__CQ28EAGLAnim14FnRawStateChanPUcT1",
                 lambda: r.tracecall("key", (r.rr(4) - keys - 4) // 8, r.rr(5)))
            r.fw(1, time)
            result = r.call("EvalState__Q28EAGLAnim14FnRawStateChanfPQ28EAGLAnim5State", obj, dest)
            return result, r.trace, r.rd(obj + 16)

        for t, start, fields, index in ((8, 0, 1, 0), (10, 0, 2, 1), (31, 0, 2, 2),
                                        (-1, 2, 2, 0), (2, 2, 1, 1)):
            # 2 < 10, yet the reverse scan takes slot 1 on this positive pointer bit pattern.
            self.assertEqual(self.check("eagl_anim_raw_state_eval", evaluate, t, start, fields),
                             (1, (("key", index, 0x10032000),), index))

    def test_map_dispatch(self):
        def dispatch(r, kind):
            for channel in ("14RawPoseChannel", "15CompoundChannel", "10StatelessQ",
                            "11StatelessF3", "8PoseAnim"):
                name = "InitAnimMemoryMap__Q28EAGLAnim" + channel + "PQ28EAGLAnim13AnimMemoryMap"
                r.at(name, lambda cls=channel: r.tracecall(cls, r.rr(3)))
            r.wr(0x10030000, kind << 16)
            r.call("InitAnimMemoryMapAux__Q28EAGLAnim17MemoryPoolManagerPQ28EAGLAnim13AnimMemoryMap",
                   0x10020000, 0x10030000)
            return r.trace

        channels = {0: "14RawPoseChannel", 15: "15CompoundChannel", 22: "10StatelessQ",
                    23: "11StatelessF3", 25: "8PoseAnim"}
        for kind in (*channels, 1, 2, 17, 24, 26, 65535):
            trace = self.check("eagl_anim_memory_pool_map_init", dispatch, kind)
            self.assertEqual(trace, ((channels[kind], 0x10030000),) if kind in channels else ())

    def test_timed_frame_callbacks(self):
        def callback(r, name, offset, sync, pending, processed, samples):
            context = 0x10010000
            private = "_Q212EAGLInternal20RenderContextPrivate."
            r.wr(context + 188, 1)
            r.wr(sym(private + "gEndFrameProcessed"), processed)
            r.wr(sym(private + "gUseVSyncCallback"), sync)
            r.wr(sym(private + "gWaitingForEndFrameToken"), 1)
            r.wr(sym(private + "gDrawsDone"), pending)
            r.wr(sym(private + "gLastCycleCount"), 0x1630)
            r.at("Get__Q24EAGL6Device", lambda: 0x10030000)
            r.at("GetCurrentRenderContext__CQ24EAGL6Device", lambda: context)
            r.at("ReleaseGPBreakPoint__Q212EAGLInternal20RenderContextPrivate",
                 lambda: r.tracecall("release"))
            r.at("VISetBlack", lambda: r.tracecall("black", r.rr(3)))
            r.at("VIFlush", lambda: r.tracecall("flush"))
            r.at("OSSendMessage", lambda: r.tracecall("message", r.rr(3), r.rr(5)))
            replay_clock(r, name, [(offset, 9)], samples)
            r.call(name, context + 56)
            return r.trace, r.rd(context + 188), tuple(
                r.rd(sym(private + key)) for key in
                ("gEndFrameProcessed", "gWaitingForEndFrameToken", "gDrawsDone",
                 "gFrameCycles", "gLastCycleCount"))

        suffix = "__Q212EAGLInternal20RenderContextPrivate"
        for unit, name, offset, sync, done, processed, release in (
            ("break_callback", "BreakPtCallback" + suffix + "Ui", 0x90, False, False, False, True),
            ("break_callback", "BreakPtCallback" + suffix + "Ui", 0x90, True, False, False, False),
            ("finish_frame", "VSyncCallback" + suffix + "Ul", 0x8c, True, True, False, True),
            ("finish_frame", "VSyncCallback" + suffix + "Ul", 0x8c, True, False, False, False),
            ("finish_frame", "ProcessEndFrame" + suffix, 0x78, True, True, True, False),
            ("finish_frame", "ProcessEndFrame" + suffix, 0x78, False, True, True, True),
        ):
            samples = []
            trace, black, state = self.check("eagl_rendercontext_" + unit, callback, name,
                                             offset, sync, done, processed, samples)
            self.assertEqual(black, int(not release))
            self.assertEqual(("release",) in trace, release)
            self.assertFalse(samples)
            if release:
                self.assertEqual(state[3], (state[4] - 0x1630) & 0xffffffff)

    def test_profiler_clock_edges(self):
        def profile(r, name, readings, samples, active):
            obj, parent, region = 0x10020000, 0x10022000, 0x10024000
            g = sym("_Q24EAGL8Profiler.gCurrentProfile")
            r.wr(g, obj if active else parent)
            r.wr(obj, region, parent, 0, 2048, active)
            r.wr(parent, region, 0, obj, 512, 0)
            r.wr(region + 272, 100)
            replay_clock(r, name, readings, samples)
            r.call(name, obj, 0)
            return r.rd(g), words(r, obj, 5), words(r, parent, 5), r.rd(region + 272)

        for unit, method, locations, active in (
            ("section", "OpenProfileSection", [(0x18, 0)], False),
            ("section", "CloseProfileSection", [(0x10, 9)], True),
            ("destroy", "_._", [(0x1c, 9), (0x5c, 0)], True),
        ):
            samples = []
            name = (method if unit == "destroy" else method + "__") + "Q24EAGL8Profiler"
            current, obj, parent, elapsed = self.check("eagl_profiler_" + unit, profile,
                                                       name, locations, samples, active)
            self.assertFalse(samples)
            self.assertEqual(obj[-1], int(not active))
            if unit == "destroy":
                self.assertEqual(current, obj[1])
                self.assertEqual(parent[-1], 1)
            elif not active:
                self.assertEqual(elapsed, 100)

    def test_profiler_low_time_base_wrap(self):
        def run(r):
            obj, region = 0x10020000, 0x10024000
            current = sym("_Q24EAGL8Profiler.gCurrentProfile")
            r.wr(obj, region, 0, 0, 0, 0)
            r.wr(region + 272, 100)

            def sample(method, offset, register, tick):
                name = method + "ProfileSection__Q24EAGL8Profiler"
                pc = r.entries[name]["address"] + offset
                r.u.hook_add(ppc.UC_HOOK_CODE, lambda *_: r.rw(register, tick),
                             begin=pc, end=pc)
                r.call(name, obj)

            sample("Open", 0x18, 0, 0xffffffff)
            opened = r.rd(current), r.rd(obj + 12), r.rd(obj + 16)
            sample("Close", 0x10, 9, 2)
            r.call("CloseProfileSection__Q24EAGL8Profiler", obj)
            return opened, r.rd(region + 272), r.rd(obj + 16)

        opened, elapsed, active = self.check("eagl_profiler_section", run)
        self.assertEqual(opened, (0x10020000, 0xfffffff4, 1))
        self.assertEqual((elapsed, active), (100 + 3 * 12, 0))

    def test_filesys_stack_and_requested_length(self):
        def options(r, size):
            buf, source = 0x10010000, sym("gFileSysOpts")
            r.rw(13, sym("_SDA_BASE_"))
            r.wr(sym("ReadFileThreadStack"), 0x10024000)
            r.wr(sym("ReadFileThreadStackSize"), 0x1400)
            r.wr(source, 20, 2, 3, 0, 0)
            r.wr(buf, size, 0, 0, 0x1234, 0x5678)
            r.at("MEM_clear", lambda: r.tracecall("clear", r.rr(4)))
            r.at("MEM_copy", lambda: r.tracecall("copy", r.rr(5), words(r, r.rr(4), 5)))
            return r.call("FILESYS_getopts", buf), r.trace

        for size in (12, 20, 24):
            result, trace = self.check("ea_filesys_options", options, size)
            self.assertEqual(result, 1)
            self.assertEqual(trace[-1], ("copy", size, (20, 2, 3, 0x10024000, 0x1400)))
            self.assertEqual(("clear", size) in trace, size > 20)

    def test_tar_replacement_and_palette_fallback(self):
        def construct(r, missing, fmt):
            obj, loader, shape, table = 0x10030000, 0x10032000, 0x10034000, 0x10036000
            r.cstring(obj + 4, "abcd")
            r.wr(obj + 28, 0, 1, 0, 1)
            r.cstring(obj + 44, "pqrs")
            r.u.mem_write(table, fmt)

            def search():
                key = r.text(r.rr(4))
                r.tracecall("find", key)
                r.wr(r.rr(5), key == "shape_abcd" and not missing)
                return shape

            def lookup():
                key = r.text(r.rr(5))
                r.tracecall("lookup", r.rr(3), key)
                r.wr(r.rr(6), table if key == "shape_pqrs" else 0)

            def init():
                r.tracecall("init", r.rr(3), r.rr(4))
                r.u.mem_write(r.rr(3), b"\0" * 88)
                return r.rr(3)

            r.at("sprintf", lambda: r.cstring(r.rr(3), "shape_" + r.text(r.rr(5))[:4]))
            r.at("Search__Q24EAGL10SymbolPoolPCcRb", search)
            r.at("GetAddr__CQ24EAGL13DynamicLoaderPCcT1RPv", lookup)
            r.at("PrintMessage__4EAGLiPCce", lambda: r.tracecall("missing", r.text(r.rr(5))[:4]))
            r.at("__Q24EAGL3TARPC5SHAPE", init)
            for axis in "UV":
                r.at("SetClampMode" + axis + "__Q24EAGL12TARExtensionQ24EAGL11GCClampMode",
                     lambda a=axis: r.tracecall(a, r.rr(3), r.rr(4)))
            r.at("SHAPE_clut", lambda: r.rr(3) + 256)
            r.at("SwapClut__Q24EAGL3TARPC5SHAPE", lambda: r.tracecall("swap", r.rr(3), r.rr(4)))
            r.call("TARConstructor__12EAGLInternalPvPQ24EAGL13DynamicLoaderPCc", obj, loader, 0)
            return r.trace

        for missing, fmt in ((False, b"1"), (True, b"A")):
            trace = self.check("eagl_tar_constructor", construct, missing, fmt)
            self.assertEqual(("missing", "abcd") in trace, missing)
            self.assertIn(("U", 0x10030004, 0), trace)
            self.assertIn(("V", 0x10030004, 1), trace)
            self.assertEqual(trace[-1], ("swap", 0x10030000, 0x10036100 if fmt == b"A" else 0x10036000))

    def test_pool_init_and_animation_bank_registration(self):
        def initialize(r, override):
            manager, factory = 0x10010000, 0x10011000
            prefix = "_Q28EAGLAnim17MemoryPoolManager."
            r.wr(sym(prefix + "gMemoryManager"), override)
            r.wr(override or manager, sym("_vt.Q28EAGLAnim17MemoryPoolManager"))

            def allocate():
                r.tracecall("allocate", r.rr(3), r.rr(4))
                return manager if r.rr(3) == 4 else factory

            r.wr(sym("_12EAGLInternal.EAGLMalloc"), r.callback(0x80001000, allocate))
            r.at("InitAux__Q28EAGLAnim17MemoryPoolManagerUi",
                 lambda: r.tracecall("pool", r.rr(3), r.rr(4)))
            r.at("AddType__Q24EAGL15ConstructorPoolPCcPFPvPQ24EAGL13DynamicLoaderPCc_vPFPv_v",
                 lambda: r.tracecall("register", r.text(r.rr(4)), r.rr(5), r.rr(6)))
            r.call("InitInternal__Q28EAGLAnim11InitializerUib", 8192, 1)
            return (r.trace, r.rd(sym(prefix + "gMemoryManager")),
                    r.rd(sym(prefix + "gDefaultMemoryManager")),
                    r.rd(sym("_Q28EAGLAnim13FnAnimFactory.mpFactory")))

        for override in (0, 0x10013000):
            trace, current, default, factory = self.check("eagl_anim_initializer", initialize, override)
            self.assertEqual((current, default, factory), (override or 0x10010000, 0x10010000, 0x10011000))
            self.assertEqual(trace[1], ("pool", current, 8192))
            self.assertEqual(trace[-1][0:2], ("register", "AnimationBank"))

    def test_profile_frame_and_history_wrap(self):
        def frame(r, first, samples):
            name = "ProcessProfile__Q24EAGL8Profiler"
            region = "_Q24EAGL14ProfilerRegion."
            prof = "_Q24EAGL8Profiler."
            a, b = 0x10010000, 0x10012000
            r.wr(sym(region + "gFirstRegion"), a)
            r.wr(sym(region + "gBufferHead"), 31)
            r.wr(sym(prof + "gStartFrameCycleCount"), 160)
            r.wr(sym(prof + "gDrawProfile"), 1)
            r.wr(sym("first.1368"), first)
            r.wr(a + 272, 17)
            r.wr(b + 272, 24)
            r.wr(a + 292, b)
            r.at("__Q24EAGL8ProfilerRQ24EAGL14ProfilerRegion", lambda: r.tracecall("enter", r.rr(4)))
            r.at("_._Q24EAGL8Profiler", lambda: r.tracecall("leave"))
            r.at("DrawRegions__Q24EAGL14ProfilerRegion", lambda: r.tracecall("draw"))
            r.at("ProcessRegion__Q24EAGL14ProfilerRegionUi",
                 lambda: r.tracecall("sample", r.rr(3), r.rr(4)))
            replay_clock(r, name, [(0x14, 0), (0x28, 11)], samples)
            r.call(name)
            return (r.trace, r.rd(sym(region + "gBufferHead")), r.rd(sym("first.1368")),
                    r.rd(a + 272), r.rd(b + 272), r.rd(sym(prof + "gStartFrameCycleCount")))

        for first in (True, False):
            samples = []
            trace, head, flag, a, b, _ = self.check("eagl_profiler_process", frame, first, samples)
            self.assertFalse(samples)
            self.assertEqual((flag, a, b), (0, 0, 0))
            self.assertEqual(head, 31 if first else 0)
            self.assertEqual(("draw",) in trace, not first)

    def test_static_initializers(self):
        def startup(r, unit, mode, priority, samples):
            name = "__static_initialization_and_destruction_0"
            manifest = ROOT / "config/GR8E69" / (unit + ".json")
            if not manifest.exists():
                manifest = manifest.parent / "comparisons" / manifest.name
            address = int(json.loads(manifest.read_text())["functions"][0]["address"], 16)
            # The local symbol name is repeated in many files.
            if not r.candidate_ranges:
                r.entries[name] = {"address": address}
            if unit == "ea_filesys_options_startup":
                r.rw(13, sym("_SDA_BASE_"))
                r.wr(sym("ReadFileThreadStack"), 0x10024000)
                r.wr(sym("ReadFileThreadStackSize"), 0x1400)
                r.wr(sym("gFileSysOpts"), 1, 2, 3, 4, 5)
                r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
                r.call(name, mode, priority)
                return words(r, sym("gFileSysOpts"), 5)

            prof = "_Q24EAGL8Profiler."
            a, b = sym(prof + "gProfiler"), sym(prof + "gUnprofiled")
            root, parent = sym(prof + "gRoot"), 0x10042000
            r.wr(sym(prof + "gCurrentProfile"), parent)
            r.wr(parent, b, 0, root, 0, 0)
            r.wr(root, b, parent, 0, 100, 1)
            for key in ("AddRegionToList", "RemoveRegionFromList"):
                r.at(key + "__Q24EAGL14ProfilerRegion", lambda k=key: r.tracecall(k, r.rr(3)))
            for key in ("OpenProfileSection", "CloseProfileSection"):
                r.at(key + "__Q24EAGL8Profiler", lambda k=key: r.tracecall(k, r.rr(3)))
            replay_clock(r, name, [(0x190, 9), (0x1cc, 0)], samples)
            r.call(name, mode, priority)
            return r.trace, words(r, a, 74), words(r, b, 74), words(r, root, 5), words(r, parent, 5)

        for mode, priority in ((1, 65535), (0, 65535), (1, 7)):
            unit = "ea_filesys_options_startup"
            options = self.check(unit, startup, unit, mode, priority, [])
            self.assertEqual(options, (20, 0, 0, 0x10024000, 0x1400)
                             if mode and priority == 65535 else (1, 2, 3, 4, 5))
            samples = []
            unit = "eagl_profiler_startup"
            trace, a, b, root, parent = self.check(unit, startup, unit, mode, priority, samples)
            self.assertFalse(samples)
            if priority != 65535:
                self.assertFalse(trace)
            elif mode:
                self.assertEqual((a[67], b[67]), (0x00aaaaff, 0xffff50ff))
                self.assertEqual((a[71], b[71]), (32, 32))
                self.assertEqual(len(trace), 4)
            else:
                self.assertEqual((root[4], parent[4]), (0, 1))
                self.assertEqual(len(trace), 2)

    def test_default_memory_callbacks_and_startup_entries(self):
        def callbacks(r):
            def alloc():
                r.tracecall("malloc", r.text(r.rr(3)), r.rr(4), r.rr(5))
                return 0x10028000

            r.at("MEM_allocz", alloc)
            r.at("MEM_free", lambda: r.tracecall("free", r.rr(3)))
            r.cstring(0x10011000, "draw")
            allocated = r.call("DefaultMalloc__12EAGLInternalUiPCc", 128, 0x10011000)
            r.call("DefaultFree__12EAGLInternalPvUi", allocated, 128)
            return r.trace

        self.assertEqual(self.check("eagl_default_allocations", callbacks),
                         (("malloc", "draw", 128, 0), ("free", 0x10028000)))

        def enter(r, name, address, ctor):
            r.callback(address, lambda: r.tracecall("initialize", r.rr(3), r.rr(4)))
            r.call(name)
            return r.rd(ctor), r.trace

        for unit, suffix, address, ctor in (
            ("ea_filesys_options_entry", "FILESYS_getopts", 0x8020884c, 0x80295bb4),
            ("eagl_profiler_entry", "_Q24EAGL14ProfilerRegion.gBufferHead", 0x801e4d60, 0x80295ba0),
        ):
            name = "_GLOBAL_.I." + suffix
            entry, trace = self.check(unit, enter, name, address, ctor)
            self.assertEqual(entry, sym(name))
            self.assertEqual(trace, (("initialize", 1, 65535),))
