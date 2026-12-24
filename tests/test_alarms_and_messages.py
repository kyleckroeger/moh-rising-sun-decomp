"""Isolated GR8E69 checks for the alarm registry and user-message table."""
import math
import struct
import unittest

import test_explosion_grenade as ppc
from test_audio_scheduling import chain
from test_sound_controls import Run, addr, memory, native, trace
from test_sound_lists import allocator

OBJ, FIRST, SECOND, VT, TABLE, STACK, ARGS, NODE, USER, TEXT, LENGTHS, NAMES, RECORDS = [
    0x10120000 + i * 0x10000 for i in range(13)
]


def builtin(r, name, obj, args=()):
    r.wr(addr('g_pBuiltInFunctions'), TABLE)
    r.wr(addr('g_iCurrentBIFIndex'), 0)
    r.u.mem_write(TABLE + 10, struct.pack('>hh', 1, len(args)))
    if args:
        r.wr(ARGS, *args)
    top = ARGS + 4 * len(args)
    r.wr(STACK, top)
    r.call('BIFunc_' + name + '__FPPiPv', STACK, obj)
    assert r.rd(STACK) == top - 4
    return r.rd(top - 4)


def alarms(r):
    chain(r, addr('g_alarms'), [NODE, NODE + 16])
    r.wr(NODE + 8, FIRST, 0)
    r.wr(NODE + 24, SECOND, 0)
    for obj in (OBJ, FIRST, SECOND):
        r.wr(obj, VT)
    r.slot(VT, 248, lambda: r.rr(3) + 128)
    r.slot(VT, 352, lambda: r.rr(3))


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class AlarmsAndMessages(unittest.TestCase):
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

    def test_register_and_remove(self):
        def run(r):
            sizes = allocator(r)
            base = addr('g_alarms')
            chain(r, base, [])
            r.wr(base + 4, 0)
            event = 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b'
            trace(r, event, 5)
            for node in (FIRST, SECOND):
                builtin(r, 'RegisterAlarm', node)
            self.assertEqual(sizes, [15 * 16])
            first, second = r.rd(base + 20), r.rd(base + 16)
            self.assertEqual((r.rd(base), r.rd(first + 8), r.rd(second + 8)), (2, FIRST, SECOND))
            r.wr(second + 12, USER)
            builtin(r, 'UnregisterAlarm', SECOND)
            self.assertEqual(r.trace[-1], (event, USER, 233, 0, USER, 0))
            builtin(r, 'UnregisterAlarm', SECOND)
            self.assertEqual((r.rd(base), r.rd(base + 16)), (1, first))
            return memory(r, base, 36), r.trace

        self.check('script_alarm_registry', run)

    def test_select(self):
        def run(r):
            alarms(r)
            r.at('sqrtf', lambda: r.fw(1, math.sqrt(r.fr(1))))
            positions = {OBJ: (0, 0, 0), FIRST: (0, 0, 49), SECOND: (3, 4, 0)}
            r.slot(VT, 168, lambda: r.wf(r.rr(4), *positions[r.rr(3)]))
            choices = []
            for occupant, z, expected in [(0, 49, SECOND), (USER, 49, FIRST), (USER, 50, 0), (0, 5, FIRST)]:
                positions[FIRST] = (0, 0, z)
                r.wr(NODE + 28, occupant)
                selected = builtin(r, 'GetClosestAlarm', OBJ)
                available = builtin(r, 'AlarmIsAvailable', OBJ)
                self.assertEqual(selected, expected + 128 if expected else 0)
                self.assertEqual(available, int(bool(expected)))
                choices.append((selected, available))
            chain(r, addr('g_alarms'), [])
            self.assertEqual(builtin(r, 'AlarmIsAvailable', OBJ), 0)
            return choices

        self.check('script_alarm_queries', run)

    def test_occupancy(self):
        def run(r):
            alarms(r)
            for target, flag, expected in [(SECOND, 1, OBJ + 128), (USER, 0, OBJ + 128), (SECOND, 0, 0)]:
                builtin(r, 'SetAlarmOccupy', OBJ, (0, target + 128, flag))
                self.assertEqual((r.rd(NODE + 12), r.rd(NODE + 28)), (0, expected))
            return memory(r, NODE, 32)

        self.check('script_alarm_occupy', run)

    def test_subtitle_lookup(self):
        def run(r):
            r.wr(addr('g_pPopUpMessageHandler'), OBJ)
            hashes = {'Plane_Bullet_Impact': 91, 'tank_turret_move_lp': 83}

            def crc():
                key = r.text(r.rr(3))
                r.tracecall(key)
                return hashes[key]

            r.at('GetStringCRC__FPCc', crc)
            lookup = 'GetIndexFromCRC__17CUserMessageTableUi'
            trace(r, lookup, 2, 41)
            indexes = [r.call('GetSubtitleIndexFromCRC__FUi', key) for key in (91, 83, 99)]
            self.assertEqual(indexes, [0xFFFFFFFF, 0xFFFFFFFF, 41])
            self.assertEqual(r.trace, [(key,) for key in hashes] + [(lookup, OBJ + 1652, 99)])
            return indexes, r.trace

        self.check('pum_subtitle_index', run)

    def test_queue(self):
        def run(r):
            sizes = allocator(r)
            base = addr('g_subtitle_queue')
            chain(r, base, [])
            r.wr(base + 4, 0)
            for _ in range(2):
                r.call('StartupSubtitles__Fv')
            self.assertEqual(sizes, [20 * 88])
            self.assertEqual(r.rd(base + 4), 20)
            self.assertEqual(r.rd(addr('g_subtitle_queue_initialized')), 1)
            return memory(r, base, 108), r.trace

        self.check('pum_startup', run)

    def test_message_lengths(self):
        def run(r):
            r.wr(OBJ, 0, TEXT, LENGTHS)
            r.u.mem_write(LENGTHS, struct.pack('<4H', 3, 10, 257, 3))
            r.u.mem_write(RECORDS, b'\xaa' * 24)
            trace(r, 'DWI_alloc', 3, RECORDS)
            r.at('ChangeEndian__FRUs', lambda: r.u.mem_write(r.rr(3), memory(r, r.rr(3), 2)[::-1]))
            r.call('CreateUMStructFromFile__17CUserMessageTable', OBJ)
            self.assertEqual((r.rd(OBJ), r.rd(OBJ + 16)), (RECORDS, 3))
            self.assertEqual(r.trace[0][2:], (24, 1024))
            expected = b''.join(struct.pack('>IHBB', TEXT + off, size, 0, 0xaa)
                                for off, size in [(0, 10), (10, 257), (267, 3)])
            self.assertEqual(memory(r, RECORDS, 24), expected)
            return expected, r.trace

        self.check('pum_message_records', run)

    def test_load(self):
        def run(r):
            r.at('Loaded__C17CUserMessageTable', lambda: int(mode == 'loaded'))
            unload = 'Unload__17CUserMessageTable'
            trace(r, unload, 1)

            def fetch():
                key = r.rr(3)
                r.tracecall('fetch', key)
                return 0 if mode == key else key

            r.at('TLT_LoadFileFromSystemBigFile__FPCcPi', fetch)
            r.at('CreateUMStructFromFile__17CUserMessageTable', lambda: r.wr(OBJ + 16, 2))
            trace(r, 'DWI_alloc', 3, RECORDS)
            r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
            r.at('strpbrk', lambda: 0)
            r.at('GetStringCRC__FPCc', lambda: {'first': 42, 'second': 73}[r.text(r.rr(3))])
            r.cstring(NAMES, 'first \t\r\nsecond ')
            r.call('Load__17CUserMessageTablePcN21', OBJ, TEXT, LENGTHS, NAMES)
            if mode == 'loaded':
                self.assertFalse(r.trace)
            elif mode in (TEXT, LENGTHS):
                self.assertEqual(r.trace, [('fetch', TEXT), ('fetch', LENGTHS), (unload, OBJ)])
            elif mode == NAMES:
                self.assertEqual(r.rd(OBJ + 12), 0)
            else:
                self.assertEqual((r.rd(OBJ + 12), r.rd(RECORDS), r.rd(RECORDS + 4)), (RECORDS, 42, 73))
            return memory(r, OBJ, 20), r.trace

        for mode in ('loaded', TEXT, LENGTHS, NAMES, 'success'):
            with self.subTest(mode=mode):
                self.check('pum_display_subtitle', run)
