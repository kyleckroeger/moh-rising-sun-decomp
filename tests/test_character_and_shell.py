"""Compare original and built character, projector and shell routines on PowerPC."""
import unittest

import test_explosion_grenade as ppc
from test_frontend_screens import BUTTON, CORE, ENG, EXTRA, OBJ, PKG, VT, byte, common, hash_name, private
from test_sound_controls import Run, addr, memory, native, trace

STREAM = EXTRA + 0x400
DATA = EXTRA + 0x800
CALLBACK = 'Shell_LoadLevelMovieCallback__FP12CMoviePlayer'
SUBTITLE = 'SetupSubtitle__12CMoviePlayerbPcN32i'
PAUSE = 'SOUND_PauseAll__Fb'
PLAY = 'PlayMovie__12CMoviePlayerPviPcPFP12CMoviePlayer_b'
POPPED = 'QueuePackagePop__7FEngineP9FEPackage'


def serialize(r, count):
    def transfer():
        r.tracecall('transfer', r.rr(4), r.rr(5), r.rr(6))

    def pointer():
        r.tracecall('pointer', r.rr(4), r.rr(5))
        return int(r.rr(5) != 0)

    r.wr(STREAM, VT)
    r.slot(VT, 16, transfer)
    r.slot(VT, 24, pointer)
    r.slot(VT, 32, lambda: r.tracecall('start', r.rr(4), r.rr(5), r.rr(6)))
    r.slot(VT, 40, lambda: r.tracecall('finish', r.rr(4)))
    byte(r, OBJ + 2, count)
    r.wr(OBJ + 72, DATA, 4)
    r.wr(OBJ + 148, 0, 0)
    size = r.call('size_of__Q34EALA9Character13CollisionDataUc', count)
    r.call('DoSerialize__Q34EALA9Character13CollisionDataRQ29Serialize3Any', OBJ, STREAM)
    return size, r.trace


def projector(r, initialized):
    # Leave the original CMatrix methods in place except for static initialization.
    def init():
        r.wr(addr('_7CMatrix.s_ClassInit'), 1)
        r.tracecall('init')

    r.at('InitClass__7CMatrix', init)
    r.wr(addr('_7CMatrix.s_ClassInit'), initialized)
    unit = [float(i % 5 == 0) for i in range(16)]
    r.wf(OBJ + 368, *unit[:12], 2, 4, 8, 1)
    r.wf(OBJ + 432, *unit)
    r.call('StateSetup__10CProjector', OBJ)
    return r.rf(private('projector.cpp', 'g_MOH3TextureProjector'), 16), r.trace


def construct_projector(r, initialized):
    def init():
        r.wr(addr('_7CMatrix.s_ClassInit'), 1)
        r.tracecall('init')

    resource, fields = DATA + 0x40, DATA + 0x80
    r.u.mem_write(OBJ, b'\xa5' * 608)
    r.wr(DATA, resource)
    r.wr(resource + 8, fields)
    for i in range(2, 7):
        field = DATA + i * 0x100
        r.wr(fields + i * 4, field)
        if i == 2:
            r.wr(field + 8, 9)
        else:
            r.wf(field + 8, i + 0.5)
    r.wr(addr('_7CMatrix.s_ClassInit'), initialized)
    r.at('InitClass__7CMatrix', init)
    trace(r, 'GetSlot__7CMatrixUi', 2)
    trace(r, 'UpdateProjection__10CProjector', 1)
    result = r.call('__10CProjectorR19CProjectorSystemDef', OBJ, DATA)
    return (result, memory(r, OBJ, 608), r.rf(OBJ + 564, 6), r.rd(OBJ + 588),
            r.rd(OBJ + 592), r.rd(OBJ + 596), r.trace)


def destroy_projector(r, deleting):
    for method, count in [('_._11CVolFrustum', 2), ('_._9IObserver', 2), ('__dl__10CProjectorPv', 1)]:
        trace(r, method, count)
    r.call('_._10CProjector', OBJ, deleting)
    return r.rd(OBJ), r.trace


def move(r, x, y, direction, occupied):
    boxes = private('handlerMPBots.cpp', 'PlayerBoxes')
    r.u.mem_write(boxes, bytes(48))
    for col, row in occupied:
        byte(r, boxes + col * 12 + row * 4, 4)
    for col in (range(4) if y == 2 else [x]):
        byte(r, boxes + col * 12 + y * 4, 2)
    index = r.call('MoveMe__Fiiii', 2, x, y, direction)
    return index, tuple(memory(r, boxes, 48)[::4])


def flag(r, script):
    common(r)
    r.wr(BUTTON + 84, EXTRA + 0x300)
    r.wr(EXTRA + 0x330, hash_name(script or ''))
    trace(r, 'FindObjectByName__9FEPackagePCc', 1, BUTTON if script else 0)
    result = r.call('WhichFlag__13HandlerMPBotsi', OBJ, 5)
    return result, r.text(private('handlerMPBots.cpp', 'temp')), r.trace


