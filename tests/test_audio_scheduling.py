"""Differential PowerPC tests for sound scheduling, dialogue and vehicle audio.

Run against the pinned executable and each unit's native link. The mixer, file
services and unrelated engine calls are stubbed. No audio hardware is involved.
"""
import unittest
from itertools import product

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, DATA, LIST, NODES, OUT, VT = [0x10100000 + n * 0x10000 for n in range(6)]
ITEMS = [DATA + i * 256 for i in range(3)]


def chain(r, base, nodes, free=0):
    """Write a dwi list with an embedded sentinel and optional unused nodes."""
    head = base + 16
    r.wr(base, len(nodes), len(nodes) + 4, 0, free)
    sequence = [head, *nodes]
    for i, node in enumerate(sequence):
        r.wr(node, sequence[i - 1], sequence[(i + 1) % len(sequence)])
    if free:
        for i in range(4):
            r.wr(free + 12 * i, 0, free + 12 * (i + 1) if i < 3 else 0)


def pointers(r, base, entries, storage=NODES):
    nodes = [storage + i * 12 for i in range(len(entries))]
    chain(r, base, nodes, storage + 128)
    for node, entry in zip(nodes, entries):
        r.wr(node + 8, entry)


def schedule(r, case):
    method, disabled, pattern, flag, other = case
    r.wr(addr('g_bDisableSound'), disabled)
    r.wr(addr('g_SoundMan') + 0x86FC, flag)
    pointers(r, OBJ + 0x208, ITEMS)
    for i, entry in enumerate(ITEMS):
        r.wr(entry + 8, i == 0, flag)
        r.wf(entry + 0x28, [0.0, 0.5, -1.0][i])
        r.wr(entry + 0x4C, pattern == 'done' and i != 1)
        r.wr(entry + 0x78, -12 if pattern == 'invalid' and i == 0 else (18 if i == 1 else 7))
        r.wr(entry + 0x84, 0 if pattern == 'silent' else 42, 11 if i != 2 or other else 0)
        r.wr(entry + 0xA0, 0x00010000 if flag else 0, -1 if i == 0 else 40)
        r.wr(entry + 0xD4, VT)

    def virtual(label, result):
        def stub():
            r.tracecall(label, r.rr(3))
            return result
        return stub

    def remove():
        node = r.rd(r.rr(5))
        r.tracecall('remove', r.rr(4), node, r.rd(node + 8))
        r.wr(r.rr(3), r.rd(node + 4))

    def notify():
        r.tracecall('notify', r.rr(3), r.rr(4), r.rd(r.rr(3) + 0x8C))

    r.slot(VT, 0x18, virtual('play', -1 if pattern == 'fail' else 2))
    r.slot(VT, 0x30, virtual('finished', other))
    r.slot(VT, 0x40, virtual('fade', flag))
    r.slot(VT, 0x48, virtual('stop', 0))
    r.at('Remove__13SoundScheduleGQ23dwit9list_iter1ZP10SoundEntry', remove)
    r.at('DoNotifyCallback__10SoundEntry16SoundCBEventCode', notify)
    trace(r, 'UpDateSoundParams__10SoundEntry', 1)
    trace(r, 'Calculate3D__10SoundEntry', 1)
    trace(r, 'ApplyActiveBusses__13cSoundBussManP10SoundEntry', 2)
    r.at('Update__13cSoundBussManf', lambda: r.tracecall('bus', r.rr(3), r.fr(1)))
    r.fw(1, 0.25)
    if method == 'update':
        r.at('CommitSNDSounds__13SoundSchedulef', lambda: r.tracecall('commit', r.rr(3), r.fr(1)))
        trace(r, 'CleanListandCallBackObj__13SoundSchedule', 1)
        r.call('Update__13SoundSchedulef', OBJ)
    elif method == 'commit':
        r.call('CommitSNDSounds__13SoundSchedulef', OBJ)
    elif method == 'cleanup':
        r.call('CleanListandCallBackObj__13SoundSchedule', OBJ)
    else:
        r.call('RemoveSound__13SoundScheduleUi', OBJ, 7)
    return r.trace, memory(r, DATA, 768), memory(r, NODES, 192)


