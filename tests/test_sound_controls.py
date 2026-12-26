"""Isolated original/native PowerPC checks for sound controls.

Requires the pinned game, both local builds and Unicorn. Callees that would
use the mixer, random number generator or file system are deterministic stubs.
"""
import struct
import unittest
from itertools import product
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

ROOT = Path(__file__).resolve().parents[1]
OBJ, DATA, OTHER, VTABLE = [0x10100000 + n * 0x10000 for n in range(4)]
CRC = 0x1234ABCD


def native(unit):
    if (ROOT / 'config/GR8E69/comparisons' / (unit + '.json')).exists():
        return ROOT / 'build/comparisons' / ('compare_' + unit)
    return ROOT / 'build/reconstruction/units' / unit


def addr(name):
    return ppc.symbols[name]['address']


def memory(r, ptr, size):
    return bytes(r.u.mem_read(ptr, size))


def trace(r, name, count=0, result=0):
    def call():
        r.tracecall(name, *(r.rr(i) for i in range(3, 3 + count)))
        return result

    r.at(name, call)


def system(r, case):
    init, device, count = case
    r.wr(addr('_3Snd.outputmode'), device)
    r.wr(addr('_3Snd.pheap'), DATA)
    r.wr(addr('_3Snd.heapsize'), 8192)

    def get():
        r.tracecall('get')
        r.u.mem_write(r.rr(3), bytes(range(212)))
        return -1

    r.at('SNDSYS_getopts', get)
    r.at('SNDSYS_setopts', lambda: r.tracecall('set', memory(r, r.rr(3), 212)))
    trace(r, 'SNDSYSI_init', 3, -9)
    if init:
        result = r.call('Init__Q23Snd6Systemi', count)
    else:
        result = r.call('SetVoices__Q23Snd6SystemQ23Snd6Devicei', device, count)
    return result, r.trace


def path_status(r, case):
    branch, handle = case
    track = addr('pathxinfo') + 64
    r.wr(track, -1 if branch == 'absent' else 3, handle, 88, -1 if branch == 'patch' else 31)
    r.u.mem_write(track + 26, bytes([branch in ('bank', 'patch', 'info_error', 'time_error')]))
    r.wr(DATA, 0xDEAD, 0xBEEF)
    trace(r, 'SNDSYS_entercritical')
    trace(r, 'SNDSYS_leavecritical')
    trace(r, 'SNDtimeremaining', 1, -3 if branch == 'time_error' else 23)

    def info():
        r.tracecall('patchinfo', r.rr(3), r.rr(4))
        r.u.mem_write(r.rr(5), struct.pack('>H', 22050))
        r.wr(r.rr(7), 33076)
        return -5 if branch == 'info_error' else 0

    def status():
        r.tracecall('status', r.rr(3))
        r.wr(r.rr(4), 1, 17, 2, 3)
        return -4 if branch == 'status_error' else 0

    def request():
        r.tracecall('request', r.rr(3))
        r.wr(r.rr(4), 6, 300, 70, 1)
        return -9 if branch == 'request_error' else 0

    r.at('SNDBANK_patchinfo', info)
    r.at('SNDSTRM_status', status)
    r.at('SNDSTRM_requeststatus', request)
    result = r.call('PATHX_status', 1, DATA, DATA + 4)
    return result, r.rd(DATA), r.rd(DATA + 4), r.trace


def userdata(r, case):
    disabled, kind, tags = case
    r.wr(addr('g_bDisableSound'), disabled)
    r.wr(addr('g_objSound'), OTHER)
    r.wr(OBJ, kind, DATA if tags else 0, len(tags) * 12, 99)
    for i, tag in enumerate(tags):
        r.u.mem_write(DATA + 12 * i, struct.pack('>4sIHH', tag, 12, 0, 0x8001 + i))
    if tags == [b'SPIL']:
        r.u.mem_write(DATA + 4, b'\x98\x76')
    trace(r, 'SetFaceAnimationState__14CSoldierObjectUsi', 3)
    r.call('_userdata_client__FP17SNDUSERDATACBINFO', OBJ)
    return r.trace, memory(r, DATA, 48)


