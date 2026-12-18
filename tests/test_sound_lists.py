"""Isolated PPC checks for sound list lifetimes, stream gain and bank pause."""
import unittest

import test_explosion_grenade as ppc
from test_audio_scheduling import chain
from test_sound_controls import Run, memory, native, trace

OBJ, STORAGE, FIRST, SECOND, VT = [0x10100000 + i * 0x10000 for i in range(5)]


def allocator(r):
    allocations = []

    def allocate():
        size = r.rr(4)
        assert r.text(r.rr(3)) == 'source/tl/dwi_memory.h:56'
        assert (r.rr(5), r.rr(6)) == (16, 1024)
        base = STORAGE + sum(allocations)
        allocations.append(size)
        r.tracecall('alloc', size)
        return base

    r.at('DWI_allocalign', allocate)
    r.at('DWI_free', lambda: r.tracecall('free', r.rr(3)))
    return allocations


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SoundLists(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, run):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(run(Run()), run(Run(path)))

    def test_buss_lists(self):
        def run(r):
            sizes = allocator(r)
            trace(r, 'InitSoundBussFreeList__13cSoundBussMan', 1)
            trace(r, 'ShutdownSoundBussMan__Fv')
            r.u.mem_write(OBJ, b'\x55' * 76)
            self.assertEqual(r.call('__13cSoundBussMan', OBJ), OBJ)
            self.assertEqual(r.rd(OBJ + 4), 0x55555555)
            r.call('Init__13cSoundBussMan', OBJ)
            self.assertEqual(sizes, [36, 36])
            self.assertEqual(r.rd(OBJ + 4), 0)
            for base in (OBJ + 12, OBJ + 44):
                self.assertEqual((r.rd(base), r.rd(base + 4)), (3, 3))
                node = r.rd(base + 20)
                for _ in range(3):
                    self.assertEqual(r.rd(node + 8), 0)
                    node = r.rd(node + 4)
                self.assertEqual(node, base + 16)
            r.call('Init__13cSoundBussMan', OBJ)
            self.assertEqual(sizes, [36, 36])
            r.call('Shutdown__13cSoundBussMan', OBJ)
            for base in (OBJ + 12, OBJ + 44):
                self.assertEqual((r.rd(base), r.rd(base + 4), r.rd(base + 8)), (0, 0, 0))
                self.assertEqual(r.rd(base + 20), base + 16)
            self.assertEqual(r.trace[-3:], [('free', STORAGE), ('free', STORAGE + 36),
                                           ('ShutdownSoundBussMan__Fv',)])
            return memory(r, OBJ, 76), r.trace

        self.check('soundbussman_lifetime', run)

    def test_schedule_reserves(self):
        def run(r):
            sizes = allocator(r)
            trace(r, '__13cSoundBussMan', 1)
            trace(r, 'Shutdown__13cSoundBussMan', 1)
            trace(r, '_._10SoundEntry', 2)
            for name in ('__10SoundEntry', '__16SoundEntryStream', '__14SoundEntryBankRC14SoundEntryBank',
                         '__16SoundEntryStreamRC16SoundEntryStream'):
                r.at(name, lambda: r.rr(3))
            self.assertEqual(r.call('__13SoundSchedule', OBJ), OBJ)
            self.assertEqual(r.rd(OBJ + 552), 99)
            r.call('Init__13SoundSchedule', OBJ)
            r.call('Init__13SoundSchedule', OBJ)
            self.assertEqual(sizes, [150 * 232, 10 * 248, 160 * 12])
            for offset, count in [(0, 150), (252, 10), (520, 160)]:
                base = OBJ + offset
                self.assertEqual((r.rd(base), r.rd(base + 4)), (0, count))
                node = r.rd(base + 12)
                for _ in range(count):
                    self.assertTrue(node)
                    node = r.rd(node + 4)
                self.assertEqual(node, 0)
            before = memory(r, OBJ, 556)
            r.call('Shutdown__13SoundSchedule', OBJ)
            self.assertEqual(r.trace[-1], ('Shutdown__13cSoundBussMan', OBJ + 556))
            for base in (OBJ, OBJ + 252, OBJ + 520):
                self.assertEqual((r.rd(base + 4), r.rd(base + 8)), (0, 0))
            return before, memory(r, OBJ, 556), r.trace

        self.check('schedule_lifetime', run)

    def test_stream_and_bank_controls(self):
        def run(r):
            sizes = allocator(r)
            for i, entry in enumerate((FIRST, SECOND)):
                r.wr(entry + 4, i)
                r.wr(entry + 24, (i - 1) << 16)
                r.wf(entry + 28, 0.25)
                r.wf(entry + 196, 0.75)
                r.wr(entry + 212, VT)

            def collect():
                self.assertEqual(r.rr(3), OBJ + 0x837c)
                base = r.rr(4)
                self.assertEqual(r.rd(base + 8), STORAGE)
                chain(r, base, [STORAGE, STORAGE + 12])
                r.wr(base + 8, STORAGE)
                r.wr(STORAGE + 8, FIRST)
                r.wr(STORAGE + 20, SECOND)

            r.at('GetAllStreams__13SoundScheduleRQ23dwit4list1ZP16SoundEntryStream', collect)
            r.at('GetAllBankSounds__13SoundScheduleRQ23dwit4list1ZP14SoundEntryBank', collect)
            trace(r, 'SNDSYS_entercritical')
            trace(r, 'SNDSYS_leavecritical')
            r.slot(VT, 40, lambda: r.tracecall('service', r.rr(3)))
            r.slot(VT, 80, lambda: r.tracecall('volume', r.rr(3), r.fr(1)))
            r.slot(VT, 88, lambda: r.tracecall('pitch', r.rr(3), r.rr(4)))
            if action == 'gain':
                r.fw(1, value)
                r.call('SetSfxVol__9cSoundManf', OBJ)
                self.assertEqual(r.rf(OBJ + 0x80b8, 1)[0], min(1, max(0, value)))
                for entry in (FIRST, SECOND):
                    self.assertEqual(r.rd(entry + 160) >> 16, 1)
                    self.assertEqual(r.rf(entry + 28, 1), (0.25,))
            elif action == 'service':
                r.call('ServiceStreams__9cSoundMan', OBJ)
                self.assertEqual(r.trace[-3:-1], [('service', FIRST), ('service', SECOND)])
            else:
                r.call('PauseBankSounds__9cSoundManb', OBJ, value)
                self.assertEqual(r.rd(OBJ + 0x86fc), value)
                self.assertEqual(r.rd(FIRST + 160) >> 16, 0 if value else 9)
                self.assertEqual(r.rd(SECOND + 160) >> 16, 0)
                self.assertEqual(r.trace[-7:-4], [('SNDSYS_entercritical',),
                                                  ('volume', FIRST, 0.0 if value else 0.75),
                                                  ('pitch', FIRST, 0 if value else 0xffffffff)])
                self.assertEqual(r.trace[-2], ('SNDSYS_leavecritical',))
            self.assertEqual(sizes, [1800 if action == 'pause' else 120])
            self.assertEqual(r.trace[-1], ('free', STORAGE))
            return r.trace, memory(r, FIRST, 216), memory(r, SECOND, 216)

        for action, value in [('pause', 1), ('pause', 0), ('service', 0),
                              ('gain', -1), ('gain', 0.25), ('gain', 1.75)]:
            with self.subTest(action=action, value=value):
                self.check('soundman_sfx' if action == 'gain' else 'soundman_service', run)


    def test_pool_slots(self):
        def run(r):
            sizes = allocator(r)
            trace(r, 'Clear__14SoundEntryPool', 1)
            trace(r, '__builtin_delete', 1)
            self.assertEqual(r.call('__14SoundEntryPool', OBJ), OBJ)
            self.assertEqual(sizes, [20 * 12])
            self.assertEqual((r.rd(OBJ), r.rd(OBJ + 4)), (0, 20))
            slot = r.rd(OBJ + 4832)
            for i in range(20):
                self.assertEqual(slot, OBJ + 32 + 240 * i)
                slot = r.rd(slot)
            self.assertEqual(slot, 0)
            before = memory(r, OBJ, 4840)
            r.call('_._14SoundEntryPool', OBJ, deleting)
            expected = [('Clear__14SoundEntryPool', OBJ), ('free', STORAGE)]
            if deleting:
                expected.append(('__builtin_delete', OBJ))
            self.assertEqual(r.trace[-len(expected):], expected)
            return before, memory(r, OBJ, 4840), r.trace

        for deleting in (0, 1):
            self.check('sound_pool_lifetime', run)

    def test_buss_replacement(self):
        def run(r):
            base = OBJ + (44 if active else 12)
            r.wr(OBJ + 4, count)
            nodes = [STORAGE + 12 * i for i in range(count)]
            chain(r, base, nodes, 0 if count == 3 else STORAGE + 64)
            for i, node in enumerate(nodes):
                r.wr(node + 8, FIRST + 216 * i)
            trace(r, 'DeactivateBuss__10cSoundBuss', 1)
            if active:
                trace(r, 'AddInactiveRetroFit__13cSoundBussManP10cSoundBuss', 2)
            method = 'AddActiveBusses' if active else 'AddInactiveRetroFit'
            r.call(method + '__13cSoundBussManP10cSoundBuss', OBJ, SECOND)
            self.assertEqual(r.rd(base), min(count + 1, 3))
            self.assertEqual(r.rd(r.rd(base + 16) + 8), SECOND)
            if active and count == 3:
                self.assertEqual(r.trace, [('DeactivateBuss__10cSoundBuss', FIRST),
                                           ('AddInactiveRetroFit__13cSoundBussManP10cSoundBuss', OBJ, FIRST)])
            else:
                self.assertEqual(r.trace, [])
            return memory(r, OBJ, 76), memory(r, STORAGE, 112), r.trace

        for active in (False, True):
            for count in (0, 2, 3):
                self.check('soundbussman_active' if active else 'soundbussman_inactive', run)

    def test_column_settings(self):
        def run(r):
            r.wr(OBJ + 4, FIRST)
            r.wr(OBJ + 168, 4)
            r.wr(FIRST, 0xc016bada, 0, 0, 0xa9b0ac1e, 1, 1, 0x32b69800, 1, 2, 0x7fff5f24, 4, 4)
            r.wr(SECOND, 0xfe050000 | (percent << 8), 0x80000000 if streamed else 2)
            trace(r, '__10SoundEntry')
            trace(r, '_._10SoundEntry')

            def bank_handle():
                self.assertEqual(r.rd(r.rr(4) + 172), 2)
                return handle

            r.at('GetBankHandle__7BankManR14SoundEntryBank', bank_handle)
            result = r.call('GetMultSettings__9cSoundManPUcRiN22', OBJ, SECOND, VT, VT + 4, VT + 8)
            self.assertEqual(result, 0xfffffffe)
            self.assertEqual(r.rd(VT), streamed)
            self.assertEqual(r.rd(VT + 4), 0xffffffff if handle == -12 and not streamed else 5)
            self.assertEqual(r.rd(VT + 8), percent or 100)
            return result, memory(r, VT, 12), r.trace

        for streamed, handle, percent in [(True, -12, 0), (False, -12, 60), (False, 71, 30)]:
            self.check('soundman_mult', run)

    def test_select_entries(self):
        def run(r):
            r.wr(OBJ + 172, 3)
            r.wr(OBJ + 176, FIRST, 23, FIRST + 4, 23, FIRST + 8, 23, FIRST + 12, 0)
            r.wr(STORAGE + 4, capacity)
            selected = []

            def settings():
                i = (r.rr(4) - FIRST) // 4
                r.wr(r.rr(5), int(streamed))
                r.wr(r.rr(6), weights[i])
                r.wr(r.rr(7), 50)
                return groups[i]

            def pick():
                r.rw(4, draw)
                return 0

            def select():
                self.assertEqual(r.rr(5), 2)
                return 1

            trace(r, 'Clear__14SoundEntryPool', 1)
            trace(r, 'SearchForAlias__9cSoundManUi', 2, start)
            r.at('GetMultSettings__9cSoundManPUcRiN22', settings)
            r.at('MathFunRandomI64__Fxx', pick)
            r.at('SelectGroupEntry__9cSoundManPii', select)
            trace(r, '__10SoundEntry')
            trace(r, '__16SoundEntryStream')
            trace(r, '_._10SoundEntry')
            trace(r, 'GetBankHandle__7BankManR14SoundEntryBank', 1, 71)
            trace(r, 'ResolveSlotNum__14SoundEntryBank')
            trace(r, 'AddEntry__14SoundEntryPoolRC10SoundEntry', 1)
            r.at('SetSoundEntry__10SoundEntryPUcP9ColumnMapi',
                 lambda: selected.append((r.rr(4) - FIRST) // 4))
            result = r.call('GetSoundEntries__9cSoundManR14SoundEntryPoolUi', OBJ, STORAGE, 23)
            self.assertEqual((result, selected), (status & 0xffffffff, expected))
            self.assertEqual(r.trace.count(('ResolveSlotNum__14SoundEntryBank',)), 0 if streamed else len(selected))
            return result, selected, r.trace

        groups = [1, 1, 0]
        for start, capacity, weights, draw, status, expected in [
                (-1, 3, [3, 4, 1], 0, -1, []), (0, 3, [3, 4, 1], 51, 0, []),
                (1, 3, [-1, -1, -1], 0, -2, []), (2, 3, [3, 4, 1], 50, 1, [1, 2]),
                (1, 1, [3, 4, 1], 49, 1, [1]), (1, 3, [-1, -1, 1], 10, 1, [2])]:
            for streamed in (True, False):
                with self.subTest(start=start, capacity=capacity, streamed=streamed, weights=weights):
                    self.check('soundman_entries', run)
