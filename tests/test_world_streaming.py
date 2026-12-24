"""Isolated GR8E69 world streaming routines with stubbed external calls."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

WORLD, NODE, DATA, TEMP, OTHER, VT = [0x10100000 + i * 0x10000 for i in range(6)]

REQ = NODE + 8
CANCEL_NOW = 'CancelRequestImmediately__12CWorldObjectGQ23dwit9list_iter1ZQ212CWorldObject8SRequest'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class WorldStreaming(unittest.TestCase):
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
        self.assertEqual(case(Run()), case(Run(path)))

    def test_chunk_callbacks(self):
        def run(r):
            name = 'ReadChunkCallback' + kind + '__FiiPv'
            r.wr(WORLD + 132, NODE)
            r.wr(REQ + 4, state, 12, 34)
            r.wr(REQ + 20, cancelled)
            r.wr(REQ + 28, DATA + 256)
            r.wr(REQ + 36, 512)
            r.wr(REQ + offset, DATA)
            if kind == 'RTC':
                r.wr(REQ + 56, 1, 1)
                r.at('GetFileSize__C8CRtcFile', lambda: r.rd(r.rd(r.rr(3)) + 4))
            r.wr(DATA + 4, 1024)
            r.wf(WORLD + 312, 0.5)
            trace(r, 'FILESYS_completeop', 1, count)
            trace(r, 'FILESYS_read', 6, 55)
            trace(r, 'FILESYS_callbackop', 2)
            trace(r, 'FILESYS_close', 3, 66)
            r.call(name, 9, status, WORLD)
            done = count if status == 1 else 0
            expected = []
            file, op, after = 12, 34, state
            if status == 1:
                expected.append(('FILESYS_completeop', 34))
                op = 0
                if done + 256 >= 1024:
                    file, op, after = 0, 66, state + 1
                    expected.append(('FILESYS_close', 12, 100, 0))
                elif not cancelled:
                    op = 55
                    expected.extend([('FILESYS_read', 12, 512 + done, DATA + 256 + done, 65536, 100, WORLD),
                                     ('FILESYS_callbackop', 55, addr(name))])
            self.assertEqual(r.trace, expected)
            self.assertEqual((r.rd(REQ + 4), r.rd(REQ + 8), r.rd(REQ + 12)), (after, file, op))
            self.assertEqual((r.rd(REQ + 28), r.rd(REQ + 36)), (DATA + 256 + done, 512 + done))
            self.assertEqual(r.rf(WORLD + 312, 1), (0.5 + done / 1024,))
            return r.trace, memory(r, REQ, 68)

        for kind, state, offset in [('CPT', 5, 44), ('RTC', 10, 52), ('CDB', 16, 48)]:
            for status, count, cancelled in [(0, 256, 0), (1, 256, 0), (1, 256, 1),
                                              (1, 768, 0), (1, 896, 1)]:
                with self.subTest(kind=kind, status=status, count=count, cancelled=cancelled):
                    self.check('scene_WorldObjectRead', run)

    def test_atomic_cancel(self):
        def run(r):
            r.wr(REQ + 4, state, 0, op)
            trace(r, 'FILESYS_opstatus', 1, status)
            trace(r, 'FILESYS_completeop', 1, 84)
            trace(r, 'FILESYS_cancelop', 1)
            trace(r, 'FILESYS_close', 3, 67)
            result = r.call('AtomicCancelRequest__FiPv', 0, REQ)
            self.assertEqual((result, r.rd(REQ + 8), r.rd(REQ + 12)), (0, 0, remaining))
            self.assertEqual([step[0][8:] for step in r.trace], calls)
            return r.trace, memory(r, REQ, 68)

        for state, op, status, remaining, calls in [
            (3, 0, 0, 0, []), (3, 42, 1, 67, ['opstatus', 'completeop', 'close']),
            (8, 43, 0, 43, ['opstatus', 'cancelop']), (14, 44, -1, 0, ['opstatus', 'completeop']),
            (5, 45, 1, 45, ['cancelop']),
        ]:
            with self.subTest(state=state, status=status):
                self.check('scene_WorldObjectCancel', run)

    def test_cancel_request(self):
        def run(r):
            r.wr(REQ + 4, 5, file, op)
            r.wr(REQ + 20, already)
            trace(r, 'FILESYS_atomic', 4)
            trace(r, 'FILESYS_close', 3, 64)
            r.at('DebugMsg__FPCce', lambda: r.tracecall('duplicate'))
            r.call('CancelRequest__12CWorldObjectRQ212CWorldObject8SRequest', WORLD, REQ)
            self.assertEqual((r.rd(REQ + 4), r.rd(REQ + 20)), (state, 1))
            self.assertEqual([call[0] for call in r.trace], events)
            return r.trace, memory(r, REQ, 68)

        for already, file, op, state, events in [
            (0, 13, 18, 19, ['FILESYS_atomic']), (0, 0, 0, 20, []),
            (0, 13, 0, 19, ['FILESYS_close']), (1, 13, 18, 5, ['duplicate']),
        ]:
            with self.subTest(already=already, file=file, op=op):
                self.check('scene_WorldObjectCancel', run)

    def test_cancel_immediately(self):
        def run(r):
            # The request and the optional compartment are each the sole item of a list.
            r.wr(WORLD + 112, 1, 4, NODE, 0, NODE, NODE)
            r.wr(NODE, WORLD + 128, WORLD + 128)
            r.wr(TEMP, NODE)
            r.wr(REQ + 8, 12, 34)
            r.wr(REQ + 20, already, DATA if loaded else 0)
            if loaded:
                r.wr(REQ + 40, OTHER)
                r.wr(OTHER, VT)
                r.wr(WORLD + 72, 1)
                r.wr(WORLD + 80, 1, 4, TEMP + 16, 0, TEMP + 16, TEMP + 16)
                r.wr(TEMP + 16, WORLD + 96, WORLD + 96, OTHER)
                r.wr(addr('g_cmpFactory') + 12, 1)
                r.slot(VT, 16, lambda: r.tracecall('destroy', r.rr(3), r.rr(4)))
            r.at('DebugMsg__FPCce', lambda: r.tracecall('message', r.text(r.rr(3))))
            for name, count in [('FILESYS_atomic', 4), ('FILESYS_waitop', 1), ('FILESYS_completeop', 1),
                                ('FILESYS_closesync', 2), ('_._8CRtcFile', 2)]:
                trace(r, name, count)
            r.call(CANCEL_NOW, WORLD, TEMP)
            events = ['message'] + ([] if already else ['FILESYS_atomic'])
            events.extend(['FILESYS_waitop', 'FILESYS_completeop', 'FILESYS_closesync'])
            if loaded:
                events.append('destroy')
                self.assertEqual((r.rd(WORLD + 80), r.rd(WORLD + 92)), (0, TEMP + 16))
                self.assertEqual((r.rd(WORLD + 72), r.rd(WORLD + 60)), (0, DATA))
                self.assertEqual(r.rd(addr('g_cmpFactory') + 4), OTHER)
            self.assertEqual([call[0] for call in r.trace], [*events, '_._8CRtcFile'])
            self.assertEqual((r.rd(WORLD + 112), r.rd(WORLD + 124)), (0, NODE))
            self.assertEqual(r.rd(WORLD + 132), WORLD + 128)
            return r.trace, memory(r, WORLD, 224), memory(r, NODE, 76)

        for already, loaded in [(0, 0), (0, 1), (1, 1)]:
            with self.subTest(already=already, loaded=loaded):
                self.check('scene_WorldObjectCancel', run)

    def test_acquire(self):
        def run(r):
            r.wr(WORLD + 320, shared)
            r.wr(WORLD + 316, 9)
            r.wr(WORLD + 112, 1, capacity, NODE, 0, NODE, NODE)
            r.wr(NODE, WORLD + 128, WORLD + 128, queued)
            r.wr(WORLD + 96, TEMP, TEMP)
            r.wr(TEMP, WORLD + 96, WORLD + 96, OTHER)
            r.wr(OTHER + 160, 57)
            r.wr(DATA, 10, 11, 12, 13)
            trace(r, 'LoadShared__12CCompartment')
            trace(r, 'SetCurrentCompartmentID__13CGameSettingsUii', 3)
            trace(r, 'CancelRequest__12CWorldObjectRQ212CWorldObject8SRequest', 2)
            r.at(CANCEL_NOW, lambda: r.tracecall('immediate', r.rd(r.rr(4))))
            r.at('GetCompartment__12CWorldObjecti', lambda: OTHER if r.rr(4) == 10 else 0)
            r.at('StartLoadingCompartment__12CWorldObjecti', lambda: r.tracecall('start', r.rr(4)))
            r.at('BSSendMessage__FUsP8BSObjectP13TriggerObjectT1Pv',
                 lambda: r.tracecall('event', r.rr(3), r.rr(7)))
            r.call('Acquire__12CWorldObjectRCQ212CWorldObject11SAcquireSetbT2', WORLD, DATA, reset, notify)
            self.assertEqual((r.rd(WORLD + 320), r.rd(WORLD + 316)), (1, 0 if reset else 9))
            self.assertEqual(r.rd(OTHER + 184), 1)
            self.assertEqual(('event', 50, 11) in r.trace, queued != 11 or bool(notify))
            self.assertEqual(('start', 11) in r.trace, queued != 11)
            self.assertIn(('event', 51, 57), r.trace)
            self.assertEqual(('immediate', NODE) in r.trace, queued == 99 and capacity == 1)
            return r.trace, memory(r, WORLD + 312, 12)

        for shared, reset, notify, queued, capacity in [
            (0, 1, 0, 11, 4), (1, 0, 1, 11, 4), (1, 1, 0, 99, 4), (1, 0, 0, 99, 1),
        ]:
            with self.subTest(shared=shared, queued=queued, capacity=capacity):
                self.check('scene_WorldObjectAcquire', run)

    def test_start_loading(self):
        def run(r):
            r.wr(WORLD + 112, 0, 4, NODE, NODE, WORLD + 128, WORLD + 128)
            r.wr(WORLD + 316, 2)
            r.u.mem_write(NODE + 8, b'\x7f' * 68)
            r.at('_._8CRtcFile', lambda: r.tracecall('release', r.rr(4)))
            r.call('StartLoadingCompartment__12CWorldObjecti', WORLD, 17)
            self.assertEqual(r.trace, [('release', 2)])
            self.assertEqual((r.rd(WORLD + 112), r.rd(WORLD + 316)), (1, 3))
            self.assertEqual((r.rd(WORLD + 128), r.rd(WORLD + 132)), (NODE, NODE))
            self.assertEqual((r.rd(REQ), memory(r, REQ + 4, 64)), (17, bytes(64)))
            return memory(r, WORLD, 320), memory(r, NODE, 76)

        self.check('scene_WorldObjectStartLoading', run)

    def test_release_all(self):
        def run(r):
            r.wr(WORLD + 72, 1)
            r.wr(WORLD + 80, 1, 4, NODE, 0, NODE, NODE)
            r.wr(NODE, WORLD + 96, WORLD + 96, OTHER)
            r.wr(OTHER, VT)
            r.wr(OTHER + 164, DATA)
            r.wr(WORLD + 128, WORLD + 128, WORLD + 128)
            r.wr(addr('g_cmpFactory') + 12, 1)
            r.slot(VT, 16, lambda: r.tracecall('destroy', r.rr(3), r.rr(4)))
            r.slot(VT, 136, lambda: TEMP + r.rr(4) * 16 if detail or not r.rr(4) else 0)
            r.at('RemoveSubVolume__12CWorldVolumeRC10CCDBObject',
                 lambda: r.tracecall('remove', r.rr(3), r.rr(4)))
            r.call('ReleaseAll__12CWorldObject', WORLD)
            expected = [('remove', WORLD + 208, TEMP)]
            if detail:
                expected.append(('remove', WORLD + 208, TEMP + 80))
            self.assertEqual(r.trace, [*expected, ('destroy', OTHER, 2)])
            self.assertEqual((r.rd(WORLD + 80), r.rd(WORLD + 92)), (0, NODE))
            self.assertEqual((r.rd(WORLD + 60), r.rd(WORLD + 72)), (DATA, 0))
            self.assertEqual(r.rd(addr('g_cmpFactory') + 4), OTHER)
            return r.trace, memory(r, WORLD, 224), memory(r, NODE, 12)

        for detail in (False, True):
            self.check('scene_WorldObjectRelease', run)

    def test_begin_update(self):
        def run(r):
            r.wr(WORLD + 112, streaming)
            r.wr(WORLD + 96, NODE, NODE)
            r.wr(NODE, WORLD + 96, WORLD + 96, OTHER)
            r.wr(OTHER, VT)
            r.wr(TEMP, VT)
            r.wr(WORLD + 32, DATA, DATA + 12, DATA + 24, DATA + 36)
            r.slot(VT, 40, lambda: r.tracecall('update', r.rr(3), r.fr(1)))
            r.at('GetShared__12CCompartment', lambda: TEMP)
            r.at('ServiceDataStreamer__12CWorldObjectf', lambda: r.tracecall('stream', r.fr(1)))

            def extents():
                r.wf(r.rr(4), 1, 2, 3)
                r.wf(r.rr(5), 4, 5, 6)

            r.at('GetExtents__C12CWorldVolumeR8CVector3T1', extents)
            r.fw(1, 1.5)
            r.call('BeginUpdate__12CWorldObjectf', WORLD)
            expected = [('stream', 1.5)] if streaming else []
            self.assertEqual(r.trace, [*expected, ('update', TEMP, 1.5), ('update', OTHER, 1.5)])
            self.assertEqual([r.rf(DATA + 12 * i + 8, 1)[0] for i in range(4)], [1, 4, 2, 5])
            return r.trace, memory(r, DATA, 48)

        for streaming in (0, 1):
            self.check('scene_WorldObjectUpdate', run)

    def test_service_empty_queue(self):
        def run(r):
            r.u.mem_write(WORLD, b'\xa5' * 512)
            r.wr(WORLD + 112, 0)
            r.wr(WORLD + 128, WORLD + 128, WORLD + 128)
            before = memory(r, WORLD, 512)
            r.fw(1, 0.016)
            r.call('ServiceDataStreamer__12CWorldObjectf', WORLD)
            self.assertEqual(r.trace, [])
            self.assertEqual(memory(r, WORLD, 512), before)
            return r.trace, memory(r, WORLD, 512)

        self.check('scene_WorldObjectStream', run)

    def test_service_reads_and_installs_compartment(self):
        def run(r):
            # Use a deliberately unaligned block and a separate optional RTC
            # buffer. The CDB must start after the CPT in each case.
            block, archive = DATA + 4, DATA + 0x1000
            cpt, cdb = DATA + 128, DATA + 176
            r.wr(WORLD + 60, block, 0, 2, 0)
            r.wr(WORLD + 80, 0, 4, TEMP, TEMP, WORLD + 96, WORLD + 96)
            r.wr(WORLD + 112, 1, 4, NODE, 0, NODE, NODE)
            r.wr(WORLD + 324, archive if separate else 0)
            r.wr(NODE, WORLD + 128, WORLD + 128, 7)
            r.wr(addr('g_cmpFactory') + 4, OTHER, 4, 0)
            r.wr(OTHER, 0)
            for i, suffix in enumerate(('Cpt', 'Cdb', 'Rtc')):
                def filename(suffix=suffix):
                    r.tracecall('path', suffix, r.rr(3), r.rr(5))
                    r.cstring(r.rr(4), suffix)

                r.wr(addr('_12CWorldObject.Get' + suffix + 'Filename'),
                     r.callback(0x80001300 + i * 4, filename))

            def open_file():
                r.tracecall('open', r.text(r.rr(3)), r.rr(4), r.rr(5), r.rr(6))
                return 31

            def archive_buffer():
                r.tracecall('buffer', r.rr(3), r.rr(4), r.rr(5))
                r.wr(r.rr(3), r.rr(4), 1, 1)

            def construct():
                r.tracecall('construct', r.rr(3))
                r.wr(r.rr(3), VT)
                return r.rr(3)

            handles = iter([11, 0, 12 if rtc else 0] + ([0] if rtc else []) + [13, 0])
            r.at('FILESYS_open', open_file)
            r.at('FILESYS_opstatus', lambda: int(ready))
            r.at('FILESYS_completeop', lambda: next(handles))
            trace(r, 'FILESYS_read', 6, 41)
            trace(r, 'FILESYS_callbackop', 2)
            r.at('SetArchiveBuffer__8CRtcFilePcPFPv_v', archive_buffer)
            trace(r, 'Dearchive__8CRtcFile')
            r.at('__12CCompartment', construct)
            trace(r, 'Init__12CCompartmentiPcP9CPTHeaderP3CDBP8CRtcFile', 6)
            trace(r, 'InitCDB__12CCompartmentiPcP3CDB', 4)
            r.slot(VT, 136, lambda: OTHER + 64 if r.rr(4) == 0 else OTHER + 112 if detail else 0)
            trace(r, 'AddSubVolume__12CWorldVolumeRC10CCDBObject', 2)
            trace(r, '_._8CRtcFile', 2)

            def service(state):
                r.fw(1, 0.016)
                r.call('ServiceDataStreamer__12CWorldObjectf', WORLD)
                self.assertEqual(r.rd(REQ + 4), state)

            # A pending open and a callback-owned read must both yield.
            ready = False
            service(3)
            ready = True
            service(5)
            service(5)
            self.assertEqual(r.rd(REQ + 44), cpt)
            # Simulate each read callback posting its pending close.
            r.wr(REQ + 4, 6, 0, 42)
            r.wr(REQ + 28, cpt + 35)
            if rtc:
                service(10)
                self.assertEqual(r.rd(REQ + 28), archive if separate else cpt + 35)
                r.wr(REQ + 4, 11, 0, 43)
            service(16)
            self.assertEqual((r.rd(REQ + 40), r.rd(REQ + 48)), (OTHER, cdb))
            r.wr(REQ + 4, 17, 0, 44)
            service(18)
            self.assertEqual((r.rd(WORLD + 112), r.rd(WORLD + 80), r.rd(TEMP + 8)), (0, 1, OTHER))
            self.assertEqual([event[1] for event in r.trace if event[0] == 'open'],
                             ['Cpt', 'Rtc', 'Cdb'])
            callbacks = ['CPT'] + (['RTC'] if rtc else []) + ['CDB']
            self.assertEqual([event[2] for event in r.trace if event[0] == 'FILESYS_callbackop'],
                             [addr('ReadChunkCallback' + name + '__FiiPv') for name in callbacks])
            self.assertEqual(sum(event[0].startswith('AddSubVolume') for event in r.trace), 1 + detail)
            return r.trace, memory(r, WORLD, 328), memory(r, NODE, 76)

        for rtc, separate, detail in [(False, False, False), (True, False, True), (True, True, False)]:
            with self.subTest(rtc=rtc, separate=separate, detail=detail):
                self.check('scene_WorldObjectStream', run)

    def test_service_wait_recycle_and_cancel(self):
        def run(r):
            r.wr(WORLD + 68, 1, 1)
            r.wr(WORLD + 80, 1, 4, TEMP, 0, TEMP, TEMP)
            r.wr(TEMP, WORLD + 96, WORLD + 96, OTHER)
            r.wr(WORLD + 112, 1, 4, NODE, 0, NODE, NODE)
            r.wr(NODE, WORLD + 128, WORLD + 128, 7)
            r.wr(OTHER, VT)
            r.wr(OTHER + 164, DATA)
            r.wr(OTHER + 180, 1, 0)
            r.wr(addr('g_cmpFactory') + 12, 1)
            r.at('DebugMsg__FPCce', lambda: r.tracecall('wait', r.text(r.rr(3))))
            r.slot(VT, 16, lambda: r.tracecall('destroy', r.rr(3)))
            r.slot(VT, 136, lambda: OTHER + 64 if r.rr(4) == 0 else 0)
            trace(r, 'RemoveSubVolume__12CWorldVolumeRC10CCDBObject', 2)
            trace(r, 'FILESYS_opstatus', 1, 1)
            trace(r, 'FILESYS_completeop', 1)
            trace(r, 'FILESYS_close', 3, 53)
            trace(r, '_._8CRtcFile', 2)
            name = 'ServiceDataStreamer__12CWorldObjectf'
            r.call(name, WORLD)
            self.assertEqual(r.trace, [('wait', '** Waiting for a compartment slot! **')])
            r.wr(OTHER + 184, 1)
            r.call(name, WORLD)
            self.assertEqual((r.rd(REQ + 4), r.rd(REQ + 24), r.rd(OTHER + 180)), (1, DATA, 0))
            if resume:
                # The next service pass destroys the old compartment before
                # opening the CPT in the recycled block.
                r.wr(addr('_12CWorldObject.GetCptFilename'),
                     r.callback(0x80001300, lambda: r.cstring(r.rr(4), 'recycled')))
                r.at('FILESYS_open', lambda: 31 if r.text(r.rr(3)) == 'recycled' else 0)
                trace(r, 'FILESYS_opstatus', 1, 0)
                r.call(name, WORLD)
                self.assertEqual((r.rd(REQ + 4), r.rd(REQ + 12), r.rd(REQ + 40)), (3, 31, 0))
                self.assertEqual(r.rd(WORLD + 80), 0)
                trace(r, 'FILESYS_opstatus', 1, 1)
            r.wr(REQ + 4, 19, 17, 42)
            r.call(name, WORLD)
            self.assertEqual((r.rd(REQ + 4), r.rd(REQ + 8), r.rd(REQ + 12)), (19, 0, 53))
            r.call(name, WORLD)
            self.assertEqual((r.rd(WORLD + 112), r.rd(WORLD + 80), r.rd(WORLD + 60)), (0, 0, DATA))
            self.assertEqual(r.rd(addr('g_cmpFactory') + 4), OTHER)
            return r.trace, memory(r, WORLD, 328), memory(r, NODE, 76)

        for resume in [False, True]:
            with self.subTest(resume=resume):
                self.check('scene_WorldObjectStream', run)