def restart(r, case):
    multiplayer, paused = case
    r.wr(addr('g_bInMultiplayerMode'), multiplayer)
    r.wr(addr('g_hAmbientTrack'), 42)
    r.u.mem_write(addr('MusicPaused'), bytes([paused]))
    pause_field = addr('g_SoundMan') + 0x86FC
    r.wr(pause_field, 1)
    for name, count in [('MUSIC_Stop__Fv', 0), ('MUSIC_Start__Fiii', 3),
                        ('AmbientTrack_Select__Fi', 1), ('InitStaticData__14Moh3SoundEvent', 0),
                        ('SNDstopall', 0), ('Shutdown__13SoundSchedule', 1),
                        ('PurgeStreams__9cSoundMan', 1), ('Init__13SoundSchedule', 1),
                        ('MUSIC_Pause__Fb', 1)]:
        trace(r, name, count)

    def crc():
        r.tracecall('crc', r.text(r.rr(3)), r.rd(addr('g_hAmbientTrack')))
        return CRC

    r.at('GetStringCRC__FPCc', crc)
    r.call('SoundQuickRestart__Fv')
    return r.rd(addr('g_hAmbientTrack')), r.rd(pause_field), r.trace


def one_shot(r, case):
    action, disabled, state, bank, status = case
    r.string_stubs()
    names = ['g_OneShotLoadState', 'g_OneShotBankID', 'g_OneShotBankPendingID',
             'g_OneShotBankHandle', 'g_OneShotMemOffset']
    pending = addr('g_OneShotBankPendingName')
    r.cstring(pending, 'old.abk')
    r.wr(addr('g_bDisableSound'), disabled)
    for name, value in zip(names, [state, 7, bank, 11, 320]):
        r.wr(addr(name), value)

    def snapshot():
        return tuple(r.rd(addr(name)) for name in names), r.text(pending)

    def format_name():
        fmt = r.text(r.rr(4))
        path = fmt % tuple(r.rr(i) for i in range(5, 11))
        r.tracecall('format', path)
        r.cstring(r.rr(3), path)
        return len(path)

    def load():
        r.tracecall('load', r.rr(3), r.rr(4), r.text(r.rr(5)), r.rr(6), r.rr(7), r.rr(8), snapshot())
        r.wr(addr('g_OneShotMemOffset'), 999)
        return status

    r.at('sprintf', format_name)
    r.at('LoadAsyncSoundBank__7BankManiPcPviPFi_Pv', load)
    trace(r, 'GetAsyncLoadStatus__7BankMan', 1, status)
    trace(r, 'RemoveSoundBank__7BankMani', 2)
    if action == 'unload':
        trace(r, 'UpdateOneShotSoundStatus__Fv')
        r.call('SoundSync__Fv')
        r.call('UnLoadOneShotSound__Fv')
    else:
        r.at('UnLoadOneShotSound__Fv', lambda: r.tracecall('unload', snapshot()))
        if action == 'load':
            r.call('LoadOneShotSound__Fiii', bank, 4, 2)
        else:
            r.call('UpdateOneShotSoundStatus__Fv')
    return snapshot(), r.trace


def music(r, case):
    action, disabled, value, handle = case
    r.wr(addr('g_bDisableSound'), disabled)
    r.wr(addr('gMusicHandle'), handle)
    r.wr(addr('gMusicProjectID'), 0x82)
    r.wr(addr('gMusicCurEvent'), 30)
    r.wf(addr('g_musicVolume'), 0.75)
    r.u.mem_write(addr('MusicPaused'), b'\0')

    def clear():
        r.tracecall('clear', r.rr(3))
        r.wr(addr('gMusicHandle'), 0x99)

    r.at('PATH_clearallevents', clear)
    trace(r, 'PATH_event', 3, handle)
    for name in ['PATH_control', 'PATH_latency', 'PATH_pause', 'PATH_volume']:
        trace(r, name, 2)
    if action == 'fade':
        trace(r, 'PATH_fade', 3)
        r.fw(1, value)
        r.call('MUSIC_Fade__Ffi', 500)
        result = None
    elif action == 'volume':
        r.fw(1, value)
        result = r.call('MUSIC_SetVolume__Ff')
    elif action == 'pause':
        trace(r, 'PATH_stop', 1)
        result = r.call('MUSIC_Pause__Fb', value)
        r.call('MUSIC_Stop__Fv')
    else:
        result = r.call('MUSIC_' + action + '__Fi', value)
    return result, r.rd(addr('gMusicCurEvent')), memory(r, addr('MusicPaused'), 1), r.trace