def join(r, enabled, locked):
    common(r)
    r.wr(OBJ + 64, ENG)
    r.wr(OBJ + 6332, enabled)
    r.wr(OBJ + 15304, locked)
    byte(r, OBJ + 15317, 2)
    trace(r, 'FindNode__C6FEListPCc', 1, PKG)
    trace(r, 'GetNumPorts__C14CDeviceManager', 0, 4)
    r.at('IsActive__C13CInputManagerSc', lambda: int(r.rr(4) < 2))
    r.at('FindPackage__C13FEPackageListUc', lambda: BUTTON if r.rr(4) in (1, 2) else 0)
    trace(r, 'FindDeviceIDFromPortNum__C13CInputManagerUc', 2, 3)
    trace(r, POPPED, 2)
    r.call('DoMPJoinScreenUpdate__12ShellManager', OBJ)
    return memory(r, OBJ + 15317, 1)[0], r.trace


def controls(r, pressed):
    def key():
        r.tracecall(r.rr(4), r.rr(5))
        return int((r.rr(4), r.rr(5)) == pressed)

    r.at('Update__13CInputManagerf', lambda: r.tracecall('update', r.fr(1)))
    r.at('GetNumDevices__C14CDeviceManager', lambda: 2)
    r.at('GetValue__C13CInputManagerUcUs', key)
    return r.call(CALLBACK, 0), r.trace


def movie(r, shell, exists, pause, demo, language):
    common(r)
    path = OBJ + 14920 if demo else DATA
    r.cstring(path, 'test.bik')
    r.wr(CORE, language)
    r.wr(CORE + 48, 0x80000000)
    byte(r, CORE + 0x321E0, 0)
    r.wr(addr('g_GameSettings') + 176, 1)
    r.at('strrchr', lambda: path + 4)
    trace(r, 'CurrentLevelIsShell__C13CGameSettings', 0, shell)
    trace(r, 'TLT_FileExists__FPCc', 1, exists)
    trace(r, PAUSE, 1)
    trace(r, '__12CMoviePlayer')
    trace(r, '_._12CMoviePlayer', 2)
    trace(r, SUBTITLE, 7)
    trace(r, PLAY, 5, 1)
    result = r.call('PlayMovie__12ShellManagerP16_ShellMoviePathsb', OBJ, path, pause)
    return result, r.text(path), r.rd(OBJ + 6324), r.trace


def locale(r, state):
    common(r)
    r.wr(OBJ + 76, DATA)
    r.wr(DATA + 24, int(state == 'loaded'))
    r.cstring(EXTRA + 512, 'labels')
    r.cstring(EXTRA + 544, 'en')

    def load():
        r.tracecall('load', r.text(r.rr(3)))
        r.wr(r.rr(4), 256)
        return 0 if state == 'absent' else STREAM

    r.at('TLT_LoadFileNormal__FPCcPii', load)
    trace(r, 'TLT_ForceLoadFileNormalLocked__Fb', 1)
    trace(r, 'ReadLocaleData__11FELocalizerPvUl', 3, int(state == 'valid'))
    trace(r, 'TLT_CloseFile__FPv', 1)
    result = r.call('InitLocalizer__12ShellManagerPCcT1', OBJ, 0 if state == 'null' else EXTRA + 512, EXTRA + 544)
    return result, r.trace