def collect(r, case):
    kind, disabled, count = case
    r.wr(addr('g_bDisableSound'), disabled)
    pointers(r, OUT, [0xABCD], LIST)
    if kind == 'find':
        pointers(r, OBJ + 0x208, ITEMS[:count])
        for i, entry in enumerate(ITEMS):
            r.wr(entry + 0x78, 9 if i != 1 else 0)
        r.call('GetSoundEntries__13SoundScheduleUiRQ23dwit4list1ZP10SoundEntry', OBJ, 9, OUT)
        result = None
    else:
        stream = kind == 'streams'
        chain(r, OBJ + (0xFC if stream else 0), ITEMS[:count])
        name = ('GetAllStreams__13SoundScheduleRQ23dwit4list1ZP16SoundEntryStream' if stream
                else 'GetAllBankSounds__13SoundScheduleRQ23dwit4list1ZP14SoundEntryBank')
        result = r.call(name, OBJ, OUT)
    return result, memory(r, OUT, 32), memory(r, LIST, 192)


def ownership(r, case):
    method, kind, full, disabled = case
    r.wr(addr('g_bDisableSound'), disabled)
    values = OBJ + (0xFC if kind else 0)
    chain(r, values, [], NODES)
    pointers(r, OBJ + 0x208, [], LIST)
    r.slot(VT, 0x10, lambda: kind)
    r.wr(DATA + 0xD4, VT)
    if method == 'insert':
        r.wr(values, (10 if kind else 150) if full else 0)

        def copy():
            r.tracecall('copy', r.rr(3), r.rr(4))
            r.u.mem_write(r.rr(3), memory(r, r.rr(4), 216))
            return r.rr(3)

        r.at('__14SoundEntryBankRC14SoundEntryBank', copy)
        r.at('__16SoundEntryStreamRC16SoundEntryStream', copy)
        result = r.call('Add__13SoundScheduleP10SoundEntry', OBJ, DATA)
    else:
        chain(r, values, [NODES, NODES + 256])
        item = NODES + 264 if full else DATA
        r.wr(item + 0xD4, VT)
        pointers(r, OBJ + 0x208, [item, DATA], LIST)
        r.wr(OUT, LIST)
        r.at('_._10SoundEntry', lambda: r.tracecall('destroy', r.rr(3), r.rr(4), r.rd(r.rr(3) + 0xD4)))
        r.call('Remove__13SoundScheduleGQ23dwit9list_iter1ZP10SoundEntry', OUT + 8, OBJ, OUT)
        result = r.rd(OUT + 8)
    return result, r.trace, memory(r, OBJ, 0x228), memory(r, NODES, 512), memory(r, LIST, 192)


def busses(r, case):
    method, value = case
    r.wr(addr('g_bDisableSound'), value)
    if method == 'forward':
        trace(r, 'ActivateBuss__13cSoundBussManUi', 2)
        trace(r, 'Init__13cSoundBussMan', 1)
        trace(r, 'AddBuss__13cSoundBussManUiPUcP9ColumnMapi', 5)
        r.call('InitBuss__13SoundSchedule', OBJ)
        r.call('ActivateBuss__13SoundScheduleUi', OBJ, 43)
        r.call('AddBuss__13SoundScheduleUiPUcP9ColumnMapi', OBJ, 43, DATA, LIST, 5)
        return r.trace
    r.wr(DATA + 16, 4, value, 19)
    for i in range(value):
        r.wr(OBJ + 0x80D4 + i * 8, LIST + i * 19, 500 + i)
    trace(r, 'CreateBusRowCRCMap__9cSoundMan', 1)
    trace(r, 'InitBuss__13SoundSchedule', 1)
    trace(r, 'AddBuss__13SoundScheduleUiPUcP9ColumnMapi', 5)
    result = r.call('LoadLevelBus__9cSoundManP14UberFileHeader', OBJ, DATA)
    return result, memory(r, OBJ + 0x80BC, 24), r.trace