def bus_row(r, case):
    minimum, maximum, columns, real_crc, real_offset = case
    r.u.mem_write(DATA, struct.pack('>hhbbb', 3, 127, minimum, maximum, 6))
    fields = [(0x93AA5F9D, 2, 0), (0xAFA760C4, 2, 2), (0x4598FA70, 1, 4),
              (0x7995C529, 0, 5), (0xA6F1530E, 1, 6), (real_crc, 5, real_offset)]
    for i in range(len(fields)):
        r.wr(OTHER + 12 * i, *fields[i])

    def clear():
        r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5))
        return r.rr(3)

    def random_time():
        r.tracecall('time', *(r.rr(i) for i in range(3, 7)))
        r.rw(4, 9)
        return 0

    def random_gain():
        r.tracecall('gain', r.fr(1), r.fr(2))
        r.fw(1, 0.375)

    def insert():
        r.tracecall('insert', r.rr(3), memory(r, r.rr(4), 24), r.rr(5))

    r.at('memset', clear)
    r.at('MathFunRandomI64__Fxx', random_time)
    r.at('MathFunRandomRealSigned__Fff', random_gain)
    r.at('InsertSoundBus__10cSoundBussP9BussEventi', insert)
    result = r.call('SetSoundBuss__10cSoundBussUiPUcP9ColumnMapi', OBJ, CRC, DATA, OTHER, columns)
    return result, r.trace


def bus_insert(r, case):
    index, duration = case
    r.u.mem_write(OBJ, b'\xa5' * 216)
    r.u.mem_write(DATA, bytes(range(24)))
    r.u.mem_write(DATA + 4, struct.pack('>h', duration))

    def copy():
        # The candidate inlines this copy. Compare its complete destination below.
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), r.rr(5)))
        return r.rr(3)

    r.at('memcpy', copy)
    r.call('InsertSoundBus__10cSoundBussP9BussEventi', OBJ, DATA, index)
    return memory(r, OBJ, 216), r.trace


def bus_entry(r, case):
    method, active, slot, current, clock, ready = case
    r.wr(OBJ + 196, active << 16, CRC, current << 16 | 3)
    r.wf(OBJ + 208, clock)
    for i in range(3):
        event = OBJ + 4 + 24 * i
        r.wr(event, 12, 10 << 16)
        r.wf(event + 12, 0.25 * (i + 1))
    if slot >= 0:
        r.wr(DATA + 0x2C + slot * 4, CRC)
    r.wf(DATA + 0x1C, 0.125, 0.75)
    r.wf(DATA + 0x7C, -0.125)
    r.wr(DATA + 0x80, ready)
    r.wr(DATA + 0xA0, 0x80001234)
    result = r.call(method + '__10cSoundBussP10SoundEntry', OBJ, DATA)
    return result, memory(r, DATA, 216), memory(r, OBJ, 216)


def bus_list(r, case):
    method, found, values = case
    head = OBJ + 0x1C
    nodes = [head] + [VTABLE + i * 12 for i in range(len(values))] + [head]
    r.wr(OBJ + 12, len(values))
    r.wr(head, nodes[-2], nodes[1], 0)
    for i, value in enumerate(values, 1):
        r.wr(nodes[i], nodes[i - 1], nodes[i + 1], value)
    r.wr(DATA + 200, CRC)
    r.wf(DATA + 212, 0.25)
    r.wr(DATA + 456, CRC + 1)
    r.wf(DATA + 468, 0.75)
    r.wf(OTHER + 0x20, 0.5)
    r.wr(OTHER + 0x44, CRC, CRC + 1)
    if method == 'activate':
        trace(r, 'FindBuss__13cSoundBussManUi', 2, found)
        trace(r, 'ActivateBuss__10cSoundBuss', 1)
        trace(r, 'AddActiveBusses__13cSoundBussManP10cSoundBuss', 2)
        result = r.call('ActivateBuss__13cSoundBussManUi', OBJ, CRC)
    else:
        r.call('ApplyInactiveBusses__13cSoundBussManP10SoundEntry', OBJ, OTHER)
        result = None
    return result, memory(r, OTHER, 216), r.trace