def sound(r, shell, event):
    def alias():
        r.tracecall('alias', r.text(r.rr(3)))
        return 0x12345678

    r.wr(addr('g_GameFlow') + 4, shell)
    r.at('GetStringCRC__FPCc', alias)
    r.at('SendEvent__15SoundAliasEvent', lambda: r.tracecall('send', r.rd(r.rr(3) + 36)))
    r.call('PlayShellSound__12ShellManager15EShellSoundType', OBJ, event)
    return r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class CharacterAndShellTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, fn, *args):
        if not (native(unit) / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        result = fn(Run(), *args)
        self.assertEqual(result, fn(Run(native(unit)), *args))
        return result

    def test_collision_data(self):
        unit = 'character_collision_data'
        header = [('transfer', OBJ, 2, 1), ('transfer', OBJ + 2, 1, 1)]
        self.assertEqual(self.check(unit, serialize, 0), (4, header))
        size, log = self.check(unit, serialize, 2)
        self.assertEqual(size, 156)
        self.assertEqual(log[:19], header + [('transfer', OBJ + 4 + i * 4, 4, 1) for i in range(17)])
        self.assertEqual(log[19:24], [('transfer', OBJ + 76, 4, 1), ('pointer', OBJ + 72, DATA),
                                      ('start', DATA, 8, 4), ('transfer', DATA, 1, 8), ('finish', DATA)])
        self.assertEqual(log[-1], ('pointer', OBJ + 148, 0))

    def test_projector(self):
        for initialized in (0, 1):
            matrix, log = self.check('projector', projector, initialized)
            self.assertEqual(log, [] if initialized else [('init',)])
            self.assertEqual(matrix, (1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, -1.5, -7.5, -4, 1))

    def test_projector_lifetime(self):
        for initialized in (0, 1):
            result = self.check('projector', construct_projector, initialized)
            obj, storage, params, kind, enabled, definition, log = result
            self.assertEqual((obj, kind, enabled, definition), (OBJ, 9, 1, DATA))
            self.assertEqual(storage[24:64], bytes(40))
            self.assertEqual(params, (10, 3.5, 4.5, 5.5, 6.5, 1))
            calls = [('GetSlot__7CMatrixUi', OBJ + 368, 0), ('UpdateProjection__10CProjector', OBJ)]
            self.assertEqual(log, calls if initialized else [('init',)] + calls)
        for deleting in (0, 1, 2, 3):
            table, log = self.check('projector', destroy_projector, deleting)
            self.assertEqual(table, addr('_vt.10ISceneNode'))
            expected = [('_._11CVolFrustum', OBJ + 64, 2), ('_._9IObserver', OBJ, 0)]
            if deleting & 1:
                expected.append(('__dl__10CProjectorPv', OBJ))
            self.assertEqual(log, expected)

    def test_move(self):
        for direction, index in [(1, 8), (2, 4), (3, 3), (4, 2)]:
            result, owners = self.check('frontend_handlerMPBots', move, 0, 0, direction, [(1, 0)])
            self.assertEqual(result, index)
            self.assertEqual(owners[0], 0)
            self.assertEqual(owners[3], 4)
            if direction == 1:
                self.assertEqual(owners[2::3], (2, 2, 2, 2))
        result, owners = self.check('frontend_handlerMPBots', move, 1, 2, 2, [])
        self.assertEqual((result, owners[2::3]), (1, (0, 0, 0, 0)))

    def test_flag(self):
        for script in ['Show', 'Hide', None]:
            result, name, _ = self.check('frontend_handlerMPBots', flag, script)
            self.assertEqual((result, name), (int(script != 'Show'), 'FlagF1'))

    def test_join(self):
        unit = 'frontend_shellManagerScreens'
        for args in [(0, 0), (1, 1)]:
            self.assertEqual(self.check(unit, join, *args), (2, []))
        count, log = self.check(unit, join, 1, 0)
        self.assertEqual(count, 2)
        self.assertIn(('push', ENG, 'MPJoin.fng', PKG, 8), log)
        self.assertIn((POPPED, ENG, BUTTON), log)

    def test_movie_controls(self):
        for key, checks in [(None, 4), ((0, 112), 1), ((1, 119), 4)]:
            ok, log = self.check('frontend_shellManager', controls, key)
            self.assertEqual((ok, log[0], len(log)), (int(not key), ('update', 1), checks + 1))

    def test_movie_playback(self):
        for shell, exists, pause, demo, lang in [
            (0, 1, 1, 0, 0), (1, 0, 1, 0, 0), (1, 1, 1, 0, 0), (1, 1, 0, 1, 1), (1, 1, 1, 1, 2),
        ]:
            ok, path, updated, log = self.check('frontend_shellManager', movie, shell, exists, pause, demo, lang)
            self.assertEqual((ok, path, updated), (shell and exists, 'test.MAD' if shell else 'test.bik', ok))
            self.assertEqual([c[1] for c in log if c[0] == PAUSE], [1, 0] if pause and ok else [])
            self.assertEqual(any(c[0] == SUBTITLE for c in log), ok and (not demo or lang == 2))
            if ok:
                self.assertEqual(next(c[-1] for c in log if c[0] == PLAY), addr(CALLBACK))

    def test_localizer(self):
        for state in ('null', 'loaded', 'absent', 'invalid', 'valid'):
            result, log = self.check('frontend_shellManagerScreens', locale, state)
            self.assertEqual(result, 0 if state == 'valid' else 0xFFFFFFFF)
            if state in ('null', 'loaded'):
                self.assertEqual(log, [])
            else:
                self.assertIn(('load', 'Global@en@labels'), log)
                self.assertEqual([c[1] for c in log if c[0].startswith('TLT_Force')], [1, 0])
            self.assertEqual(('TLT_CloseFile__FPv', STREAM) in log, state in ('invalid', 'valid'))

    def test_shell_sounds(self):
        for shell, event, name in [(1, 1, 'ToggleOn'), (1, 16, 'TypeKeyEnd'), (0, 8, 'MenuSelect'),
                                    (0, 9, 'Pause'), (1, 12, None), (0, 13, None)]:
            expected = [('alias', name), ('send', 0x12345678)] if name else []
            self.assertEqual(self.check('frontend_shellManagerScreens', sound, shell, event), expected)
