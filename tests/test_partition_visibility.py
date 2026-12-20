"""PowerPC comparisons for GR8E69 partition traversal and the compartment draw callback."""
import unittest

import test_explosion_grenade as ppc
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