def stream(r, case):
    action, looping, state, handle = case
    r.wr(OBJ + 12, looping)
    r.wr(OBJ + 0x18, 0xFFFE0000)
    r.wf(OBJ + 0x1C, 0.375, 0.75)
    r.wr(OBJ + 0xA4, handle, 5 << 16)
    r.wr(OBJ + 0xD4, VTABLE, 8, 0, 0, 256, 42, 0xBADC0DE)
    r.wr(addr('g_SoundMan') + 0x8628, DATA)
    r.wf(addr('g_SoundMan') + 0x80B8, 0.75)
    r.slot(VTABLE, 0x50, lambda: r.tracecall('volume', r.rr(3), r.fr(1)))
    r.slot(VTABLE, 0x58, lambda: r.tracecall('pitch', r.rr(3), r.rr(4)))
    trace(r, 'GetFreeStream__9cSoundMan', 1, handle)
    trace(r, 'SNDSTRM_queuefile', 4, -11 if state == 0 else 99)
    trace(r, 'SNDSTRM_vol', 2)
    trace(r, 'SNDSYS_entercritical')
    trace(r, 'SNDSYS_leavecritical')
    trace(r, 'SNDstop', 1, handle)
    trace(r, 'SNDSTRM_purge', 1)

    def locate():
        r.tracecall('locate', r.rr(3), r.rr(4), r.rr(5))
        r.wr(r.rr(6), 123456)
        r.wr(r.rr(7), 1024)

    def status():
        r.tracecall('status', r.rr(3))
        r.wr(r.rr(4), state, 77, 0, 0)

    def request():
        r.tracecall('request', r.rr(3))
        r.wr(r.rr(4), 3, 101, 301, 0)

    r.at('BIG_locateentryz', locate)
    r.at('SNDSTRM_status', status)
    r.at('SNDSTRM_requeststatus', request)
    result = None
    if action == 'volume':
        r.fw(1, state)
        r.call('SetNormSndVol__16SoundEntryStreamf', OBJ)
    elif action == 'update':
        r.call('UpdatePlayStatus__16SoundEntryStream', OBJ)
    elif action == 'play':
        result = r.call('Play__16SoundEntryStream', OBJ)
    else:
        result = r.call('Stop__16SoundEntryStream', OBJ)
    return result, memory(r, OBJ, 0xF0), r.trace


def fade(r, case):
    action, start, end, stop, active, handle = case
    r.wr(OBJ + 0x18, 0xF0010000)
    r.wf(OBJ + 0x1C, start, 0.75)
    r.wr(OBJ + 0xA0, 0x4000F00D, handle)
    r.wf(OBJ + 0xB0, end, start)
    r.wr(OBJ + 0xB8, stop, active, 4 << 16 | 8)
    r.wf(OBJ + 0xCC, (end - start) / 2)
    r.wr(OBJ + 0xD8, 5)
    trace(r, 'SNDstop', 1)
    trace(r, 'SNDSTRM_purge', 1)
    if action == 'set':
        r.fw(1, start)
        r.fw(2, end)
        # Begin with different values to catch missed writes.
        r.wf(OBJ + 0x1C, 0.125)
        r.wf(OBJ + 0xB0, 0.25, 0.375)
        r.wr(OBJ + 0xB8, 1 - stop, 0)
        r.call('SetFade__16SoundEntryStreamffb', OBJ, stop)
    elif action == 'unpause':
        r.fw(1, 0.5)
        r.call('SetUnPauseVolumes__16SoundEntryStreamf', OBJ)
    else:
        for _ in range(3):
            result = r.call('CheckFade__16SoundEntryStream', OBJ)
            r.tracecall('step', result, memory(r, OBJ, 0xF0))
    return memory(r, OBJ, 0xF0), r.trace


