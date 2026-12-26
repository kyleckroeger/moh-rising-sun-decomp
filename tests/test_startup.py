"""Isolated PowerPC checks for render registration and sound event lifecycles.

The native fragments run against the pinned executable. GX, DWI allocation
and schedule removal are stubs. No renderer or mixer is started.
"""
import json
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_audio_scheduling import pointers
from test_sound_controls import Run, addr, memory, native, trace

CONFIG = Path(__file__).resolve().parents[1] / 'config/GR8E69'
OBJ, DATA, POOL = 0x10100000, 0x10110000, 0x10120000
NPC = '_17GunshotSoundEvent.s_npcActiveGunshots'
PLAYER = '_17GunshotSoundEvent.s_playerActiveGunshots'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class Startup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def run_unit(self, unit):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build the linked units first')
        return Run(path)

    def test_materials_prepend_draw_and_field_tables(self):
        head = addr('_12EAGLInternal.gpRenderMethodList')
        manifests = []
        for path in sorted(CONFIG.glob('eagl_*.json')):
            unit = json.loads(path.read_text())
            name = Path(unit.get('original_file', '')).stem
            draw = [f for f in unit['functions'] if f['name'] == f'Render{name}__FPQ24EAGL7GeoPrim']
            if draw:
                manifests.append((unit, name, draw[0]))
        self.assertEqual(len(manifests), 25)
        for unit, name, draw in manifests:
            with self.subTest(unit=unit['id']):
                r = self.run_unit(unit['id'])
                sections = {s['name']: int(s['address'], 16) for s in unit['sections']}
                wrapper = unit['functions'][-1]
                self.assertEqual(r.rd(sections['.ctors']), int(wrapper['address'], 16))
                r.wr(head, OBJ)
                r.call(wrapper['name'])
                record = sections['.bss']
                self.assertEqual(r.rd(head), record)
                self.assertEqual(r.rd(record), int(draw['address'], 16))
                for offset, field in ((4, '_FieldNames'), (8, '_FieldSizes')):
                    self.assertEqual(r.rd(record + offset), addr(name + field))
                self.assertEqual(r.text(r.rd(record + 12)), name)
                self.assertEqual(r.rd(record + 16), OBJ)

    def test_vertex_array_cache_and_advance_order(self):
        arrays = addr('_Q24EAGL12RenderMethod.gVertexArrays')
        strides = addr('_Q24EAGL12RenderMethod.gVertexStrides')
        r = self.run_unit('eagl_rendermethod')
        trace(r, 'GXSetArray', 3)
        r.call('SetArray__Q24EAGL12RenderMethod7_GXAttrPvUc', 12, OBJ, 19)
        self.assertEqual(r.trace, [('GXSetArray', 12, OBJ, 19)])
        self.assertEqual((r.rd(arrays + 48), memory(r, strides + 12, 1)), (OBJ, b'\x13'))

        order = [9, 10, 11, 13, 12, *range(14, 21)]
        for mask, count in ((0, 4), (0x3fffff, 3), (0x202200, -2), (0x4000, 0)):
            with self.subTest(mask=mask, count=count):
                r = self.run_unit('eagl_rendermethod')
                r.wr(arrays, *([OBJ] * 26))
                r.u.mem_write(strides, bytes(range(26)))
                trace(r, 'GXSetArray', 3)
                r.at('GetCurrentVertex__Q24EAGL21GeoPrimStateExtensionRUiT1',
                     lambda: r.wr(r.rr(3), mask))
                r.call('IncrementArrays__Q24EAGL12RenderMethodi', count)
                # The position and normal bits are followed by a gap before CLR0.
                enabled = [i for i in order if mask & (1 << (i if i < 11 else i + 1))]
                self.assertEqual(r.trace, [('GXSetArray', i, OBJ + count * i, i) for i in enabled])
                for i in range(26):
                    self.assertEqual(r.rd(arrays + i * 4), OBJ + (count * i if i in enabled else 0))

    def test_model_scale_overwrites_matrix(self):
        r = self.run_unit('eagl_rendermethod')
        scale = addr('_12EAGLInternal.ModelScale')
        r.u.mem_write(scale, b'\xff' * 64)
        r.wf(OBJ, 2, -3, 4, 5)
        r.wf(DATA, -8, 9, 10, 11)
        r.call('ModelSetScale__12EAGLInternalRC6COORD4T1', OBJ, DATA)
        self.assertEqual(r.rf(scale, 16), (2, 0, 0, -8, 0, -3, 0, 9, 0, 0, 4, 10, 0, 0, 0, 1))

    def test_event_pools_clear_grow_and_reuse(self):
        unit = 'sound_Moh3SoundEvent'
        for event, names, limits in [
                ('21ScriptSoundAliasEvent', ['s_entries'], [16]),
                ('27ScriptDialogSoundAliasEvent', ['s_entries'], [16]),
                ('17GunshotSoundEvent', ['s_npcActiveGunshots', 's_playerActiveGunshots'], [6, 6]),
                ('20ProjImpactSoundEvent', ['s_activeProjImpacts'], [3]),
                ('23AmbientStreamSoundEvent', ['s_entries', 's_ActiveAmbiences'], [16, 2]),
                ('21VehicleMvmtSoundEvent', ['s_entries'], [16])]:
            lists = [addr(f'_{event}.{name}') for name in names]
            for capacity, owned in [(0, True), (1, True), (1, False), (20, True)]:
                with self.subTest(event=event, capacity=capacity, owned=owned):
                    r = self.run_unit(unit)
                    allocations = []

                    def allocate():
                        result = POOL + len(allocations) * 512
                        allocations.append((r.text(r.rr(3)), r.rr(4), r.rr(5), r.rr(6)))
                        return result

                    r.at('DWI_allocalign', allocate)
                    trace(r, 'DWI_free', 1)
                    for i, base in enumerate(lists):
                        old = DATA + i * 512 if capacity else 0
                        sentinel = base + 16
                        r.wr(base, int(bool(old)), capacity, old, old + 12 if capacity > 1 else 0,
                             old or sentinel, old or sentinel, 0, owned)
                        if old:
                            r.wr(old, sentinel, sentinel, 47)
                        for j in range(1, capacity):
                            following = old + (j + 1) * 12 if j + 1 < capacity else 0
                            r.wr(old + j * 12, 0, following)
                    r.call('InitStaticData__' + event)
                    self.assertEqual(allocations, [('source/tl/dwi_memory.h:56', n * 12, 16, 1024)
                                                   for n in limits if n > capacity])
                    self.assertEqual(r.trace, [('DWI_free', DATA + i * 512 if capacity else 0)
                                               for i, n in enumerate(limits) if owned and n > capacity])
                    for i, (base, limit) in enumerate(zip(lists, limits)):
                        self.assertEqual((r.rd(base), r.rd(base + 4)), (0, max(capacity, limit)))
                        self.assertEqual((r.rd(base + 16), r.rd(base + 20)), (base + 16,) * 2)
                        pool = (POOL if limit > capacity else DATA) + i * 512
                        self.assertEqual(r.rd(base + 8), pool)
                        node = r.rd(base + 12)
                        for j in range(max(capacity, limit)):
                            self.assertEqual(node, pool + j * 12)
                            node = r.rd(node + 4)
                        self.assertEqual(node, 0)

    def test_gunshot_priority_and_callback(self):
        for event, code in [(5, None), (6, None), (7, None), (5, 1), (5, 2), (6, 2), (7, 2)]:
            with self.subTest(event=event, code=code):
                r = self.run_unit('sound_Moh3SoundEvent')
                pointers(r, addr(NPC), [5], DATA)
                pointers(r, addr(PLAYER), [5, 6], POOL)
                remove = 'RemoveSound__13SoundScheduleUi'
                trace(r, remove, 2)
                if code is None:
                    result = r.call('EndEvent__17GunshotSoundEventUi', OBJ, event)
                    self.assertEqual(result, int(event == 7))
                else:
                    r.wr(OBJ + 0x78, event)
                    r.call('NotifyCallback__17GunshotSoundEventP10SoundEntry16SoundCBEventCode', OBJ, code)
                self.assertEqual(r.trace, [(remove, addr('g_SoundMan') + 0x837c, event)]
                                 if code is None and event != 7 else [])
                self.assertEqual(r.rd(addr(NPC)), 1 - (event == 5 and code != 1))
                self.assertEqual(r.rd(addr(PLAYER)), 2 - (event == 6 and code != 1))

    def test_whiz_assignment_and_construction(self):
        r = self.run_unit('sound_Moh3SoundEvent')
        r.u.mem_write(OBJ, bytes([0xAA]) * 84)
        r.u.mem_write(DATA, bytes(range(84)))
        self.assertEqual(r.call('__as__16WhizBySoundEventRC16WhizBySoundEvent', OBJ, DATA), OBJ)
        self.assertEqual(memory(r, OBJ, 84), bytes([0xAA]) * 60 + bytes(range(60, 84)))
        r.call('__16WhizBySoundEventRC16WhizBySoundEvent', OBJ, DATA)
        self.assertEqual(memory(r, OBJ, 32), bytes(range(32)))
        self.assertEqual(memory(r, OBJ + 36, 48), bytes(range(36, 84)))

    def test_reload_fields(self):
        r = self.run_unit('sound_Moh3SoundEvent')
        r.wr(DATA, 75, 231, 19, -37)
        r.call('__16ReloadSoundEventPC17AEMS_RELOADEVENT1', OBJ, DATA)
        self.assertEqual((r.rd(OBJ + 0x30), r.rd(OBJ + 0x24), r.rf(OBJ + 0x28, 1)),
                         (231, 19, (-37.0,)))
