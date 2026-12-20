"""PowerPC checks for instance setup and EAGL model enumeration in GR8E69."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, HEADER, TABLE, DEFS, MODELS, FILE, DATA, RESOURCE, DYNAMIC, TEXTURES, HEAP = [
    0x10100000 + i * 0x10000 for i in range(11)
]
LOAD = 'LoadInstDef__Q212CCompartment14CInstanceModelP11InstanceDefiP8CRtcFileP9CPTHeader'


def allocator(r):
    blocks = []

    def allocate():
        block = HEAP + 256 * len(blocks)
        size = r.rr(3)
        blocks.append(size)
        r.tracecall('new', size)
        return block

    r.at('__builtin_new', allocate)
    r.at('__builtin_delete', lambda: r.tracecall('delete', r.rr(3)))
    return blocks


def instances(r, count):
    r.wr(OBJ + 0xA8, HEADER)
    r.wr(HEADER + 0x2C, MODELS if count else 0)
    r.wr(HEADER + 0x34, TABLE)
    r.wr(MODELS, 7)
    r.wr(TABLE, count, DEFS, DEFS + 96, DEFS + 192)
    allocator(r)
    r.at(LOAD, lambda: r.tracecall('definition', *(r.rr(i) for i in range(3, 8)),
                                  memory(r, r.rr(3), 32)))
    r.call('InitInstances__12CCompartmentP8CRtcFile', OBJ, FILE)
    return r.trace, r.rd(OBJ + 0xFC), r.rd(OBJ + 0x100)


def definition(r, size, reserve, rtc, symbols, textures):
    r.wr(HEADER + 8, *textures)
    r.wr(DEFS, TABLE, reserve)
    r.wr(TABLE, 2, DATA, size, DATA + 0x100, 12)
    r.wr(FILE, FILE + 64)
    r.wr(FILE + 64 + 16, 1)
    r.wr(FILE + 64 + 24, 7, DATA + 0x400, 0)
    r.string_stubs()
    blocks = allocator(r)

    def load():
        r.tracecall('memory', *(r.rr(i) for i in range(4, 8)))
        r.wr(RESOURCE, 1, 0, DYNAMIC)
        r.wr(r.rr(3), RESOURCE)
        return r.rr(3)

    def next_symbol():
        cursor, symbol = r.rr(5), r.rr(6)
        i = r.rd(cursor)
        r.tracecall('next', r.rr(3), r.rr(4), i)
        if i >= len(symbols):
            return 0
        r.wr(cursor, i + 1)
        r.wr(symbol + 8, symbols[i])
        return 1

    r.at('LoadFromMemory__Q24EALA10EAGLLoaderPvUiT1PCc', load)
    r.at('GetNextSymbol__CQ24EAGL13DynamicLoaderPCcRiRQ34EAGL13DynamicLoader6Symbol', next_symbol)
    r.at('SetTextures__Q24EAGL5ModelPCc', lambda: r.tracecall('textures', r.rr(3), r.rr(4)))
    r.at('Release__Q24EAGL13DynamicLoader', lambda: r.tracecall('release', r.rr(3)))
    r.call(LOAD, OBJ, DEFS, 7, FILE if rtc else 0, HEADER)

    def vector(base):
        return [r.rd(p) for p in range(r.rd(base), r.rd(base + 4), 4)]

    return blocks, r.trace, vector(OBJ), vector(OBJ + 16), r.rd(RESOURCE)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class CompartmentInstances(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, fn, *args):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        original = fn(Run(), *args)
        self.assertEqual(original, fn(Run(path), *args))
        return original

    def test_definition_keys_and_empty_storage(self):
        self.assertEqual(self.check('compartment_instances', instances, 0), ([], 0, 0))
        calls, first, finish = self.check('compartment_instances', instances, 3)
        self.assertEqual((first, finish), (HEAP, HEAP + 96))
        self.assertEqual(calls, [('new', 96)] + [
            ('definition', HEAP + i * 32, DEFS + i * 96, 7 + i, FILE, HEADER, bytes(32))
            for i in range(3)
        ])

    def test_reserve_before_checking_size(self):
        for size in (0, -1):
            state = self.check('compartment_instance_load', definition, size, 3, True, [], (0, 0))
            self.assertEqual(state, ([12, 12], [('new', 12), ('new', 12)], [], [], 0))

    def test_model_iteration_and_loader_retention(self):
        model_type = addr('_Q24EAGL13DynamicLoader.ModelType')
        for rtc, symbols, textures in [
            (True, [MODELS, MODELS + 256], (TEXTURES, 128)),
            (False, [MODELS], (TEXTURES, 0)),
            (True, [MODELS], (0, 128)),
            (False, [], (TEXTURES, 128)),
        ]:
            with self.subTest(rtc=rtc, symbols=symbols, textures=textures):
                state = self.check('compartment_instance_load', definition, 64, 1, rtc, symbols, textures)
                blocks, trace, models, loaders, refs = state
                self.assertEqual((models, loaders, refs), (symbols, [RESOURCE], 1))
                self.assertEqual(blocks, [4, 4, 8] if len(symbols) > 1 else [4, 4])
                expected = [('memory', DATA, 64, DATA + 0x400 if rtc else 0, 0)]
                for i, model in enumerate(symbols):
                    expected.append(('next', DYNAMIC, model_type, i))
                    if all(textures):
                        expected.append(('textures', model, TEXTURES))
                expected.extend([('next', DYNAMIC, model_type, len(symbols)), ('release', DYNAMIC)])
                self.assertEqual([t for t in trace if t[0] not in ('new', 'delete')], expected)