def lifecycle(r, case):
    action, disabled, initialized, stereo, mode = case
    r.wr(addr('g_bDisableSound'), disabled)
    r.wr(addr('SoundHasBeenInitialized'), initialized)
    for name, count in [('VectorToReal__Q23Snd6System', 0), ('SetMaxBanks__Q23Snd6Systemi', 1),
                        ('SetHeapFastRam__Q23Snd6MemoryPvi', 2), ('SetSndLoadsIopModules__Q23Snd6Systemb', 1),
                        ('SetVoices__Q23Snd6SystemQ23Snd6Devicei', 2),
                        ('SetOutputMode__Q23Snd6SystemQ23Snd10OutputMode', 1),
                        ('SetHeap__Q23Snd6MemoryQ23Snd6DevicePvi', 3), ('Init__Q23Snd6Systemi', 1),
                        ('InitStreams__9cSoundManPUcii', 4), ('SNDSYS_adduserdataclient', 1),
                        ('InitStaticData__14Moh3SoundEvent', 0), ('SNDBANK_asyncpriority', 1),
                        ('music_Cleanup__Fv', 0), ('ShutdownStreams__9cSoundMan', 1),
                        ('SNDSYS_removeuserdataclient', 1), ('Restore__Q23Snd6System', 0)]:
        trace(r, name, count)
    trace(r, 'OSGetSoundMode', 0, stereo)
    if action == 'start':
        result = r.call('SoundInit__F10ESoundMode', mode)
    else:
        result = r.call('SoundClose__Fv')
    return result, r.rd(addr('SoundHasBeenInitialized')), r.trace


def level(r, case):
    action, disabled, number, variant = case
    r.wr(addr('g_bDisableSound'), disabled)
    for name in ['g_pUbr', 'g_pMpf', 'g_OneShotMemOffset', 'g_OneShotBankID',
                 'g_OneShotLoadState', 'g_hAmbientTrack']:
        r.wr(addr(name), DATA)
    r.u.mem_write(addr('MusicPaused'), b'\1')

    def format_name():
        fmt = r.text(r.rr(4))
        path = fmt % tuple(r.rr(i + 5) for i in range(fmt.count('%d')))
        r.cstring(r.rr(3), path)
        return len(path)

    def load():
        path = r.text(r.rr(3))
        r.tracecall('load', path, r.rr(5))
        r.wr(r.rr(4), 40)
        return OTHER if path.endswith('mpf') else OBJ

    r.at('sprintf', format_name)
    r.at('TLT_LoadFileNormal__FPCcPii', load)
    r.at('music_Init__FPCci', lambda: r.tracecall('music', r.text(r.rr(3)), r.rr(4)))
    r.at('LoadLevelStreamFile__9cSoundManPCc', lambda: r.tracecall('stream', r.rr(3), r.text(r.rr(4))))
    trace(r, 'TLT_ForceLoadFileNormalLocked__Fb', 1)
    trace(r, 'InitLevel__9cSoundManPUcT1ii', 5)
    trace(r, 'InitStaticData__14Moh3SoundEvent')
    trace(r, 'RemoveLevelStreamFile__9cSoundMan', 1)
    trace(r, 'music_Cleanup__Fv')
    trace(r, 'AddSoundBank__7BankManPUc', 2, -1)
    trace(r, 'SNDmastervol', 1, 23)
    if action == 'unload':
        r.call('UnloadLevelSoundModules__Fv')
        r.tracecall('bank', r.call('SoundLoadBank__FPUc', DATA))
        r.tracecall('master', r.call('SoundSetMasterVolume__Fi', number))
    else:
        r.call(action + 'LevelSoundModules__Fii', number, variant)
    return (r.trace, r.rd(addr('g_pMpf')), r.rd(addr('g_pUbr')), r.rd(addr('g_OneShotMemOffset')),
            r.rd(addr('g_OneShotLoadState')), r.rd(addr('g_OneShotBankID')),
            r.rd(addr('g_hAmbientTrack')), memory(r, addr('MusicPaused'), 1))


def gain(r, case):
    disabled, effects, music_gain = case
    r.wr(addr('g_bDisableSound'), disabled)
    r.at('SetSfxVol__9cSoundManf', lambda: r.tracecall('sfx', r.rr(3), r.fr(1)))
    r.at('MUSIC_SetVolume__Ff', lambda: r.tracecall('music', r.fr(1)))
    r.fw(1, effects)
    r.fw(2, music_gain)
    r.call('SoundSetVolumes__Fff')
    return (r.rd(addr('g_musicVolume')), r.rd(addr('g_sfxVolume')),
            r.rd(addr('g_SoundMan') + 0x80B4), r.trace)


def pause(r, case):
    disabled, paused = case
    trace(r, 'PauseBankSounds__9cSoundManb', 2)
    trace(r, 'Pause__14Moh3SoundEventb', 1)
    trace(r, 'Pause__23AmbientStreamSoundEventb', 2)
    trace(r, 'MUSIC_Pause__Fb', 1)
    r.call('SoundDisable__Fb', disabled)
    r.call('SOUND_PauseAll__Fb', paused)
    return r.call('IsSoundDisabled__Fv'), r.rd(addr('g_bDisableSound')), r.trace


