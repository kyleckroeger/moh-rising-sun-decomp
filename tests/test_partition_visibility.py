"""PowerPC comparisons for GR8E69 partition traversal and the compartment draw callback."""
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import private
from test_sound_controls import Run, addr, memory, native, trace

(OBJ, ROOT, LEAF, TABLE, GROUP, MODELS, MODEL, SHAPES, PLANES, LIGHTS,
 LIGHT, VTABLE, OUTPUT) = [0x10100000 + i * 0x10000 for i in range(13)]


def partition(r, visible):
    def node(ptr, kind, child):
        r.wr(ptr + 4, kind, 0x820 if visible else 0x20)
        r.wf(ptr + 12, 2, 3, 4, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0)
        r.wr(ptr + 72, child)

    node(ROOT, 0, LEAF)
    node(LEAF, 1, TABLE)
    r.wr(TABLE, 2, GROUP, 0)
    r.wr(GROUP, 2, 0, 0, 2, OUTPUT, OUTPUT + 16, 1, 0, 0, 0, OUTPUT + 20)
    r.wr(OBJ + 188, MODELS, MODELS + 8)
    r.wr(MODELS, MODEL, 0)
    r.wr(MODEL + 156, 2)
    r.wr(MODEL + 196, SHAPES)
    r.wr(SHAPES + 4, 0x11000000 | visible, 0x22000000 | visible)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class PartitionVisibility(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, action, *args):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        actual = action(Run(path), *args)
        self.assertEqual(actual, action(Run(), *args))
        return actual

    def test_shared_compartment(self):
        def load(r, ready):
            flag = private('compartment.cpp', 'bReady.4954')
            screen = private('compartment.cpp', 'g_pScreen')
            r.wr(flag, ready)
            r.wr(screen, 0)
            r.at('RegisterVar__Q24EAGL13DynamicLoaderPCcPv',
                 lambda: r.tracecall(r.text(r.rr(3)), r.rr(4)))
            r.call('InitClass__12CCompartmentP7CScreen', OBJ)
            return r.rd(screen), r.rd(flag), r.trace

        def release(r):
            trace(r, 'DeInit__12CCompartment', 1)
            result = r.call('GetShared__12CCompartment')
            r.call('UnLoadShared__12CCompartment')
            return result, r.trace

        lights = addr('_11CLightCache.ms_CompartmentLights')
        self.assertEqual(self.check('compartment_class', load, 0), (OBJ, 0, [('Compartment::Lights', lights)]))
        self.assertEqual(self.check('compartment_class', load, 1), (0, 1, []))
        shared = addr('g_GlobalCpt')
        self.assertEqual(self.check('compartment_shared_release', release),
                         (shared, [('DeInit__12CCompartment', shared)]))

    def test_clamped_light_entries(self):
        def clamp(r, value):
            r.wf(LIGHT, value)
            r.call('Clamp0to255__FRCf', LIGHT)
            return r.fr(1)

        def append(r, count):
            block = '__Q211CLightCache11CLightBlock'
            r.u.mem_write(LIGHTS, b'\xa5' * 528)
            if count:
                r.wr(LIGHTS + 512, count)
            else:
                r.call('Reset' + block, LIGHTS)
            before = memory(r, LIGHTS, 528)
            r.wf(LIGHT, -7, 32.25, 300, 42)
            r.wf(LIGHT + 16, 2, -4, 6, 8)
            r.fw(1, 14.5)
            r.call('AddLight' + block + 'RC10CNormColorRC8CVector3f', LIGHTS, LIGHT, LIGHT + 16)
            size = r.call('GetNumLights' + block, LIGHTS)
            added = r.rf(LIGHTS + count * 32, 8) if count < 16 else None
            return size, before, memory(r, LIGHTS, 528), added

        for x in (-1, 0, 7.5, 255, 256):
            self.assertEqual(self.check('compartment_clamp_color', clamp, x), min(255, max(x, 0)))
        for count in (0, 15, 16):
            size, before, after, entry = self.check('compartment_light_block', append, count)
            self.assertEqual(size, min(16, count + 1))
            if count == 16:
                self.assertEqual(before, after)
            else:
                self.assertEqual(entry, (0, 32.25, 255, 14.5, 2, -4, 6, 1))
                self.assertEqual(after[:count * 32], before[:count * 32])
                self.assertEqual(after[(count + 1) * 32:512], before[(count + 1) * 32:512])
                self.assertEqual(after[516:], before[516:])

    def test_recursive_hide_preserves_other_bits(self):
        def hide(r, visible):
            partition(r, visible)
            r.call('HideNodes__12CCompartmentP13PartitionNode', OBJ, ROOT)
            return r.rd(ROOT + 8), r.rd(LEAF + 8), r.rd(SHAPES + 4), r.rd(SHAPES + 8)

        for v in (0, 1):
            state = self.check('compartment_hide', hide, v)
            self.assertEqual(state, (0x20, 0x20, 0x11000000, 0x22000000))

    def test_plane_mask_rejection_and_active_lights(self):
        def cull(r, visible, distance, mask):
            partition(r, visible)
            r.wr(addr('g_pFrustum'), PLANES if distance is not None else 0)
            r.wf(PLANES + 9 * 32, 1, 0, 0, 1, distance or 0)
            r.wr(addr('_12CCompartment.ms_pLights'), LIGHTS)
            r.wr(LIGHTS, LIGHTS + 16, 0, 6)
            for i in range(6):
                ptr = LIGHT + i * 256
                r.wr(LIGHTS + 16 + i * 8, ptr, i + 11)
                r.wr(ptr, VTABLE)
                r.wf(ptr + 220, 1)

            def position():
                i = (r.rr(3) - LIGHT) // 256
                r.tracecall('position', i)
                r.wf(r.rr(4), 10 if i == 1 else 3, 0, 0)

            def index():
                r.wr(r.rr(3) + r.rr(4) * 4, r.rr(5))
                r.tracecall('index', r.rr(4), r.rr(5))

            r.slot(VTABLE, 168, position)
            r.at('SetLightIndex__19CActiveLightIndicesii', index)
            trace(r, 'HideNodes__12CCompartmentP13PartitionNode', 2)
            r.call('CullTreeNodes__12CCompartmentP13PartitionNodeUiUi', OBJ, ROOT, 1 << 9, mask)
            return (r.trace, r.rd(ROOT + 8), r.rd(LEAF + 8), r.rd(SHAPES + 4), r.rd(SHAPES + 8),
                    tuple(r.rd(OUTPUT + i * 4) for i in range(6)))

        for visible, distance, mask in [(1, None, 0), (1, -4, 0), (0, -4, 1), (0, 4, 0),
                                        (0, 1, 2), (0, 0, 1), (1, 0, 0x3f)]:
            with self.subTest(visible=visible, distance=distance, mask=mask):
                calls, root, leaf, first, second, out = self.check('compartment_cull', cull, visible, distance, mask)
                if distance is None or distance < -2:
                    self.assertEqual(len(calls), visible)
                    if visible:
                        self.assertEqual(calls[0][1:], (OBJ, ROOT))
                else:
                    self.assertEqual((root, leaf, first, second), (0x820, 0x820, 0x11000001, 0x22000001))
                    if mask & ~2:
                        expected = (11, 13, 14, 15) if mask == 0x3f else (11,) + (0xffffffff,) * 3
                        self.assertEqual(out, expected + (4 << 16, 3 << 16))
                    else:
                        self.assertEqual(out, (0, 0, 0, 0, 3 << 16, 3 << 16))

    def test_instance_variables_and_color(self):
        def draw(r, count):
            def lookup(which, variable):
                r.tracecall(which, r.rr(4), r.text(r.rr(5)))
                r.wr(r.rr(3), variable)

            def writable():
                index = (r.rr(3) - GROUP) // 16
                r.tracecall('writable', index)
                return int(index != 1)

            r.wr(OBJ + 192, PLANES)
            r.wr(TABLE, 0, MODEL, 0, LEAF)
            r.wr(LEAF + 64, 0x01020304, 0x007FFEFF)
            r.u.mem_write(OUTPUT, b'\xa5' * 12)
            for i in range(count):
                r.wr(GROUP + i * 16 + 12, OUTPUT + i * 4)
            suffix = '__CQ34EAGL5Model13VariableTablePCc'
            r.at('find_first' + suffix, lambda: lookup('first', GROUP))
            r.at('find_end' + suffix, lambda: lookup('end', GROUP + count * 16))
            r.at('IsModifiable__CQ34EAGL5Model8Variable', writable)
            r.at('SetScale__19GlobalColorModifierRC6CColor', lambda: r.tracecall('scale', r.rd(r.rr(3))))
            r.at('SetOffset__19GlobalColorModifierRC10CNormColor',
                 lambda: r.tracecall('offset', *r.rf(r.rr(3), 4)))
            trace(r, 'Draw__Q24EAGL5ModelRC7MATRIX4', 2)
            trace(r, 'SetDefaults__19GlobalColorModifierv')
            r.call('DrawInstance__12CCompartmentR12CDrawContextPPv', OBJ, TABLE)
            return r.trace, tuple(r.rd(OUTPUT + 4 * i) for i in range(3))

        for count in (0, 3):
            calls, values = self.check('compartment_draw_instance', draw, count)
            key = 'ComputationIndex::ComputationIndex'
            self.assertEqual(calls[:2], [('first', MODEL, key), ('end', MODEL, key)])
            self.assertEqual(calls[2:-4], [('writable', i) for i in range(count)])
            self.assertEqual(calls[-4], ('scale', 0x01020304))
            self.assertEqual(calls[-3][0], 'offset')
            for channel, value in zip((0, 127, 254, 255), calls[-3][1:]):
                self.assertAlmostEqual(value, channel / 127 - 1, places=6)
            self.assertEqual(calls[-2:], [('Draw__Q24EAGL5ModelRC7MATRIX4', MODEL, PLANES),
                                          ('SetDefaults__19GlobalColorModifierv',)])
            written = 0x0003A5A5 if count else 0xA5A5A5A5
            self.assertEqual(values, (written, 0xA5A5A5A5, written))

    def test_draw_uses_first_matching_slot_and_copies_active_entries(self):
        def draw(r, index, count):
            source = addr('_11CLightCache.ms_slots')
            target = addr('_11CLightCache.ms_CompartmentLights')
            r.u.mem_write(target, bytes(96))
            for i in range(4):
                slot = source + i * 544
                r.wr(slot + 528, min(i, 2))
                r.wf(slot, *range(i, i + 16))
            r.wr(TABLE, index, MODEL)
            trace(r, 'GetNumLights__Q211CLightCache11CLightBlock', 1, count)
            trace(r, 'Draw__Q24EAGL5ModelRC7MATRIX4', 2)
            r.call('DrawCompartment__12CCompartmentR12CDrawContextPPv', OBJ, TABLE)
            return r.trace, r.rf(target, 24)

        for index, count in [(9, 2), (1, 0), (2, 1), (2, 2)]:
            calls, copied = self.check('compartment_draw_callback', draw, index, count)
            self.assertEqual(calls[-1][1:], (MODEL, MODEL + 12))
            n = count * 8 if index != 9 else 0
            self.assertEqual(copied, tuple(range(index, index + n)) + (0,) * (24 - n))