def alias_search(r, case):
    count, value = case
    r.wr(OBJ + 0xAC, count)
    for i, crc in enumerate([0, 3, 65, 0x80000000, 0xFFFF0000, 0xFFFFFFFF]):
        r.wr(OBJ + 0xB4 + i * 8, crc)
    return r.call('SearchForAlias__9cSoundManUi', OBJ, value)


def voice_list(r, case):
    action, key, flag, pause = case
    chain(r, OBJ, ITEMS, NODES)
    chain(r, OBJ + 0x48, [LIST, LIST + 32], LIST + 96)
    r.wr(OBJ + 0x44, pause)
    for i, node in enumerate(ITEMS):
        voice = node + 8
        r.wr(voice + 0x14, [VT, 0, VT + 4][i], 17 + i)
        r.wf(voice + 0x1C, [0.5, 4.0, -1.0][i])
        r.wr(voice + 0x20, i + 1, flag)
    for i in range(2):
        r.wr(LIST + 32 * i + 8, i, 1 << i)
        r.wf(LIST + 32 * i + 16, 0.25 + i)
    trace(r, '_._9IObserver', 2)
    trace(r, 'RemoveSound__13SoundScheduleUi', 2)
    trace(r, 'DoScriptCallback__21ScriptSoundAliasEventUi', 1)
    pointer = {17: VT, 18: 0, 19: VT + 4, 20: VT + 8}[key]

    def resolve():
        r.tracecall('resolve', r.rd(r.rr(3)))
        r.wr(r.rr(3), 2)

    def decrement():
        obj = r.rr(3)
        r.tracecall('decrement', obj, r.fr(1))
        r.wf(obj + 0x1C, r.rf(obj + 0x1C, 1)[0] - r.fr(1))

    def copy():
        r.tracecall('copy', r.rr(3), r.rr(4))
        r.u.mem_write(r.rr(3), memory(r, r.rr(4), 40))
        return r.rr(3)

    r.at('ResolveBankMask__FRi', resolve)
    r.at('DecrementObjGate__12NPCVocalDataf', decrement)
    r.at('__12NPCVocalDataRC12NPCVocalData', copy)
    result = None
    if action == 'playing':
        result = r.call('GetVocalTypePlaying__C11NPCVocalManPCv', OBJ, pointer)
    elif action == 'recent':
        result = r.call('HasVocalPlayedRecently__11NPCVocalManii', OBJ, key - 17, flag)
    elif action == 'gate':
        r.call('StartGateCountdown__11NPCVocalManUi', OBJ, key)
    elif action == 'remove_handle':
        r.call('RemoveVocal__11NPCVocalManUii', OBJ, key, flag)
    elif action == 'remove_object':
        r.call('RemoveVocal__11NPCVocalManPvi', OBJ, pointer, flag)
    elif action == 'replace':
        r.wr(OUT + 0x14, pointer, 90)
        r.wr(OUT + 64, 31, 8, 0x40800000)
        r.call('AddOrReplaceVocal__11NPCVocalManRC12NPCVocalDataP17RecentSoundRecord',
               OBJ, OUT, OUT + 64 if flag else 0)
    else:
        r.fw(1, key - 16.75)
        r.call('Update__11NPCVocalManf', OBJ)
    return (result, r.trace, memory(r, OBJ, 112), memory(r, DATA, 768), memory(r, LIST, 144),
            memory(r, OUT, 80), memory(r, NODES, 80))


