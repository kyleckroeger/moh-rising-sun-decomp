"""Isolated GR8E69 sound-event checks. No live scheduler or audio hardware."""
import itertools
import unittest

import test_explosion_grenade as ppc
from test_audio_scheduling import chain, pointers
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
                result, lookups, dropped, live, _ = self.check('sound_Moh3SoundEvent', lambda r:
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
            result = self.check('sound_Moh3SoundEvent', lambda r:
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

        self.check('sound_Moh3SoundEvent', run)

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
                self.check('sound_Moh3SoundEvent', run)

    def test_ambient_stream_changes(self):
        def run(r):
            pool = addr('s_soundEntries')
            active = addr('_23AmbientStreamSoundEvent.s_ActiveAmbiences')
            entries = addr('_23AmbientStreamSoundEvent.s_entries')
            pointers(r, active, [41, 40], OTHER)
            pointers(r, entries, [], OTHER + 512)
            r.wf(OBJ + 52, 0.5)
            r.wr(OBJ + 68, 12, current)
            for item in (AUDIO, EVENT):
                r.wf(item + 28, 0.25, 0.75)
                r.wr(item + 212, OTHER + 1024)

            def lookup():
                self.assertEqual(r.rr(5), 12)
                pointers(r, pool, [AUDIO, AUDIO + 256][:count])
                return status

            def old():
                r.tracecall('handle', r.rr(4))
                pointers(r, r.rr(5), [EVENT], OTHER + 512)

            r.at('Clear__14SoundEntryPool', lambda: pointers(r, pool, []))
            r.at('GetSoundEntries__9cSoundManR14SoundEntryPoolUi', lookup)
            r.at('GetSoundEntries__13SoundScheduleUiRQ23dwit4list1ZP10SoundEntry', old)
            r.at('RemoveSound__13SoundScheduleUi', lambda: r.tracecall('drop', r.rr(4)))
            r.at('AddSounds__13SoundScheduleRC14SoundEntryPool', lambda: scheduled)
            r.at('DebugMsg__FPCce', lambda: r.tracecall('debug', r.text(r.rr(3)), r.rr(4)))
            r.slot(OTHER + 1024, 56, lambda: r.tracecall('fade', r.rr(3), r.fr(1), r.fr(2), r.rr(4)))
            if flags is None:
                result = r.call('SendEvent__23AmbientStreamSoundEvent', OBJ)
                self.assertEqual(result, scheduled if count == 1 else 0)
                self.assertEqual(r.rd(active), int(count == 1 and scheduled != 0))
            else:
                result = r.call('UpdateEvent__23AmbientStreamSoundEventUii', OBJ, handle, flags)
                if flags & 1 and current != 12:
                    self.assertEqual(r.trace[:3], [('drop', 40), ('handle', handle),
                                                  ('fade', EVENT, 0.25, 0.0, 1)])
                    if count != 1:
                        self.assertEqual(result, 1)
                        self.assertEqual(r.rd(OBJ + 72), current)
                        self.assertEqual(len(r.trace), 5 if count == 0 else 4)
                    else:
                        self.assertEqual(result, scheduled)
                        self.assertEqual(r.trace[3], ('fade', AUDIO, 0.0, 0.375, 0))
                        self.assertEqual(r.rd(active), 1 + int(bool(handle)))
                        if handle:
                            self.assertEqual(r.rd(r.rd(active + 20) + 8), scheduled)
                if flags & 2 and count == 1:
                    self.assertEqual(r.trace[-1], ('handle', handle))
                    self.assertEqual(r.rf(EVENT + 28, 1), (0.375,))
            return result, r.trace, memory(r, active, 32), memory(r, AUDIO, 216), r.rd(OBJ + 72)

        for flags, current, handle, scheduled in [(None, 0, 0, 42), (None, 0, 0, 0), (3, 9, 41, 42),
                                                  (1, 9, 41, 0), (1, 9, 0, 42), (3, 12, 41, 42),
                                                  (2, 9, 41, 42)]:
            for count, status in [(0, -2), (0, -1), (0, 0), (1, 1), (2, 1)]:
                with self.subTest(flags=flags, count=count, status=status, handle=handle, scheduled=scheduled):
                    self.check('sound_Moh3SoundEvent' if flags is None else 'sound_Moh3SoundEvent', run)

    def test_ambient_pause(self):
        def run(r):
            r.wf(OBJ + 52, 0.75)
            for item in (EVENT, AUDIO):
                r.wr(item + 212, OTHER + 512)

            def streams():
                base = r.rr(4)
                self.assertEqual((r.rd(base + 4), r.rd(base + 8)), (10, OTHER))
                chain(r, base, [OTHER, OTHER + 12])
                r.wr(base + 8, OTHER)
                r.wr(OTHER + 8, EVENT)
                r.wr(OTHER + 20, AUDIO)

            r.at('DWI_allocalign', lambda: OTHER)
            r.at('DWI_free', lambda: r.tracecall('free', r.rr(3)))
            r.at('GetAllStreams__13SoundScheduleRQ23dwit4list1ZP16SoundEntryStream', streams)
            r.at('SNDSYS_entercritical', lambda: r.tracecall('enter'))
            r.at('SNDSYS_leavecritical', lambda: r.tracecall('leave'))
            r.at('SetUnPauseVolumes__16SoundEntryStreamf', lambda: r.tracecall('resume', r.rr(3), r.fr(1)))
            r.slot(OTHER + 512, 80, lambda: r.tracecall('volume', r.rr(3), r.fr(1)))
            r.slot(OTHER + 512, 88, lambda: r.tracecall('pitch', r.rr(3), r.rr(4)))
            r.call('Pause__23AmbientStreamSoundEventb', OBJ, pause)
            expected = [('free', 0), ('enter',)]
            for item in (EVENT, AUDIO):
                expected.extend([('volume', item, 0.0), ('pitch', item, 0)] if pause else [('resume', item, 0.75)])
            self.assertEqual(r.trace, expected + [('leave',), ('free', OTHER)])
            return r.trace

        for pause in (0, 1):
            self.check('sound_Moh3SoundEvent', run)

    def test_whiz_movement(self):
        def run(r):
            base = addr('s_activeWhizBys')
            chain(r, base, [EVENT, OTHER])
            r.wr(addr('_14Moh3SoundEvent.s_paused'), paused)
            item = OTHER + 8
            r.wr(item + 36, start)
            r.wf(item + 40, 2.0)
            r.wr(item + 64, end, step)
            r.wf(item + 72, 5.0)
            r.wr(item + 76, 72)
            r.wf(item + 80, timer)
            r.wr(AUDIO + 120, 72)
            r.wf(AUDIO + 140, 0.25)
            r.call('NotifyCallback__16WhizBySoundEventP10SoundEntry16SoundCBEventCode', AUDIO, code)
            if not paused and code == 2:
                self.assertEqual((r.rd(base), r.rd(base + 12)), (1, OTHER))
            if code == 8 and timer > 0 and not paused:
                self.assertEqual(r.rd(AUDIO + 88), expected)
                self.assertEqual(r.rf(AUDIO + 84, 1), (3.0,))
                self.assertEqual(r.rf(item + 80, 1), (timer - 0.25,))
            else:
                self.assertEqual(r.rf(item + 80, 1), (timer,))
            return memory(r, base, 112), memory(r, item, 84), memory(r, AUDIO, 216)

        for start, end, step, expected in [(40, 50, 13, 50), (50, 40, -6, 44), (65533, 5, 4, 2),
                                           (65533, 1, 4, 1), (2, 65531, -4, 65533), (1, 65534, -5, 65534)]:
            for code, paused, timer in [(8, False, 2.5), (8, True, 2.5), (8, False, 0.0), (2, False, 2.5)]:
                with self.subTest(start=start, end=end, code=code, paused=paused, timer=timer):
                    self.check('sound_Moh3SoundEvent', run)


    def test_vehicle_changes(self):
        def run(r):
            manager = addr('s_vehSoundMan')
            chain(r, manager, [EVENT])
            vehicle = EVENT + 8
            r.wr(addr('_14Moh3SoundEvent.s_paused'), 0)
            r.wr(vehicle + 60, state)
            r.wr(vehicle + 92, 91)
            r.wf(vehicle + 96, elapsed)
            r.wr(vehicle + 100, 1)
            r.wr(vehicle + 128, OBJ if live else 0)
            r.wr(AUDIO + 120, 91)
            r.wf(AUDIO + 140, 0.25)
            pointers(r, addr('_21VehicleMvmtSoundEvent.s_entries'), [AUDIO, OTHER])

            def find():
                self.assertEqual((r.rr(4), r.rr(5)), (manager, 91))
                r.wr(r.rr(3), EVENT)

            r.at('FindVehicleMvmtSoundBySoundHandle__19VehicleMvmtSoundManUi', find)
            r.at('UpdateVehicleSound__21VehicleMvmtSoundEventi', lambda: r.tracecall('update', r.rr(4)))
            r.at('GetObjSpeed__C21VehicleMvmtSoundEvent', lambda: r.fw(1, speed))
            r.at('GetSoundEntries__13SoundScheduleUiRQ23dwit4list1ZP10SoundEntry',
                 lambda: r.tracecall('collect', r.rr(4)))
            r.at('ComputePitch__21VehicleMvmtSoundEventf', lambda: 117)
            r.at('_._9IObserver', lambda: r.tracecall('release'))
            r.call('NotifyCallback__21VehicleMvmtSoundEventP10SoundEntry16SoundCBEventCode', AUDIO, code)
            if not live:
                self.assertEqual(r.trace, [('update', 1), ('release',)])
                self.assertEqual((r.rd(manager), r.rd(manager + 12)), (0, EVENT))
            elif code == 2:
                self.assertEqual(r.rd(vehicle + 100), 0)
            elif speed > 0.0:
                self.assertEqual(r.rd(vehicle + 60), 2)
                for entry in (AUDIO, OTHER):
                    self.assertEqual(r.rd(entry + 24) >> 16, 117)
            elif state == 2:
                self.assertEqual(r.rd(vehicle + 60), 4 if elapsed > 15 else 2)
                self.assertEqual(r.rf(vehicle + 96, 1), (0.0 if elapsed > 15 else elapsed + 0.25,))
            return memory(r, vehicle, 132), r.trace, memory(r, AUDIO, 216)

        for state, elapsed, speed in [(0, 0, 1.5), (4, 3, 2.5), (2, 15, 0), (2, 15.25, 0)]:
            for code, live in [(8, True), (2, True), (8, False)]:
                with self.subTest(state=state, elapsed=elapsed, code=code, live=live):
                    self.check('sound_Moh3SoundEvent', run)

    def test_vocal_priority_and_gates(self):
        def run(r):
            pool = addr('s_soundEntries')
            r.wr(OBJ, EVENT)
            r.wr(EVENT, OTHER)
            r.slot(OTHER, 40, lambda: EVENT)
            r.wr(OBJ + 60, state, 1)
            r.wr(addr('s_iNumAIState'), 15)
            r.wr(addr('s_iNumVoiceType'), 2)
            r.wr(addr('g_SoundMan') + 0x85f4, 0)
            r.wr(AUDIO + 168, 35 << 16, 64)
            r.at('GetVocalTypePlaying__C11NPCVocalManPCv', lambda: playing)
            r.at('Clear__14SoundEntryPool', lambda: pointers(r, pool, []))
            r.at('sprintf', lambda: 0)
            r.at('GetSoundEntries__18AiVocalsSoundEventRb', lambda: pointers(r, pool, [AUDIO]))
            r.at('SetEmitter__10SoundEntryPC12SoundEmitter', lambda: None)
            r.at('AddSounds__13SoundScheduleRC14SoundEntryPool', lambda: 7)
            r.at('AddObserver__8ISubjectP9IObserver', lambda: None)
            r.at('_._9IObserver', lambda: None)

            def add():
                voice, recent = r.rr(4), r.rr(5)
                self.assertEqual((r.rd(voice + 20), r.rd(voice + 24)), (EVENT, 7))
                self.assertEqual((r.rd(recent), r.rd(recent + 4)), (35, 64))
                self.assertEqual(r.rd(voice + 32), kind)
                self.assertAlmostEqual(r.rf(voice + 28, 1)[0], 299.7 if kind == 1 else 0, places=3)
                self.assertAlmostEqual(r.rf(recent + 8, 1)[0],
                                       1798.2 if kind == 1 and state != 13 else 299.7, places=3)
                r.tracecall('add', memory(r, voice + 20, 20), memory(r, recent, 12))

            r.at('AddOrReplaceVocal__11NPCVocalManRC12NPCVocalDataP17RecentSoundRecord', add)
            result = r.call('SendEvent__18AiVocalsSoundEvent', OBJ)
            self.assertEqual(result, 7 if kind else 0)
            self.assertEqual(len(r.trace), int(bool(kind)))
            return r.trace, memory(r, AUDIO, 216)

        for state, playing, kind in [(0, 3, 0), (0, 1, 2), (1, 3, 4), (2, 0, 1),
                                     (13, 0, 1), (13, 2, 0), (15, 0, 0)]:
            with self.subTest(state=state, playing=playing):
                self.check('sound_Moh3SoundEvent', run)
