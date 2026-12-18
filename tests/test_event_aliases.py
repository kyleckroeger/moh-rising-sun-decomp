"""Isolated GR8E69 sound-event checks. No live scheduler or audio hardware."""
import itertools
import unittest

import test_explosion_grenade as ppc
from test_audio_scheduling import pointers
from test_sound_controls import Run, addr, memory, native

OBJ, EVENT, AUDIO, OTHER = 0x10100000, 0x10110000, 0x10120000, 0x10170000
NPC = '_17GunshotSoundEvent.s_npcActiveGunshots'
PLAYER = '_17GunshotSoundEvent.s_playerActiveGunshots'
IMPACTS = '_20ProjImpactSoundEvent.s_activeProjImpacts'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class EventAliases(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, run):
        directory = native(unit)
        if not (directory / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        expected = run(Run())
        self.assertEqual(expected, run(Run(directory)))
        return expected

    def test_parameters(self):
        for kind, cls, arg, offset in [
                ('gunshot', 'GunshotSoundEvent', 'AEMS_GUNSHOT', 5),
                ('impact', 'ProjImpactSoundEvent', 'AEMS_PROJIMPACTEVENT', 2),
                ('opcodes', 'OpCodesSoundEvent', 'AEMS_OPCODESEVENT1', 5),
                ('aivocal', 'AiVocalsSoundEvent', 'AEMS_AIVOCALSEVENT1', 4)]:
            def init(r):
                r.u.mem_write(OBJ, b'\xA5' * 96)
                r.wr(EVENT, *range(8))
                r.wr(EVENT + 4 * offset, distance)
                name = f'__{len(cls)}{cls}PC{len(arg)}{arg}'
                self.assertEqual(r.call(name, OBJ, EVENT), OBJ)
                self.assertEqual(r.rf(OBJ + 40, 1)[0], float(distance))
                self.assertEqual(r.rd(OBJ + 32), addr(f'_vt.{len(cls)}{cls}'))
                self.assertEqual(r.rf(OBJ + 52, 1), (1.0,))
                return memory(r, OBJ, 96)

            for distance in (-32768, 0, 115):
                with self.subTest(kind=kind, distance=distance):
                    self.check('moh_' + kind + '_ctor', init)

    def dispatch(self, r, cls, zone, hit, player=False, full=False, surface=1, paused=False,
                 handle=700, key=1):
        pool = addr('s_soundEntries')
        entries = (AUDIO, AUDIO + 256)
        lookups, dropped = [], []
        r.wr(addr('_14Moh3SoundEvent.s_paused'), paused)
        r.wr(addr('g_SoundMan') + 0x85f4, zone)
        r.wr(OBJ, EVENT)
        r.wr(OBJ + 36, -14)
        r.wf(OBJ + 40, 22.5)
        r.wr(OBJ + 44, surface, key, 0, player, key)
        for i, table in enumerate(('GunType', 'WeaponReload', 'Surface', 'Opcode', 'Projectile')):
            r.wr(addr('s_iNum' + table), 2)
            ptr = OTHER + i * 64
            r.cstring(ptr, table + '0')
            r.cstring(ptr + 32, table + '1')
            r.wr(addr('s_psz' + table), ptr, ptr + 32)
        for i, (name, limit) in enumerate(((NPC, 6), (PLAYER, 6), (IMPACTS, 3))):
            values = [100 * (i + 1) + j for j in range(limit if full else 1)]
            pointers(r, addr(name), values, OTHER + 512 + i * 256)

        def fmt():
            pattern = r.text(r.rr(4))
            args = (r.rr(5),) if '%d' in pattern else tuple(
                r.text(r.rr(5 + j)) for j in range(pattern.count('%s')))
            result = pattern % args
            r.cstring(r.rr(3), result)
            return len(result)

        def concat():
            r.cstring(r.rr(3), r.text(r.rr(3)) + r.text(r.rr(4)))
            return r.rr(3)

        def crc():
            lookups.append(r.text(r.rr(3)))
            return len(lookups)

        def lookup():
            self.assertEqual((r.rr(3), r.rr(4)), (addr('g_SoundMan'), pool))
            pointers(r, pool, entries if r.rr(5) == hit else [])

        def schedule():
            self.assertEqual((r.rr(3), r.rr(4)), (addr('g_SoundMan') + 0x837c, pool))
            self.assertEqual(r.rd(pool), 2)
            for entry in entries:
                self.assertEqual(r.rf(entry + 84, 1), (22.5,))
                self.assertEqual(r.rd(entry + 88), 0xfffffff2)
                self.assertEqual(r.rd(entry + 160) >> 16, 6)
                if cls == 'GunshotSoundEvent':
                    self.assertEqual(r.rd(entry + 132),
                                     addr('NotifyCallback__17GunshotSoundEventP10SoundEntry16SoundCBEventCode'))
                    self.assertEqual(r.rd(entry + 136), 2)
            return handle

        r.at('sprintf', fmt)
        r.at('strcat', concat)
        r.at('Clear__14SoundEntryPool', lambda: pointers(r, pool, []))
        r.at('GetStringCRC__FPCc', crc)
        r.at('GetSoundEntries__9cSoundManR14SoundEntryPoolUi', lookup)
        r.at('RemoveSound__13SoundScheduleUi', lambda: dropped.append(r.rr(4)))
        r.at('SetEmitter__10SoundEntryPC12SoundEmitter', lambda: r.tracecall('emit', r.rr(3), r.rr(4)))
        r.at('AddSounds__13SoundScheduleRC14SoundEntryPool', schedule)
        result = r.call(f'SendEvent__{len(cls)}{cls}', OBJ)
        live = []
        for name in (NPC, PLAYER, IMPACTS):
            head = addr(name) + 16
            node = r.rd(head + 4)
            values = []
            for _ in range(r.rd(addr(name))):
                values.append(r.rd(node + 8))
                node = r.rd(node + 4)
            self.assertEqual(node, head)
            live.append(values)
        return result, lookups, dropped, live, r.trace

    def test_weapon_aliases(self):
        for kind, cls, prefix in [('reload', 'ReloadSoundEvent', 'WpnRld_WeaponReload1'),
                                  ('select', 'ChangeWeaponSoundEvent', 'WpnSlct_GunType1')]:
            for zone, hit in itertools.product((-1, 0, 1, 99, 100), (0, 1, 2)):
                with self.subTest(event=kind, zone=zone, hit=hit):
                    result, lookups, _, _, calls = self.check(
                        'moh_' + kind + '_send', lambda r: self.dispatch(r, cls, zone, hit))
                    expected = [prefix] if zone < 100 else []
                    if 0 < zone < 100:
                        expected.insert(0, prefix + '_Zone' + str(zone))
                    self.assertEqual(lookups, expected[:hit or None])
                    found = 0 < hit <= len(expected)
                    self.assertEqual(result, 700 if found else 0)
                    self.assertEqual(calls, [('emit', AUDIO, EVENT), ('emit', AUDIO + 256, EVENT)]
                                     if found else [])

    def test_gunshot_eviction_and_schedule_failure(self):
        for player, full, hit, handle in itertools.product((False, True), (False, True), (0, 1, 2), (0, 700)):
            with self.subTest(player=player, full=full, hit=hit, handle=handle):
                result, lookups, dropped, live, _ = self.check('moh_gunshot_send', lambda r:
                    self.dispatch(r, 'GunshotSoundEvent', 2, hit, player, full, handle=handle))
                self.assertEqual(lookups, ['WpnFire_GunType1_Zone2', 'WpnFire_GunType1'][:hit or None])
                self.assertEqual(result, handle if hit else 0)
                start = 200 if player else 100
                self.assertEqual(dropped, [start + 5] if full else [])
                self.assertEqual(live[int(player)], ([handle] if result else []) +
                                 list(range(start, start + (5 if full else 1))))

    def test_surface_fallbacks(self):
        for kind, cls, prefix in [('opcodes', 'OpCodesSoundEvent', 'Mvmt_Opcode1'),
                                  ('impact', 'ProjImpactSoundEvent', 'ProjType_Projectile0')]:
            for surface, hit, zone in itertools.product((0, 1, 3), (0, 1, 2, 3), (0, 8, 100)):
                with self.subTest(kind=kind, surface=surface, hit=hit, zone=zone):
                    result, lookups, dropped, live, _ = self.check('moh_' + kind + '_send', lambda r:
                        self.dispatch(r, cls, zone, hit, full=True, surface=surface))
                    valid = surface <= 2 and (zone < 100 or kind == 'impact')
                    expected = [prefix] if valid else []
                    if valid and surface:
                        expected.insert(0, prefix + '_Surface0')
                        if zone:
                            expected.insert(0, prefix + '_Surface0_Zone' + str(zone))
                    self.assertEqual(lookups, expected[:hit or None])
                    self.assertEqual(result, 700 if 0 < hit <= len(expected) else 0)
                    self.assertEqual(dropped, [302] if valid and kind == 'impact' else [])
                    if dropped:
                        self.assertEqual(live[2], ([700] if result else []) + [300, 301])
        for paused, key in [(True, 1), (False, 0), (False, 3)]:
            result = self.check('moh_impact_send', lambda r:
                self.dispatch(r, 'ProjImpactSoundEvent', 1, 1, full=True, paused=paused, key=key))
            self.assertEqual(result[:3], (0, [], []))

    def test_voice_manager_pools(self):
        def run(r):
            allocations = []

            def alloc():
                allocations.append((r.text(r.rr(3)), r.rr(4), r.rr(5), r.rr(6)))
                return AUDIO if len(allocations) == 1 else OTHER

            def copy():
                r.u.mem_write(r.rr(3), memory(r, r.rr(4), 40))
                return r.rr(3)

            r.at('DWI_allocalign', alloc)
            r.at('DWI_free', lambda: r.tracecall('free', r.rr(3)))
            r.at('_._9IObserver', lambda: r.tracecall('destruct', r.rr(4)))
            r.at('__12NPCVocalDataRC12NPCVocalData', copy)
            self.assertEqual(r.call('__11NPCVocalMan', OBJ), OBJ)
            self.assertEqual(allocations, [('source/tl/dwi_memory.h:56', n, 16, 1024)
                                           for n in (75 * 20, 32 * 48)])
            self.assertEqual(r.rd(OBJ + 68), 0)
            for base, pool, count, stride in [(OBJ, OTHER, 32, 48), (OBJ + 72, AUDIO, 75, 20)]:
                self.assertEqual([r.rd(base + 4 * i) for i in range(6)],
                                 [0, count, pool, pool, base + 16, base + 16])
                for i in range(count):
                    self.assertEqual(r.rd(pool + i * stride + 4), pool + (i + 1) * stride if i + 1 < count else 0)
            return memory(r, OBJ, 112), r.trace

        self.check('moh_vocal_manager', run)

    def test_whiz_pool_reuse_and_growth(self):
        def run(r):
            base = addr('s_activeWhizBys')
            head = base + 16
            first = EVENT if size else head
            r.wr(base, int(bool(size)), size, EVENT if size else 0, EVENT + 92 if size > 1 else 0,
                 first, first)
            r.wr(base + 108, owned)
            if size:
                r.wr(EVENT, head, head)
            for i in range(1, size):
                r.wr(EVENT + 92 * i, 0, EVENT + 92 * (i + 1) if i + 1 < size else 0)

            def allocate():
                self.assertEqual((r.text(r.rr(3)), r.rr(4), r.rr(5), r.rr(6)),
                                 ('source/tl/dwi_memory.h:56', 3 * 92, 16, 1024))
                return OTHER

            def copy():
                r.u.mem_write(r.rr(3), memory(r, r.rr(4), 84))
                return r.rr(3)

            r.at('DWI_allocalign', allocate)
            r.at('DWI_free', lambda: r.tracecall('free', r.rr(3)))
            r.at('__16WhizBySoundEventRC16WhizBySoundEvent', copy)
            r.call('InitStaticData__16WhizBySoundEvent')
            self.assertEqual(r.rd(base), 0)
            self.assertEqual(r.rd(base + 4), max(3, size))
            self.assertEqual(r.rd(head), head)
            self.assertEqual(r.rd(head + 4), head)
            self.assertEqual(r.rd(base + 12), OTHER if size < 3 else EVENT)
            if size:
                self.assertEqual(r.rd(EVENT + 40), addr('_vt.10SoundEvent'))
            self.assertEqual(r.trace, [('free', EVENT if size else 0)] if owned and size < 3 else [])
            return memory(r, base, 112), memory(r, OTHER, 3 * 92)

        for size, owned in itertools.product((0, 1, 3, 4), (False, True)):
            with self.subTest(size=size, owned=owned):
                self.check('moh_init_whiz', run)