def voice_fields(r, case):
    action, linked, new_value = case
    r.wr(DATA + 0x14, new_value, 15, 0x40400000, 2, 1)
    if linked:
        r.wr(OBJ + 8, NODES, LIST)
        r.wr(NODES + 4, OBJ + 8)
        r.wr(LIST, OBJ + 8)
    trace(r, 'AddObserver__8ISubjectP9IObserver', 2)
    if action == 'copy':
        result = r.call('__12NPCVocalDataRC12NPCVocalData', OBJ, DATA)
    else:
        result = r.call('__as__12NPCVocalDataRC12NPCVocalData', OBJ, DATA)
    r.fw(1, 0.5)
    r.call('DecrementObjGate__12NPCVocalDataf', OBJ)
    return result, r.trace, memory(r, OBJ, 40), memory(r, LIST, 4), memory(r, NODES, 8)


def bank_mask(r, case):
    mask, available = case
    r.wr(OBJ, mask)

    def loaded():
        r.tracecall('bank', r.rr(3), r.rr(4))
        return int(r.rr(4) == available)

    r.at('GetAsyncIsLoaded__7BankMan14EUberBankTypes', loaded)
    r.call('ResolveBankMask__FRi', OBJ)
    return r.rd(OBJ), r.trace


def choose_voice(r, case):
    empty, repetitions = case
    pool = addr('s_soundEntries')
    r.wr(OUT, 0xDEADBEEF)
    trace(r, 'Clear__14SoundEntryPool', 1)
    trace(r, 'GetStringCRC__FPCc', 1, 119)
    calls = 0

    def lookup():
        nonlocal calls
        calls += 1
        r.tracecall('lookup', r.rr(3), r.rr(4), r.rr(5))
        pointers(r, pool, [] if empty else [DATA])
        r.wr(DATA + 0xA8, (calls - 3) << 16, 7)
        return 100 + calls

    def recent():
        r.tracecall('recent', r.rr(3), r.rr(4), r.rr(5))
        return int(calls <= repetitions)

    r.at('GetSoundEntries__9cSoundManR14SoundEntryPoolUi', lookup)
    r.at('HasVocalPlayedRecently__11NPCVocalManii', recent)
    result = r.call('GetSoundEntries__18AiVocalsSoundEventRb', OBJ, OUT)
    return result, r.rd(OUT), r.trace


