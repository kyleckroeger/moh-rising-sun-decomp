"""Original/native GR8E69 checks for level texture and symbol helpers."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, native, addr, memory, trace

MODEL, TABLE, NAMES, RESULT, FILE = [0x10100000 + i * 0x10000 for i in range(5)]


def shapes(r, operation, mode):
    r.string_stubs()
    r.wr(MODEL + 0xbc, TABLE, 1)
    r.cstring(NAMES, 'ABC')
    r.cstring(NAMES + 16, 'DEF')
    # Two TARs, the second using a nonzero variation offset, then a sentinel.
    r.wr(TABLE, NAMES, 2, 0x10160000, 0x10170000, 0x00020200, 0)
    if operation == 'list':
        name = {'null': 0, 'absent': NAMES + 16, 'hit': NAMES}[mode]
        r.call('GetTARList__CQ24EAGL5ModelPCc', RESULT, MODEL, name)
        return struct.unpack('>5I', memory(r, RESULT, 20))
    r.wr(FILE + 8, 1)
    r.wr(FILE + 20, 128)
    r.at('SHAPE_longname', lambda: NAMES if mode == 'long' else 0)
    r.at('SHAPE_name', lambda: r.u.mem_write(r.rr(5), b'DEF ' if mode == 'miss' else b'ABC '))
    trace(r, 'SwapShape__Q24EAGL3TARPC5SHAPE', 2)
    r.call('SetTextures__Q24EAGL5ModelPCc', MODEL, 0 if mode == 'clear' else FILE)
    return r.trace


def animate(r, compressed, settings):
    r.wr(addr('_9AnimShape.ms_initMap') + 4, TABLE)
    if settings:
        r.wr(TABLE + 4, TABLE + 32)
        r.wr(TABLE + 48, 0xABCD, ord('P'))
        r.wf(TABLE + 56, 12.5)
    r.wr(FILE + 8, 4)
    r.wr(FILE + 20, 128, 0, 256, 0, 384, 0, 512)
    r.wr(FILE + 128, 0x80000000 if compressed else 0)
    r.at('SHAPE_name', lambda: r.u.mem_write(r.rr(5), b'ABCD'))
    r.at('HexStrToInt__FPCc', lambda: 0xABCD)
    trace(r, 'SHAPE_depth', 1)
    trace(r, 'SHAPE_size', 1)
    r.call('Init__9AnimShapeR9ShapeFile', MODEL, FILE)
    return struct.unpack('>5s3B3I2f3I', memory(r, MODEL, 40)), r.trace


def registration(r, mode):
    r.string_stubs()
    r.wr(addr('_11CStaticMesh.m_shapesRegistered'), int(mode == 'already'))
    r.wr(addr('_11CStaticMesh.m_pSingleFrameTextures'), 0)
    r.wr(FILE + 20, 128)
    r.wr(0x802c5d20, NAMES)  # File-local SHAPE_SYMBOLPREFIX in staticmesh.cpp
    r.cstring(NAMES, 'SHAPE:')

    def load():
        r.tracecall('load', r.text(r.rr(3)))
        return FILE

    def first():
        r.cstring(r.rr(3), 'sample.gsh')
        return mode != 'empty'

    def registered():
        r.tracecall('search', r.text(r.rr(3)))
        r.wr(r.rr(4), int(mode == 'exists'))

    r.at('TLT_LoadFileFromLevelBigFile__FPCcPi', load)
    r.at('TLT_FindFirstExtension__FR15TLT_FindExtDataPc', first)
    r.at('TLT_FindNextExtension__FR15TLT_FindExtData', lambda: 0)
    r.at('SHAPE_name', lambda: r.u.mem_write(r.rr(5), b'ABCD'))
    r.at('GetRegisteredVar__Q24EAGL13DynamicLoaderPCcRb', registered)
    r.at('RegisterVar__Q24EAGL13DynamicLoaderPCcPv',
         lambda: r.tracecall('register', r.text(r.rr(3)), r.rr(4)))
    r.call('RegisterAllTextures__11CStaticMesh')
    return r.rd(addr('_11CStaticMesh.m_shapesRegistered')), r.rd(addr('_11CStaticMesh.m_pSingleFrameTextures')), r.trace


def find_variable(r, name, method, count):
    r.string_stubs()
    r.wr(TABLE, MODEL, count)
    r.cstring(NAMES, 'PREFIX')
    r.cstring(NAMES + 20, 'MOHMatrix')
    r.wr(MODEL, NAMES)
    r.wr(MODEL + 16, NAMES + 20)
    r.cstring(NAMES + 40, name)
    r.call(method + '__CQ34EAGL5Model13VariableTablePCc', RESULT, TABLE, NAMES + 40)
    return r.rd(RESULT)


def message(r, mode):
    r.wr(addr('_4EAGL.gPrintVerboseness'), 3)
    r.cstring(NAMES, 'value %d')
    r.wr(addr('_impure_ptr'), TABLE)
    r.rw(13, addr('_impure_ptr') + 0x7b04)
    r.wr(TABLE + 8, FILE)

    def record(reg):
        args = r.rr(reg)
        r.tracecall('print', r.text(r.rr(reg - 1)), r.rd(r.rd(args + 8) + 8))
        return 17

    r.wr(addr('gPrintHandler'), r.callback(0x80001180, lambda: record(4)) if mode == 'callback' else 0)
    r.at('vfprintf', lambda: record(5))
    r.at('memcpy', lambda: r.u.mem_write(r.rr(3), memory(r, r.rr(4), r.rr(5))) or r.rr(3))
    result = r.call('PrintMessage__4EAGLiPCce', 4 if mode == 'quiet' else 3, NAMES, 123)
    return result, r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for the PowerPC checks')
class LevelSetup(unittest.TestCase):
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
        expected = fn(Run(), *args)
        self.assertEqual(expected, fn(Run(native(unit)), *args))
        return expected

    def test_texture_list(self):
        for mode in ('null', 'absent', 'hit'):
            words = self.check('eagl_model_tars', shapes, 'list', mode)
            self.assertEqual(words, (NAMES, 2, 96, TABLE + 8, TABLE + 16) if mode == 'hit' else (0,) * 5)

    def test_shape_assignment(self):
        for mode in ('clear', 'short', 'long', 'miss'):
            events = self.check('eagl_model_textures', shapes, 'set', mode)
            self.assertEqual(len(events), 0 if mode == 'miss' else 2)
            if events:
                self.assertEqual([x[1] for x in events], [0x10160000, 0x10170060])
                self.assertEqual(events[0][2], 0 if mode == 'clear' else FILE + 128)

    def test_animation_buffers(self):
        for compressed in (False, True):
            for settings in (False, True):
                fields, events = self.check('animshape_init', animate, compressed, settings)
                self.assertEqual(fields[1], ord('P' if settings else 'L'))
                self.assertEqual(fields[6], 2 if compressed else 4)
                self.assertEqual(len(events), 3 if compressed else 0)

    def test_mesh_registration(self):
        for mode in ('already', 'empty', 'exists', 'new'):
            flag, file, events = self.check('mesh_register_textures', registration, mode)
            self.assertEqual((flag, file), (1, 0 if mode == 'already' else FILE))
            self.assertEqual([e[0] for e in events].count('register'), int(mode == 'new'))

    def test_variable_prefix(self):
        for count, name, first, end in [(2, 'PRE', 0, 16), (2, 'MOHM', 16, 32),
                                        (2, 'missing', 32, 32), (2, '', 0, 32), (0, 'PRE', 0, 0)]:
            with self.subTest(name=name, count=count):
                self.assertEqual(self.check('eagl_model_variables', find_variable, name, 'find_first', count),
                                 MODEL + first)
                self.assertEqual(self.check('eagl_model_variable_end', find_variable, name, 'find_end', count),
                                 MODEL + end)

    def test_print_dispatch(self):
        for mode in ('quiet', 'callback', 'stdout'):
            result, events = self.check('eagl_print', message, mode)
            self.assertEqual(result, 0 if mode == 'quiet' else 17)
            if events:
                self.assertEqual(events[0][2], 123)