def one_shot_memory(r, case):
    disabled, bank = case
    r.wr(addr('g_bDisableSound'), disabled)
    r.wr(addr('g_OneShotBankID'), 8)
    r.wr(addr('g_OneShotMemOffset'), 256)

    def load():
        r.tracecall('memory', r.rr(3), r.rr(4), r.rr(5), r.rr(6), r.rd(addr('g_OneShotMemOffset')))
        r.wr(addr('g_OneShotMemOffset'), 512)
        return 9

    r.at('LoadAsyncSoundBank__7BankManiPcPFi_Pv', load)
    r.call('LoadOneShotSoundMem__FiPc', bank, DATA)
    for size in (17, 32, 0):
        r.tracecall('alloc', r.call('OneShotMalloc__Fi', size))
    return (r.trace, r.rd(addr('g_OneShotBankID')), r.rd(addr('g_OneShotMemOffset')),
            r.rd(addr('g_OneShotBankHandle')), r.rd(addr('g_OneShotLoadState')))


def music_lifecycle(r, case):
    action, disabled, project, handle, buffer = case
    r.wr(addr('g_bDisableSound'), disabled)
    r.wr(addr('gMusicHandle'), handle)
    r.wr(addr('gMusicMap'), buffer)
    r.wr(addr('gMusicBuf'), buffer)
    r.wr(addr('gMusicBufSize'), 4096)
    r.wr(addr('g_pMpf'), OTHER)
    r.wf(addr('g_musicVolume'), 0.5)
    r.cstring(DATA, 'main.mus')
    tracks = [0, DATA, OTHER]

    def destroy():
        r.tracecall('destroy', r.rr(3))
        return tracks.pop()

    def allocate():
        r.tracecall('alloc', r.text(r.rr(3)), r.rr(4), r.rr(5))
        return buffer

    def copy():
        r.tracecall('copy', r.text(r.rr(4)), r.rr(5))
        r.cstring(r.rr(3), r.text(r.rr(4)))
        return r.rr(3)

    def create():
        r.tracecall('create', r.rr(3), r.rr(4), r.text(r.rr(5)), r.rr(6), memory(r, r.rr(7), 24),
                    r.rr(8), r.rr(9), r.rr(10), r.rd(r.rr(1) + 8))
        return handle

    def defaults():
        r.u.mem_write(r.rr(3), b'\xff' * 24)
        return 0

    r.at('PATH_destroy', destroy)
    r.at('DWI_alloc', allocate)
    r.at('strncpy', copy)
    r.at('PATH_createtrack', create)
    r.at('SNDplaysetdef', defaults)
    r.at('err__FPce', lambda: r.tracecall('error', r.text(r.rr(3)), r.rr(4)))
    r.at('msg__FPce', lambda: r.tracecall('message', r.text(r.rr(3)), r.rr(4)))
    r.at('MUSIC_SetVolume__Ff', lambda: r.tracecall('gain', r.fr(1)))
    trace(r, 'PATH_addmapfile', 1, project)
    trace(r, 'PATH_overheadtrack', 2, 384)
    trace(r, 'MUSIC_SetLevel__Fi', 1)
    trace(r, 'MUSIC_SetLatency__Fi', 1)
    trace(r, 'MUSIC_Stop__Fv')
    trace(r, 'PATH_jump', 3, project)
    trace(r, 'DWI_free', 1)
    trace(r, 'TLT_CloseFile__FPv', 1)
    if action == 'init':
        r.call('music_Init__FPCci', DATA, 4)
    elif action == 'start':
        r.call('MUSIC_Start__Fiii', 15, 200, 4)
    else:
        r.call('music_Cleanup__Fv')
    return (r.rd(addr('gMusicHandle')), r.rd(addr('gMusicProjectID')),
            r.rd(addr('gMusicBuf')), r.rd(addr('gMusicMap')), r.trace)