def callbacks(r, case):
    action, code, obj, event, subtitle, multiplayer = case
    r.wr(addr('g_bInMultiplayerMode'), multiplayer)
    r.wr(DATA + 0x78, 95)
    r.wr(DATA + 0x90, obj, event, subtitle, 0x12345678)
    trace(r, 'RemoveVocal__11NPCVocalManUii', 3)
    trace(r, 'StartGateCountdown__11NPCVocalManUi', 2)
    trace(r, 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b', 5)
    trace(r, 'GetSubtitleIndexFromCRC__FUi', 1, 21 if subtitle == -1 else -1)
    r.at('DisplaySubtitle__FiG6CColor', lambda: r.tracecall('subtitle', r.rr(3), r.rd(r.rr(4))))
    base = 'NotifyScriptCallback__21ScriptSoundAliasEventP10SoundEntry16SoundCBEventCode'
    if action == 'dialog':
        trace(r, base, 2)
        r.call('NotifyScriptCallback__27ScriptDialogSoundAliasEventP10SoundEntry16SoundCBEventCode', DATA, code)
    elif action == 'voice':
        r.call('NotifyCallback__18AiVocalsSoundEventP10SoundEntry16SoundCBEventCode', DATA, code)
        r.tracecall('end', r.call('EndEvent__18AiVocalsSoundEventUi', OBJ, 91))
    elif action == 'end':
        r.tracecall('end', r.call('EndEvent__21ScriptSoundAliasEventUi', OBJ, 91))
    else:
        r.call(base, DATA, code)
    return r.trace


def dialog(r, case):
    action, obj, event, result, empty = case
    entries = addr('_21ScriptSoundAliasEvent.s_entries' if action == 'dispatch'
                   else '_27ScriptDialogSoundAliasEvent.s_entries')
    pointers(r, entries, [OUT])
    r.wr(OBJ, LIST)
    r.wr(OBJ + 0x24, 0x4321)
    r.wr(LIST, VT)
    r.slot(VT, 0x28, lambda: obj)
    r.wr(DATA + 0x90, obj, event)
    trace(r, 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b', 5)
    trace(r, 'GetSubtitleIndexFromCRC__FUi', 1, event)
    trace(r, 'SendEvent__15SoundAliasEvent', 1, result)

    def collect_entries():
        r.tracecall('collect', r.rr(3), r.rr(4), r.rr(5), r.rd(entries))
        pointers(r, entries, [] if empty else ITEMS, NODES + 512)

    def replace():
        voice = r.rr(4)
        # A stack-local observer owns a self-pointer at +16.
        r.tracecall('replace', r.rr(3), memory(r, voice, 16), r.rd(voice + 16) == voice,
                    memory(r, voice + 20, 20), r.rr(5))

    r.at('GetSoundEntries__13SoundScheduleUiRQ23dwit4list1ZP10SoundEntry', collect_entries)
    r.at('AddOrReplaceVocal__11NPCVocalManRC12NPCVocalDataP17RecentSoundRecord', replace)
    r.at('AddObserver__8ISubjectP9IObserver', lambda: r.tracecall('observe', r.rr(3)))
    r.at('_._9IObserver', lambda: r.tracecall('destroy', r.rr(4)))
    if action == 'dispatch':
        r.call('DoScriptCallback__21ScriptSoundAliasEventUi', 74)
        ret = None
    else:
        ret = r.call('SendEvent__27ScriptDialogSoundAliasEvent', OBJ)
    return ret, r.trace, memory(r, DATA, 768), memory(r, OBJ, 40), memory(r, entries, 32)


def event_objects(r, case):
    action, value = case
    r.u.mem_write(OBJ, b'\xA5' * 140)
    r.u.mem_write(DATA, bytes(range(140)))
    trace(r, '__builtin_delete', 1)
    trace(r, '_._9IObserver', 2)
    trace(r, '__21ScriptSoundAliasEvent', 1, OBJ)
    trace(r, 'SendEvent__15SoundAliasEvent', 1, 105)
    if action.startswith('_._'):
        r.call(action, OBJ, value)
        result = None
    elif action in ('UpdateEvent__14Moh3SoundEventUi', 'EndEvent__23AmbientStreamSoundEventUi'):
        result = r.call(action, OBJ, value)
    elif action == 'assign':
        result = r.call('__as__10SoundEventRC10SoundEvent', OBJ, DATA)
    elif action == 'script':
        del r.hooks[addr('__21ScriptSoundAliasEvent')]
        result = r.call('__21ScriptSoundAliasEvent', OBJ)
    elif action == 'dialog':
        result = r.call('__27ScriptDialogSoundAliasEvent', OBJ)
    else:
        result = r.call('SendEvent__21ScriptSoundAliasEvent', OBJ)
    return result, r.trace, memory(r, OBJ, 140)


def vehicle_object(r, case):
    action, value = case
    r.u.mem_write(OBJ, b'\xa5' * 132)
    r.u.mem_write(DATA, bytes(range(132)))
    r.wr(DATA + 0x10, value)
    trace(r, '__as__10SoundEventRC10SoundEvent', 2, OBJ)
    trace(r, '__as__21VehicleMvmtSoundEventRC21VehicleMvmtSoundEvent', 2, OBJ)
    trace(r, 'SetSceneNode__21SceneNodeSoundEmitterP10ISceneNode', 2)
    if action == 'ctor':
        result = r.call('__21VehicleMvmtSoundEventPC25AEMS_VEHICLEMOVEMENTEVENT', OBJ, DATA)
    elif action == 'copy':
        result = r.call('__21VehicleMvmtSoundEventRC21VehicleMvmtSoundEvent', OBJ, DATA)
    elif action == 'assign':
        del r.hooks[addr('__as__21VehicleMvmtSoundEventRC21VehicleMvmtSoundEvent')]
        result = r.call('__as__21VehicleMvmtSoundEventRC21VehicleMvmtSoundEvent', OBJ, DATA)
        r.call('SetEmitter__21VehicleMvmtSoundEventP12SoundEmitter', OBJ, DATA)
    else:
        r.wr(DATA, VT)
        r.wr(OBJ + 0x80, DATA)
        r.slot(VT, 0x120, lambda: OUT)
        r.at('GetStaticObjSpeed__FP13CStaticObject', lambda: r.fw(1, value))
        r.call('GetObjSpeed__C21VehicleMvmtSoundEvent', OBJ)
        result = r.fr(1)
    return result, r.trace, memory(r, OBJ, 132)


def vehicle_lookup(r, case):
    action, key, count = case
    chain(r, OBJ, ITEMS[:count], NODES)
    for i, node in enumerate(ITEMS):
        r.wr(node + 0x60, 20 + i, 22 - i)
    if action == 'add':
        trace(r, '__21VehicleMvmtSoundEventRC21VehicleMvmtSoundEvent', 2, NODES + 8)
        r.call('AddVehicleMvmtSound__19VehicleMvmtSoundManR21VehicleMvmtSoundEvent', OBJ, OUT)
    else:
        suffix = 'BySoundHandle' if action == 'handle' else ''
        r.call('FindVehicleMvmtSound' + suffix + '__19VehicleMvmtSoundManUi', OUT, OBJ, key)
    return r.rd(OUT), r.trace, memory(r, OBJ, 164), memory(r, NODES, 140), memory(r, DATA, 768)


def vehicle_check(r, case):
    state, vehicle, zone, node = case
    r.wr(OBJ + 0x3C, state, vehicle)
    r.wr(OBJ + 0x80, node)
    r.wr(addr('s_iNumVehicle'), 9)
    r.wr(addr('s_iNumVehicleState'), 7)
    r.wr(addr('_21VehicleMvmtSoundEvent.s_iNumPitchAdjust'), 8)
    r.wr(addr('g_SoundMan') + 0x85F4, zone)
    return r.call('CheckValidInputs__21VehicleMvmtSoundEvent', OBJ)


def pitch(r, case):
    percent, base, speed = case
    r.wr(OBJ + 0x40, 2)
    r.wr(OBJ + 0x50, base)
    r.wr(addr('_21VehicleMvmtSoundEvent.s_pitchAdjustTable') + 16, percent, 40)
    r.fw(1, speed)
    return r.call('ComputePitch__21VehicleMvmtSoundEventf', OBJ)


def vehicle_send(r, case):
    valid, one_shot, mode, speed = case
    manager = addr('s_vehSoundMan')
    r.wr(manager + 160, 80)
    r.wr(OBJ + 0x3C, 1, 3, mode, one_shot)
    trace(r, 'CheckValidInputs__21VehicleMvmtSoundEvent', 1, valid)
    trace(r, 'UpdateVehicleSound__21VehicleMvmtSoundEventi', 2)
    trace(r, 'PlayOneshotSound__21VehicleMvmtSoundEvent', 1)
    trace(r, 'AddVehicleMvmtSound__19VehicleMvmtSoundManR21VehicleMvmtSoundEvent', 2)
    r.at('GetObjSpeed__C21VehicleMvmtSoundEvent', lambda: r.fw(1, speed))
    result = r.call('SendEvent__21VehicleMvmtSoundEvent', OBJ)
    return result, r.rd(manager + 160), r.trace, memory(r, OBJ, 132)


def vehicle_entries(r, case):
    action, flags, success = case
    pool = addr('s_soundEntries')
    pointers(r, pool, ITEMS if success else [])
    pointers(r, addr('_21VehicleMvmtSoundEvent.s_entries'), ITEMS, NODES + 512)
    r.wr(OBJ + 0x5C, 37)
    for i, item in enumerate(ITEMS):
        r.wr(item + 0x18, (i * 4 - 2) << 16)
    trace(r, 'GetSoundEntries__C21VehicleMvmtSoundEventR14SoundEntryPool', 2)
    trace(r, 'SetEmitter__10SoundEntryPC12SoundEmitter', 2)
    trace(r, 'AddSounds__13SoundScheduleRC14SoundEntryPool', 2, 22)
    trace(r, 'Clear__14SoundEntryPool', 1)
    trace(r, 'GetSoundEntries__13SoundScheduleUiRQ23dwit4list1ZP10SoundEntry', 3)
    schedule_name = 'AddSoundsToScheduler__C21VehicleMvmtSoundEventR14SoundEntryPool'
    if action == 'refresh':
        trace(r, schedule_name, 2, 37 if success else 0)
        r.call('UpdateVehicleSound__21VehicleMvmtSoundEventi', OBJ, flags)
        result = None
    else:
        result = r.call(schedule_name, OBJ, pool)
    return result, r.trace, memory(r, OBJ, 132), memory(r, DATA, 768)


def vehicle_transition(r, case):
    action, flags, status, state, mode = case
    manager = addr('s_vehSoundMan')
    chain(r, manager, [NODES])
    current = NODES + 8
    r.wr(current + 0x80, 0 if status == 'expired' else DATA)
    r.wr(current + 0x3C, 1, 7, 2 if mode == 0 else 0, status == 'once')
    r.wr(current + 0x5C, 18)
    r.wr(OBJ + 0x3C, state, 1, mode, 0, flags)

    def find():
        r.tracecall('find', r.rr(4), r.rr(5))
        r.wr(r.rr(3), manager + 16 if status == 'missing' else NODES)

    r.at('FindVehicleMvmtSound__19VehicleMvmtSoundManUi', find)
    trace(r, 'RemoveSound__13SoundScheduleUi', 2)
    trace(r, 'UpdateVehicleSound__21VehicleMvmtSoundEventi', 2)
    trace(r, 'PlayOneshotSound__21VehicleMvmtSoundEvent', 1)
    trace(r, '_._9IObserver', 2)
    result = r.call(action + 'Event__21VehicleMvmtSoundEventUi', OBJ, 42)
    return result, r.trace, memory(r, OBJ, 132), memory(r, manager, 164), memory(r, NODES, 140)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC comparisons')
class AudioScheduling(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        symbols = list(ppc.original.symbols())
        ppc.symbols = {s['name']: s for s in symbols if s['section']}
        # Select the private tables and pools belonging to this source file.
        assert symbols[1427]['name'] == 'Moh3SoundEvent.cpp'
        for symbol in symbols[1428:]:
            if symbol['type'] == 4:
                break
            if symbol['section'] and symbol['name']:
                ppc.symbols[symbol['name']] = symbol

    def check(self, unit, body, cases):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build the audio units and comparisons first')
        for case in cases:
            with self.subTest(unit=unit, case=case):
                self.assertEqual(body(Run(), case), body(Run(path), case))

    def test_scheduler(self):
        for method in ('commit', 'update', 'stop', 'cleanup'):
            self.check('schedule_' + method, schedule, product(
                [method], [0, 1], ['normal', 'invalid', 'done', 'silent', 'fail'], [0, 1], [0, 1]))

    def test_collection(self):
        self.check('sound_soundschedule', collect, product(['banks', 'streams'], [0, 1], range(4)))
        self.check('sound_soundschedule', collect, product(['find'], [0, 1], range(4)))

    def test_list_ownership(self):
        self.check('sound_soundschedule', ownership, product(['insert'], [0, 1], [0, 1], [0, 1]))
        self.check('sound_soundschedule', ownership, product(['remove'], [0, 1], [0, 1], [0]))

    def test_table_lookup(self):
        self.check('sound_soundschedule', busses, product(['forward'], [0, 1]))
        self.check('sound_SoundMan', busses, product(['load'], [0, 1, 4]))
        self.check('sound_SoundMan', alias_search, product(
            range(7), [0, 2, 3, 65, 67, 0x80000000, 0xFFFF0000, 0xFFFFFFFF]))

    def test_vocal_records(self):
        for action in ('playing', 'recent', 'gate', 'remove_handle', 'remove_object', 'replace'):
            self.check('moh_vocal_' + action, voice_list, product([action], range(17, 21), [0, 1, 2], [0]))
        self.check('sound_Moh3SoundEvent', voice_list, product(['update'], range(17, 21), [0, 1], [0, 1]))
        self.check('sound_Moh3SoundEvent', voice_fields, product(['assign', 'copy'], [0, 1], [0, VT]))

    def test_voice_selection(self):
        self.check('sound_Moh3SoundEvent', bank_mask, product([0, 4, 0x40000001, 0xBFFFFFFF], [0, 1, 3, 29]))
        self.check('sound_Moh3SoundEvent', choose_voice, product([0, 1], [0, 1, 4, 5, 6]))

    def test_script_callbacks(self):
        self.check('sound_Moh3SoundEvent', callbacks, product(
            ['script'], range(4), [0, VT], [-1, 0x12345], [-2, -1, 9], [0, 1]))
        for action, unit in [('voice', 'ai_voice_finish'), ('end', 'script_alias_finish'),
                             ('dialog', 'dialog_notify')]:
            self.check('moh_' + unit, callbacks, product([action], range(4), [0], [3], [-1], [0]))

    def test_dialogue(self):
        for action, unit in [('dispatch', 'script_alias_dispatch'), ('send', 'dialog_send')]:
            self.check('moh_' + unit, dialog, product([action], [0, VT], [-1, 68000], [0, 1], [0, 1]))

    def test_event_tables(self):
        types = ['14Moh3', '21ScriptSoundAlias', '27ScriptDialogSoundAlias', '17Gunshot',
                 '20ProjImpact', '17OpCodes', '16WhizBy', '16Reload', '18AiVocals',
                 '23AmbientStream', '21VehicleMvmt', '22ChangeWeapon']
        names = ['_._' + t + ('Event' if 'Alias' in t else 'SoundEvent') for t in types]
        names.extend(['UpdateEvent__14Moh3SoundEventUi', 'EndEvent__23AmbientStreamSoundEventUi'])
        self.check('sound_Moh3SoundEvent', event_objects, product(names, [0, 1, 2, 3]))
        for action, unit in [('assign', 'sound_Moh3SoundEvent'), ('script', 'sound_Moh3SoundEvent'),
                             ('dialog', 'sound_Moh3SoundEvent'), ('send', 'sound_Moh3SoundEvent')]:
            self.check(unit, event_objects, [(action, 0)])

    def test_vehicle_objects(self):
        for action in ('ctor', 'copy', 'assign', 'speed'):
            self.check('moh_vehicle_' + action, vehicle_object, product([action], [-1, 0, 2]))
        self.check('sound_Moh3SoundEvent', vehicle_lookup, product(['id', 'handle'], range(19, 24), [0, 1, 3]))
        self.check('sound_Moh3SoundEvent', vehicle_lookup, product(['add'], [0], [0, 1, 3]))

    def test_vehicle_parameters(self):
        self.check('sound_Moh3SoundEvent', vehicle_check, product([0, 6, 7], [0, 7, 8, 9], [99, 100], [0, VT]))
        self.check('sound_Moh3SoundEvent', pitch, product([5, 20, 50], [2048, 4096], [0, 30, 40, 45, 80]))

    def test_vehicle_scheduling(self):
        self.check('sound_Moh3SoundEvent', vehicle_send, product([0, 1], [0, 1], range(3), [-1, 0, 1]))
        self.check('sound_Moh3SoundEvent', vehicle_entries, product(['refresh'], range(4), [0, 1]))
        self.check('sound_Moh3SoundEvent', vehicle_entries, product(['schedule'], [0], [0, 1]))
        self.check('sound_Moh3SoundEvent', vehicle_transition, product(['End'], [0], ['missing', 'valid'], [1], [1]))
        self.check('sound_Moh3SoundEvent', vehicle_transition, product(
            ['Update'], [0, 1, 2, 4, 7], ['missing', 'expired', 'once', 'valid'], [1, 6], [0, 2]))
