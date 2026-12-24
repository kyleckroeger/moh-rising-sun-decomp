"""Isolated GR8E69 and native PowerPC tests. External game services are stubbed."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, VT, DATA, TREE, A, B, POINT, PROP, NODE = [
    0x10100000 + 0x1000 * i for i in range(9)
]
ENTER = 'TriggerEnterMessages__FP10BSGO_BasicUsb'
LEAVE = 'TriggerLeaveMessages__FP10BSGO_BasicUsb'
ACTIVATE = 'TriggerActivateMessageList__FP10BSGO_BasicUsb'
CHANGES = 'TriggerEnterAndLeaveMessages__FP10BSGO_Basicb'
CHECK = 'CheckLeafsTriggers__FPC12_PropBSPLeafRC8CVector3P14_ProximityDatabN23'
LEGACY = 'IsPointInTrigger__FRC8CVector3PC15MOH_core_Struct'
FLEX = 'IsPointInFlexTrigger__FRC8CVector3P8FlexProp'


def leaf(r, base, ids):
    r.wr(base, len(ids))
    r.wr(base + 32, base + 64)
    r.u.mem_write(base + 64, struct.pack('>' + 'H' * len(ids), *ids))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class Proximity(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        expected = case(Run())
        self.assertEqual(case(Run(path)), expected)
        return expected

    def test_tree_relocation(self):
        def run(r):
            r.wr(TREE, 0, 0x40, 0x100, 0x01010000)
            for offset in (0x40, 0x100):
                r.wr(TREE + offset, 2, 1, 0x00010000)
                r.wr(TREE + offset + 28, 144, 160, 0, 192, 0)
            r.call('PatchUpPropBSPTreeNode__FPcP12_PropBSPNode', TREE, TREE)
            return [r.rd(TREE + i) - TREE for i in (4, 8, 92, 96, 100, 104, 108, 288, 300)]

        self.assertEqual(self.check('bpd_patch_tree', run),
                         [64, 256, 144, 160, 100, 192, 108, 160, 300])

    def test_recursive_tree_relocation(self):
        def run(r):
            r.wr(TREE, 0, 0x40, 0x80, 0)
            for node, left in ((0x40, 0x100), (0x80, 0x180)):
                r.wr(TREE + node, 0, left, left + 64, 0x01010000)
            for offset in (0x100, 0x140, 0x180, 0x1c0):
                r.wr(TREE + offset, 1)
                r.wr(TREE + offset + 32, offset + 48)
            r.call('PatchUpPropBSPTreeNode__FPcP12_PropBSPNode', TREE, TREE)
            for node, left, right in ((0, 0x40, 0x80), (0x40, 0x100, 0x140), (0x80, 0x180, 0x1c0)):
                self.assertEqual(r.rd(TREE + node + 4), TREE + left)
                self.assertEqual(r.rd(TREE + node + 8), TREE + right)
            for offset in (0x100, 0x140, 0x180, 0x1c0):
                self.assertEqual(r.rd(TREE + offset + 32), TREE + offset + 48)
            return memory(r, TREE, 0x200)

        self.check('bpd_patch_tree', run)

    def test_leaf_relocation(self):
        def run(r):
            results = []
            # The pointer at +44 tests itself. The other four test counts.
            for mask in range(32):
                r.u.mem_write(A - 4, b'\xa5' * 56)
                r.wr(A, 0x10000 if mask & 2 else 0,
                     (0x10000 if mask & 4 else 0) | (1 if mask & 8 else 0),
                     0x10000 if mask & 1 else 0)
                offsets = (0x120, 0x160, 0x180, 0x1c0, 0x200 if mask & 16 else 0)
                r.wr(A + 28, *offsets)
                expected = bytearray(memory(r, A - 4, 56))
                for i, offset in enumerate(offsets):
                    slot = 28 + 4 * i
                    value = TREE + offset if mask & (1 << i) else A + slot
                    struct.pack_into('>I', expected, slot + 4, value)
                r.call('PatchUpPropBSPTreeLeaf__FPcP12_PropBSPLeaf', TREE, A)
                actual = memory(r, A - 4, 56)
                self.assertEqual(actual, expected, f'presence mask {mask:#x}')
                results.append(actual)
            return results

        self.check('bpd_patch_tree', run)

    def test_tree_axis_and_ties(self):
        def run(r):
            r.wr(addr('g_pPBSPHead'), TREE)
            r.wf(TREE, 5)
            r.wr(TREE + 4, TREE + 32, B, 0x00010000)
            r.wf(TREE + 32, -1)
            r.wr(TREE + 36, A, A + 128, 0x01010000)
            trace(r, CHECK, 6, 7)
            for x, y in ((-1, 5), (0, 4), (-2, 4), (-1, 6)):
                r.wf(POINT, x, y, 0)
                self.assertEqual(r.call('CheckFullTree__FR8CVector3P14_ProximityDatabN22',
                                        POINT, DATA, 1, 0, 1), 7)
            return r.trace

        calls = self.check('trigger_proximity_walk', run)
        self.assertEqual([call[1] for call in calls], [A, A + 128, A, B])

    def test_leaf_filtering_and_history(self):
        def run(r):
            leaf(r, A, [1, 0x4003, 0x8002, 2])
            r.wr(addr('g_pNumTriggers'), 4)
            r.wr(addr('g_pLightVolumes'), NODE)
            r.wr(addr('g_pTriggerObjects') + 12 + 8, PROP)
            r.wr(addr('g_pTriggerObjects') + 24 + 8, PROP + 256)
            r.wr(PROP + 12, 1)
            r.wr(PROP + 0x60, PROP + 128)
            r.at('GetNumProperties__16FlexPropDatabase', lambda: 1)
            r.at('GetPropertyByIndex__16FlexPropDatabaseiR8FlexProp',
                 lambda: r.tracecall('index', r.rr(3)))
            trace(r, 'IsPointInLightVolume__FRC8CVector3PC14BPDLightVolume', 2, 1)
            trace(r, LEGACY, 2, 1)
            trace(r, FLEX, 1, 1)
            results = []
            r.wr(DATA, 0, 15, 0, B)
            for other, skip, lights in ((1, 0, 0), (0, 1, 0), (0, 0, 1)):
                count = r.call(CHECK, A, POINT, DATA, other, skip, lights)
                results.append((count, *[r.rd(DATA + j) for j in (0, 4, 8, 12)]))
            return results, r.trace

        states, calls = self.check('trigger_proximity_walk', run)
        self.assertEqual(states, [(4, 15, 7, B, A), (4, 7, 12, A, A), (4, 12, 4, A, A)])
        self.assertIn(('index', 0), calls)
        self.assertIn(('IsPointInLightVolume__FRC8CVector3PC14BPDLightVolume', POINT, NODE + 96), calls)

    def test_diff_order_and_active_list(self):
        def run(r):
            r.wr(OBJ, VT)
            r.slot(VT, 48, lambda: DATA)
            leaf(r, A, [2, 3, 5, 7, 8])
            leaf(r, B, [1, 3, 4, 5, 9])
            for name in (ENTER, LEAVE, ACTIVATE):
                trace(r, name, 3)
            for old, prior, current in ((0, 0, 5), (A, 5, 6), (B, 27, 29)):
                r.wr(DATA, prior, current, old, A)
                r.call(CHANGES, OBJ, 1)
            r.call('TriggerActivateMessages__FP10BSGO_Basicb', OBJ, 1)
            return r.trace

        calls = self.check('trigger_proximity_messages', run)
        self.assertEqual([(name, tag) for name, _, tag, _ in calls], [
            (ENTER, 2), (ENTER, 5), (ENTER, 3), (LEAVE, 2),
            (LEAVE, 1), (ENTER, 2), (LEAVE, 3), (ENTER, 7), (ENTER, 8), (LEAVE, 9),
            (ACTIVATE, 2), (ACTIVATE, 5), (ACTIVATE, 7), (ACTIVATE, 8),
        ])

    def test_legacy_lists(self):
        def run(r):
            r.wr(OBJ, VT, 0, DATA)
            r.wr(addr('g_pTriggerObjects') + 16, A, PROP)
            r.wr(PROP + 12, 5)
            for i in range(6):
                r.wr(PROP + 0x58 + 4 * i, B + 12 * i)
                r.wr(B + 12 * i, 2, 0x10000 + i, 0xABCD)
            send = 'BSSendMessage__FUsP8BSObjectP13TriggerObjectT1Pv'
            trace(r, send, 5)
            for action in ('Enter', 'Exit'):
                trace(r, 'TriggerSpecialCase' + action + '__FP10BSGO_BasicUsb', 3)
            for other in (0, 1):
                for name in (ENTER, LEAVE, ACTIVATE):
                    r.call(name, OBJ, 1, other)
            return [call[1:] for call in r.trace if call[0] == send]

        calls = self.check('trigger_proximity_messages', run)
        self.assertEqual([call[0] for call in calls],
                         [n for i in (0, 1, 4, 2, 3, 5) for n in (i, 0xABCD)])
        self.assertTrue(all(call[1:] == (A, addr('g_pTriggerObjects') + 12, DATA, 0)
                            for call in calls))

    def test_climbing(self):
        def run(r):
            r.wr(OBJ, VT)
            r.slot(VT, 40, lambda: NODE)
            r.wr(addr('g_pTriggerObjects') + 8, PROP)
            trace(r, 'SetClimbingState__13CPlayerObjectb', 2)
            for kind, crc in ((5, 0), (0, 0x2070A66D), (5, 0x2070A66D)):
                r.wr(PROP + 12, kind)
                r.wr(PROP + 72, crc)
                for action in ('Enter', 'Exit'):
                    r.call('TriggerSpecialCase' + action + '__FP10BSGO_BasicUsb', OBJ, 0, 0)
            return r.trace

        calls = self.check('trigger_proximity_climbing', run)
        self.assertEqual([call[1:] for call in calls], [(NODE, 1), (NODE, 0)])

    def test_volume_edges(self):
        def run(r):
            names = ['VolumeType', 'Radius', 'CylinderBottom', 'CylinderTop', 'BoxX', 'BoxY', 'BoxZ']
            r.at('GetStringCRC__FPCc', lambda: names.index(r.text(r.rr(3))) + 1)
            r.at('GetFieldOffset__C8FlexPropi', lambda: r.rr(4) * 4)
            r.at('GetData__C8FlexPropi', lambda: r.rr(3) + r.rr(4))
            r.at('GetPosition__C8FlexPropR8CVector3', lambda: r.wf(r.rr(4), 1, 2, 3))
            r.at('InitClass__7CMatrix', lambda: None)

            def matrix():
                r.wf(r.rr(4), 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 2, 3, 1)

            r.at('GetMatrix__C8FlexPropR7CMatrix', matrix)
            r.at('GetMatrix__C11CQuaternionR7CMatrix', matrix)
            r.at('SetPos__7CMatrixRC8CVector3', lambda: r.wf(r.rr(3) + 48, *r.rf(r.rr(4))))
            r.wf(PROP + 16, 1, 2, 3)
            r.wf(DATA + 8, 2, -1, 3, -2, -1, 3)
            results = []
            for kind, points in [
                (0, [(1, 2, 5), (1, 2, 5.1)]),
                (1, [(3, 2, 2), (3, 2, 6), (1, 2, 1.9), (1, 2, 6.1), (3.1, 2, 3)]),
                (2, [(3, 3, 6), (-1, 1, 0), (3, 3.1, 3), (3, 3, 6.1)]),
                (3, [(1, 2, 3)]),
            ]:
                r.u.mem_write(PROP + 44, struct.pack('>hhhh', kind, -32 if kind == 2 else 32, 48, -16))
                r.wr(DATA + 4, kind)
                for point in points:
                    r.wf(POINT, *point)
                    results.append((r.call(LEGACY, POINT, PROP), r.call(FLEX, POINT, DATA)))
            return results

        expected = [1, 0, 1, 1, 0, 0, 0, 1, 1, 0, 0, 0]
        self.assertEqual(self.check('trigger_proximity_volumes', run), list(zip(expected, expected)))

    def test_nearest_machine_gun(self):
        def run(r):
            first = addr('g_pTriggerObjects')
            table = addr('g_pMGTriggerObject')
            r.wr(addr('g_pNumTriggers'), 4)
            r.wr(first, 0x10000000)
            r.wr(first + 12, 0x10000000)
            r.wr(table, 0, 0, 123, 0, 0, 456)
            r.at('GetNativeBindingType__C13TriggerObject', lambda: int(r.rr(3) >= first + 24))
            r.at('GetChildType__C13TriggerObject', lambda: 1)
            r.at('GetStringCRC__FPCc', lambda: int(r.text(r.rr(3)) == 'MG30Cal'))
            r.at('GetPosition__C13TriggerObjectR8CVector3',
                 lambda: r.wf(r.rr(4), [0, 30, 3, 2][(r.rr(3) - first) // 12], 0, 0))
            r.at('DebugMsg__FPCce', lambda: r.tracecall('warning', r.text(r.rr(3))))
            r.call('FindAllMGPointsInBPDFile__Fv')
            return memory(r, table, 24), r.trace

        data, warnings = self.check('trigger_find_machine_guns', run)
        first = addr('g_pTriggerObjects')
        self.assertEqual(data, struct.pack('>6I', first, first + 36, 123, 0, 0, 456))
        self.assertEqual(len(warnings), 5)

    def test_status_player_checks_and_count_reload(self):
        def run(r):
            count = addr('g_scene') + 92
            r.wr(count, initial)
            r.wr(OBJ + 0xd4c, 0xffbfffff)
            r.wr(DATA + 0xd4c, 0x00400000)
            r.wr(A + 0xd4c, 0x00400000)

            def get_player():
                index = r.rr(4)
                r.tracecall('player', index)
                return (0, OBJ, DATA, A)[index]

            def update():
                r.tracecall('update', r.rr(3), r.rr(4), r.rr(5), r.rr(6))
                if shrink:
                    r.wr(count, 3)

            r.at('GetPlayer__C6CScenei', get_player)
            r.at('UpdateProximityTriggerState__FP10BSGO_BasicbN21', update)
            r.call('UpdateProximityTriggerStatus__Fv')
            return r.trace

        first = [('player', 0), ('player', 1), ('player', 2), ('update', DATA + 0x10e0, 0, 0, 0)]
        both = first + [('player', 3), ('update', A + 0x10e0, 0, 0, 0)]
        for initial, shrink, expected in ((0, False, []), (4, True, first), (4, False, both)):
            with self.subTest(initial=initial, shrink=shrink):
                self.assertEqual(self.check('trigger_proximity_update', run), expected)

    def test_status_lists(self):
        def run(r):
            r.wr(addr('g_scene') + 92, 2)
            r.at('GetPlayer__C6CScenei', lambda: 0)
            r.wr(addr('g_pGermanList'), A)
            r.wr(A + 12, B)
            r.wr(addr('g_pAnimatedMechList'), NODE)
            trace(r, 'UpdateProximityTriggerState__FP10BSGO_BasicbN21', 4)
            r.call('UpdateProximityTriggerStatus__Fv')
            return r.trace

        calls = self.check('trigger_proximity_update', run)
        self.assertEqual([c[1:] for c in calls], [(A, 1, 0, 0), (B, 1, 0, 0), (NODE, 1, 1, 0)])