def bus_add(r, case):
    found, free = case
    r.wr(OBJ, 5, 0, OTHER)
    trace(r, 'FindBuss__13cSoundBussManUi', 2, found)
    trace(r, 'GetFreeSoundBuss__Fv', 0, free)
    trace(r, 'SetSoundBuss__10cSoundBussUiPUcP9ColumnMapi', 5)
    r.at('DebugMsg__FPCce', lambda: r.tracecall('debug', r.text(r.rr(3))))
    r.call('AddBuss__13cSoundBussManUiPUcP9ColumnMapi', OBJ, CRC, OTHER, VTABLE, 6)
    return memory(r, OBJ, 76), memory(r, DATA, 216), r.trace


def stream_object(r, case):
    action, value = case
    r.u.mem_write(OBJ, b'\xa5' * 240)
    r.u.mem_write(DATA, bytes(range(240)))
    trace(r, '__10SoundEntry', 1, OBJ)
    trace(r, '__10SoundEntryRC10SoundEntry', 2, OBJ)
    trace(r, '_._10SoundEntry', 2)
    trace(r, 'SNDSTRM_pitchmult', 2)
    result = None
    if action == 'ctor':
        result = r.call('__16SoundEntryStream', OBJ)
    elif action == 'clone':
        r.call('Clone__C16SoundEntryStreamP10SoundEntry', DATA, value)
    elif action == 'copy':
        result = r.call('__16SoundEntryStreamRC16SoundEntryStream', OBJ, DATA)
    elif action == 'pitch':
        r.call('SetSndPitch__16SoundEntryStreami', OBJ, value)
    elif action == 'finished':
        r.wr(OBJ + 0xDC, value)
        result = r.call('IsFinished__16SoundEntryStream', OBJ)
    else:
        result = r.call('GetTypeID__C16SoundEntryStream', OBJ)
        r.call('_._16SoundEntryStream', OBJ, value)
    return result, memory(r, OBJ, 240), r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run the PowerPC checks')
