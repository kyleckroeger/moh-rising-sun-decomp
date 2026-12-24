"""Isolated PowerPC checks for queue cleanup and EAGL device setup.

Observe the operands of the quantization writes in both images and skip
their hardware effects. The original draw-token path also has a debugger
breakpoint which the comparison currently omits.
"""
import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import ROOT, Run

OBJ = 0x10010000
METHOD = 0x10020000
QUEUE = "_._Q24_STLt5queue2ZP9ThreadJobZQ24_STLt5deque2ZP9ThreadJobZQ24_STLt9allocator1ZP9ThreadJob"
BASE = "_._Q24_STLt11_Deque_base2ZP9ThreadJobZQ24_STLt9allocator1ZP9ThreadJob"
INIT = "Init__Q24EAGL6Device"
SEND = "SendDebugToken__Q24EAGL22RenderContextExtension"
STATE = "_Q212EAGLInternal20RenderContextPrivate."


def sym(name):
    return ppc.symbols[name]["address"]


class DeviceRun(Run):
    def __init__(self, candidate=None):
        self.hardware = []
        self.original = candidate is None
        super().__init__(candidate)

    def hook(self, u, a, size, data):
        if 0x801DB09C <= a <= 0x801DB0C8:
            word = self.rd(a)
            if word & 0xfc0007ff == 0x7c0003a6:  # mtspr
                spr = ((word >> 16) & 31) | (((word >> 11) & 31) << 5)
                self.hardware.append((spr, self.rr((word >> 21) & 31)))
                u.reg_write(ppc.R.UC_PPC_REG_PC, a + 4)
                return
        if self.original and a == 0x801DC998:
            self.hardware.append(("breakpoint", self.rd(a)))
            u.reg_write(ppc.R.UC_PPC_REG_PC, a + 4)
            return
        super().hook(u, a, size, data)


def queue(r, mode):
    r.wr(OBJ, *range(12))
    r.at(BASE, lambda: r.tracecall("deque", r.rr(3), r.rr(4)))
    r.at("__builtin_delete", lambda: r.tracecall("delete", r.rr(3)))
    r.call(QUEUE, OBJ, mode)
    return r.trace


def startup(r):
    control = sym("_Q24EAGL15DeviceExtension.sVerbosityControl")
    r.wr(control, 0, 0, 0)
    entry = "_GLOBAL_.I._Q212EAGLInternal13DevicePrivate.gpCurrentDevice"
    r.call(entry)
    return r.rd(0x80295B74), tuple(r.rd(control + off) for off in (0, 4, 8))


def device(r, count):
    current = sym("_Q212EAGLInternal13DevicePrivate.gpCurrentDevice")
    r.wr(current, 0)
    r.wr(sym("_12EAGLInternal.gpRenderMethodList"), METHOD if count else 0)
    for i in range(count):
        method = METHOD + i * 64
        r.wr(method + 12, method + 24, method + 64 if i + 1 < count else 0)
        r.u.mem_write(method + 24, ("method%d" % i).encode() + b"\0")

    def add():
        r.tracecall("type", r.rr(3), r.text(r.rr(4)), r.rr(5), r.rr(6), r.rd(current))

    def register():
        r.tracecall("method", r.text(r.rr(3)), r.rr(4))

    r.at("SymbolInit__4EAGLv", lambda: r.tracecall("init", r.rd(OBJ + 16), r.rd(current)))
    r.at("AddType__Q24EAGL15ConstructorPoolPCcPFPvPQ24EAGL13DynamicLoaderPCc_vPFPv_v", add)
    r.at("AddType__Q24EAGL27RuntimeAllocConstructorPoolPCcPFPCcPQ24EAGL13DynamicLoaderRiRbPCc_PvPFPvi_v", add)
    r.at("RegisterVar__Q24EAGL13DynamicLoaderPCcPv", register)
    return r.call(INIT, OBJ), r.trace


def token(r, start, target, countdown, replacement):
    current = sym(STATE + "gCurrentToken")
    remaining = sym(STATE + "gBreakTokenCount")
    r.u.mem_write(current, struct.pack(">H", start))
    r.u.mem_write(sym(STATE + "gBreakToken"), struct.pack(">H", target))
    r.wr(remaining, countdown)

    def sync():
        r.tracecall("sync", r.rr(3))
        if replacement is not None:
            r.u.mem_write(current, struct.pack(">H", replacement))

    r.at("GXSetDrawSync", sync)
    r.at("PrintMessage__4EAGLiPCce", lambda: r.tracecall("message", r.rr(3), r.text(r.rr(4))))
    r.call(SEND)
    return r.trace, r.rd(remaining)


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class DeviceAndQueue(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def check(self, unit, action, *args):
        if (ROOT / "config/GR8E69" / (unit + ".json")).exists():
            path = ROOT / "build/reconstruction/units" / unit
        else:
            path = ppc.built_unit(unit)
        if not (path / "compiled.elf").exists():
            self.skipTest("requires local build of " + unit)
        original, native = DeviceRun(), DeviceRun(path)
        expected = action(original, *args)
        self.assertEqual(action(native, *args), expected)
        if unit == "eagl_device_init":
            self.assertEqual(native.hardware, original.hardware)
        return expected, original.hardware

    def test_queue_destructor_modes(self):
        for mode in (0, 1, 2, 3):
            calls, hardware = self.check("thread_job_queue_dtor", queue, mode)
            self.assertEqual(hardware, [])
            expected = [("deque", OBJ, 2)]
            if mode & 1:
                expected.append(("delete", OBJ))
            self.assertEqual(calls, expected)

    def test_device_constructor_table(self):
        # Exercise the wrapper and the device unit independently.
        for unit in ("startup_deviceEntry", "eagl_device_init"):
            values, hardware = self.check(unit, startup)
            self.assertEqual(values, (0x801DB208, (3, 3, 1)))
            self.assertEqual(hardware, [])

    def test_device_pool_and_render_method_order(self):
        for n in (0, 3):
            (result, calls), hardware = self.check("eagl_device_init", device, n)
            self.assertEqual(hardware, [(914 + i, (4 + i) * 0x10001) for i in range(4)])
            self.assertEqual(result, 1)
            self.assertEqual(calls[0], ("init", 1, 0))
            self.assertEqual([entry[2] for entry in calls[1:5]],
                             ["EAGL::TAR", "Model", "EAGL::GeoPrimState", "EAGL::TAR"])
            for entry in calls[1:5]:
                self.assertEqual(entry[-1], OBJ)
            self.assertEqual(calls[5:], [("method", "method%d" % i, METHOD + 64 * i) for i in range(n)])

    def test_debug_token_wrap_count_and_break(self):
        cases = (
            (0xDFFE, 0x8001, 1, None, 0xDFFF, 1),
            (0xDFFF, 0x8001, 2, None, 0x8001, 1),
            (0xDFFF, 0x8001, 1, None, 0x8001, 0),
            (0x8000, 0x9012, 0, 0x9012, 0x8001, -1),
        )
        for start, target, count, changed, expected, remaining in cases:
            (calls, after), hardware = self.check(
                "eagl_rendercontext_debug_token", token, start, target, count, changed
            )
            self.assertEqual(calls[0], ("sync", expected))
            self.assertEqual(after, remaining & 0xFFFFFFFF)
            self.assertEqual(hardware, [("breakpoint", 1)] if remaining <= 0 else [])
            if remaining <= 0:
                self.assertEqual(calls[1][0:2], ("message", 0))
                self.assertIn("token breakpoint", calls[1][2])