class SoundControls(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        symbols = list(ppc.original.symbols())
        ppc.symbols = {s['name']: s for s in symbols if s['section']}
        # Select sound.cpp's own private globals and callback.
        assert symbols[1378]['name'] == 'sound.cpp'
        for symbol in symbols[1379:]:
            if symbol['type'] == 4:
                break
            if symbol['section'] and symbol['name']:
                ppc.symbols[symbol['name']] = symbol

    def check(self, unit, run, cases):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build the sound units and comparisons first')
        for case in cases:
            with self.subTest(unit=unit, case=case):
                self.assertEqual(run(Run(), case), run(Run(path), case))

    def test_system(self):
        self.check('sound_ssys', system, product([True], [0, 1, 2, 8, 9], [0x200]))
        self.check('sound_ssys', system, product([False], [-1, 0, 1, 2], [0, 36, 257]))

    def test_path_status(self):
        branches = ['absent', 'patch', 'info_error', 'time_error', 'bank',
                    'status_error', 'request_error', 'request']
        self.check('sound_pathx_play', path_status, product(branches, [-1, 45]))

    def test_userdata(self):
        tags = [[], [b'SPIL'], [b'NYSL'], [b'TBUS', b'NYSL', b'NYSL'],
                [b'NYSL', b'????', b'NYSL']]
        self.check('mix_userdata', userdata, product([0, 1], [0, 1], tags))

    def test_restart(self):
        self.check('audio_restart', restart, product([0, 1], repeat=2))

    def test_one_shot(self):
        self.check('audio_load', one_shot, product(['load'], [0, 1], [0, 1, 2], [7, 8], [-7, 50]))
        self.check('audio_poll', one_shot, product(['poll'], [0, 1], [0, 1, 2], [-1, 8], [-1, 0, 1, 2]))
        self.check('audio_unload', one_shot, product(['unload'], [0, 1], [0, 1, 2], [8], [0]))

    def test_music(self):
        values = [-1, 0, 49, 50, 127, 128, 5000, 5001]
        self.check('music_settings', music, product(['SetLevel', 'SetLatency'], [0, 1], values, [42]))
        self.check('music_event', music, product(['SendEvent'], [0, 1], [-1, 0, 9, 0x303], [-1, 42]))
        self.check('music_transport', music, product(['pause'], [0, 1], [0, 1], [-1, 42]))
        self.check('music_fade', music, product(['fade'], [0, 1], [-1, 0, 0.5, 2], [42]))
        self.check('music_volume', music, product(['volume'], [0, 1], [-1, 0, 0.5, 2], [42]))

    def test_bus_rows(self):
        self.check('sound_cSoundBuss', bus_row, product([-100, 0], [50, 100], range(-1, 7), [0xFFFFFFFF], [3]))
        self.check('sound_cSoundBuss', bus_insert, product([0, 3, 7, 8, 10], [-3, 0, 100]))

    def test_bus_float_column(self):
        # A type-5 column leaves the preceding byte and short available for CRC dispatch.
        names = [0x93AA5F9D, 0xAFA760C4, 0x4598FA70, 0x7995C529, 0xA6F1530E, 0xFFFFFFFF]
        self.check('sound_cSoundBuss', bus_row, product([-90], [78], [6], names, [0, 3]))

    def test_bus_entry(self):
        self.check('sound_cSoundBuss', bus_entry, product(['RetroFit'], [0, 1], [-1, 0, 7], [0, 2], [3.0], [0]))
        self.check('sound_cSoundBuss', bus_entry, product(
            ['UpdateBussEntry'], [0, 1], [-1, 0, 7], [2], [3.0, 10.0, 12.0, 13.0], [0, 1]))

    def test_bus_lists(self):
        lists = [[], [DATA], [0, DATA], [DATA, DATA + 256], [DATA + 256, DATA]]
        self.check('sound_cSoundBussMan', bus_list, product(['activate'], [0, DATA], lists))
        self.check('sound_cSoundBussMan', bus_list, product(['inactive'], [0], lists))

    def test_stream(self):
        for action in ('play', 'update', 'stop'):
            self.check('sound_stream_' + action, stream, product([action], [0, 1], [0, 1, 3], [-1, 7]))
        self.check('sound_SoundEntryStream', stream, product(['volume'], [0], [-1, 0, 0.5, 1.0, 2], [7]))

    def test_stream_fades(self):
        self.check('sound_SoundEntryStream', fade, product(['set'], [0, 1], [0, 0.5, 1], [0, 1], [0], [7]))
        for unit, action in [('sound_SoundEntryStream', 'check'), ('sound_SoundEntryStream', 'unpause')]:
            self.check(unit, fade, product([action], [0, 1], [0.5, 1], [0, 1], [0, 1], [-1, 7]))


    def test_lifecycle(self):
        self.check('audio_startup', lifecycle, product(['start'], [0, 1], [0, 1], [0, 1], [0, 1, 2]))
        self.check('audio_close', lifecycle, product(['close'], [0, 1], [0, 1], [0], [1]))

    def test_levels(self):
        self.check('audio_preload', level, product(['Init'], [0], [2, 3], [1, 4]))
        self.check('audio_load_level', level, product(['Load'], [0, 1], [2, 3], [1, 4]))
        self.check('audio_level', level, product(['unload'], [0, 1], [-1, 0, 73, 127, 128], [1]))

    def test_global_controls(self):
        self.check('audio_gain', gain, product([0, 1], [-1, 0.5], [-1, 0, 0.75, 1, 2]))
        self.check('audio_pause', pause, product([0, 1], repeat=2))
        self.check('audio_memory', one_shot_memory, product([0, 1], [8, 9]))

    def test_music_lifecycle(self):
        self.check('sound_pathx_play', music_lifecycle, product(['init'], [0, 1], [-1, 2], [-1, 4], [0, OBJ]))
        self.check('music_start', music_lifecycle, product(['start'], [0, 1], [-1, 2], [-1, 4], [OBJ]))
        self.check('music_cleanup', music_lifecycle, product(['cleanup'], [0, 1], [2], [4], [0, OBJ]))

    def test_bus_allocation(self):
        self.check('sound_cSoundBussMan', bus_add, [(0, 0), (0, DATA), (DATA, 0)])

    def test_stream_objects(self):
        self.check('sound_SoundEntryStream', stream_object, [('ctor', 0)])
        self.check('sound_SoundEntryStream', stream_object, [('copy', OBJ), ('clone', OBJ), ('clone', 0)])
        self.check('sound_SoundEntryStream', stream_object, [('defaults', 0), ('defaults', 1)])
        self.check('sound_SoundEntryStream', stream_object, product(['pitch'], [-3, 0, 4000]))
        self.check('sound_SoundEntryStream', stream_object, product(['finished'], [-1, 0, 1, 2, 3, 4]))
