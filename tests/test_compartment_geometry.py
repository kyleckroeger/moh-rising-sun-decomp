"""Compare GR8E69 and native compartment geometry bindings and symbol lookups."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, ROOT, TABLE, GROUP, MAP, SLOTS, MODELS, MODEL, VAR, TEXT, DATA, SYMBOLS = [
    0x10100000 + i * 0x10000 for i in range(12)
]
GEOM = 'InitGeomExt__12CCompartmentP13PartitionNode'
NODES = GEOM + 'iPQ24EAGL5ModelRi'
LOOKUP = 'GetVariableFromSymbolLookup__H1ZPv_12CCompartmentRX01PCcT2i_v'
BUCKETS = SYMBOLS + 4 + 12 * 4096


def models(r, *tables):
    r.wr(OBJ + 0xBC, MODELS, MODELS + 4 * len(tables))
    for i, variables in enumerate(tables):
        model = MODEL + i * 256
        r.wr(MODELS + 4 * i, model)
        r.wr(model, VAR + i * 256, len(variables))
        for j, (name, flags) in enumerate(variables):
            offset = i * 256 + j * 16
            r.cstring(TEXT + offset * 4, name)
            r.wr(VAR + offset, TEXT + offset * 4, flags, 0, DATA + offset)


def nodes(r):
    # Recurse through a branch and a nested branch with one null child.
    r.wr(ROOT + 72, ROOT + 256, ROOT + 512)
    r.wr(ROOT + 512 + 72, 0, ROOT + 768)
    for leaf, offset in [(ROOT + 256, 0), (ROOT + 768, 256)]:
        r.wr(leaf + 4, 1)
        r.wr(leaf + 72, TABLE + offset)
        r.wr(TABLE + offset, 2, 0, GROUP + offset)
    r.wr(GROUP, 2, 3, 0, 0, 0, 0, 1, 0, 0, 0, 0)
    r.wr(GROUP + 256, 1, 2, 0, 0, 0, 0)
    r.wr(addr('g_pGeomExtMap'), MAP)
    r.wr(MAP, 4, 0, SLOTS)
    r.wr(DATA, 5)
    r.call(NODES, OBJ, ROOT, 0, MODEL, DATA)
    empty = r.rd(DATA), r.rd(MAP + 4)
    r.call(NODES, OBJ, ROOT, 1, MODEL, DATA)
    return empty, r.rd(DATA), r.rd(MAP + 4), [r.rd(SLOTS + 4 * i) for i in range(8)]


def geometry(r):
    models(r, [('I______12x', 1), ('C' + '_' * 18 + '12', 0), ('unused', 1)], [])
    r.wr(MODEL + 0x9C, 13)
    r.wr(MODEL + 256 + 0x9C, 4)
    r.wr(GROUP, 0xCAFE, 0xBEEF)

    def allocate():
        r.tracecall('alloc', r.rr(4), r.rr(5))
        return SLOTS

    def bind():
        # The recursive overload is checked separately. Supply its two output slots.
        current = r.rd(addr('g_pGeomExtMap'))
        r.tracecall('bind', r.rr(4), r.rr(5), r.rr(6), r.rd(current), r.rd(current + 4))
        if r.rr(5) == 0:
            r.wr(r.rd(current + 8) + 12 * 8, GROUP, GROUP + 4)
            r.wr(current + 4, 2)
            r.wr(r.rr(7), 2)

    r.at('DWI_alloc', allocate)
    r.at(NODES, bind)
    r.at('DWI_free', lambda: r.tracecall('free', r.rr(3), r.rd(addr('g_pGeomExtMap'))))
    r.call(GEOM, OBJ, ROOT)
    return r.trace, r.rd(GROUP), r.rd(GROUP + 4)


def strings(r):
    r.string_stubs()

    def compare():
        a, b, count = r.text(r.rr(3)), r.text(r.rr(4)), r.rr(5)
        return (a[:count] > b[:count]) - (a[:count] < b[:count])

    def fmt():
        template = r.text(r.rr(4))
        result = template % (r.rr(5) if template == '%d' else r.text(r.rr(5)))
        r.cstring(r.rr(3), result)
        r.tracecall('format', result)
        return len(result)

    r.at('strncmp', compare)
    r.at('sprintf', fmt)


def build(r, negative=False):
    strings(r)
    if negative:
        models(r, [('MOHM_F', 1)])
    else:
        models(r, [('other', 1), ('MOHM_A', 0), ('skip', 1), ('MOHM_A', 1)], [('MOHM_A', 2)])
    r.wr(OBJ + 0x38, TABLE)
    r.u.mem_write(SYMBOLS, bytes([0xA5]) * 65540)
    r.at('__builtin_delete', lambda: r.tracecall('delete', r.rr(3)))
    r.at('DWI_alloc', lambda: r.tracecall('alloc', r.rr(4), r.rr(5)) or SYMBOLS)
    r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)) or r.rr(3))
    r.call('BuildSymbolLookup__12CCompartment', OBJ)
    if negative:
        return r.rd(SYMBOLS + 4), r.rd(BUCKETS - 3744 * 4)
    entries = [tuple(r.rd(SYMBOLS + 4 + i * 12 + j) for j in (0, 4, 8)) for i in range(3)]
    buckets = [r.rd(BUCKETS + k * 4) for k in (0, 0x2A7, 0xC56)]
    return r.trace, r.rd(OBJ + 0x38), r.rd(SYMBOLS), entries, buckets


def lookup(r, case):
    strings(r)
    models(r, [('MOHM_A', 1), ('other', 1), ('MOHM_B', 0), ('MOHM_A', 2)])
    r.wr(OBJ + 0x38, SYMBOLS)
    # A colliding bucket and two different names with the same full key.
    if case == 'chain':
        key = 0x26F542A7
        r.wr(BUCKETS + 0x2A7 * 4, SYMBOLS + 4)
        r.wr(SYMBOLS + 4, key + 4096, 0, SYMBOLS + 16)
        r.wr(SYMBOLS + 16, key, VAR + 16, SYMBOLS + 28)
        r.wr(SYMBOLS + 28, key + 4096, 0, SYMBOLS + 40)
        r.wr(SYMBOLS + 40, key, VAR + 48, 0)
    elif case == 'immutable':
        r.wr(BUCKETS + 0x3CE * 4, SYMBOLS + 4)
        r.wr(SYMBOLS + 4, 0x678943CE, VAR + 32, 0)
    r.cstring(TABLE, {'immutable': 'MOHM_B', 'missing': 'MOHM_D'}.get(case, 'MOHM_%s'))
    r.cstring(TABLE + 64, 'A')
    r.wr(TABLE + 128, 0xCAFEBABE)
    suffix = TABLE + 64 if case in ('chain', 'fallback') else 0
    r.call(LOOKUP, OBJ, TABLE + 128, TABLE, suffix, 0)
    return r.rd(TABLE + 128), r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class CompartmentGeometry(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, fn, *args):
        path = native('compartment_' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build compartment_' + unit + ' first')
        original = fn(Run(), *args)
        self.assertEqual(original, fn(Run(path), *args))
        return original

    def test_range_end(self):
        def run(r):
            r.wr(TABLE, 0, 3, 100, 0, 7, 0, 20, 0, 42)
            result = [r.call('_GetGeomRangeEnd__FRC11PrimerTablei', TABLE, k) for k in (7, 20, 42, 99)]
            r.wr(TABLE + 4, 0)
            return result + [r.call('_GetGeomRangeEnd__FRC11PrimerTablei', TABLE, 99)]

        self.assertEqual(self.check('geom_end', run), [20, 42, 100, 7, 100])

    def test_map_capacity_and_indices(self):
        def run(r):
            r.wr(MAP, 23)
            return (r.call('capacity__C11VariableMap', MAP),
                    r.call('index__11VariableMapii', 12, 0),
                    r.call('index__11VariableMapii', 12, 1))

        self.assertEqual(self.check('variable_map', run), (184, 24, 25))

    def test_recursive_slots(self):
        empty, count, used, slots = self.check('geom_nodes', nodes)
        self.assertEqual((empty, count, used), ((5, 0), 11, 6))
        self.assertEqual(slots, [0, 0, GROUP + 36, GROUP + 40, GROUP + 272, GROUP + 276,
                                 GROUP + 16, GROUP + 20])

    def test_variable_binding(self):
        trace, first, second = self.check('geom_ext', geometry)
        self.assertEqual((first, second), (DATA, 0))
        self.assertEqual(trace, [
            ('alloc', 104, 1024), ('bind', ROOT, 0, MODEL, 13, 0), ('free', SLOTS, 0),
            ('alloc', 32, 1024), ('bind', ROOT, 1, MODEL + 256, 4, 0), ('free', SLOTS, 0),
        ])

    def test_negative_bucket(self):
        # The target uses a signed remainder, so this slot precedes bucket zero.
        result = self.check('symbol_build', build, True)
        self.assertEqual(result, (0xAE52D160, SYMBOLS + 4))

    def test_symbol_rebuild(self):
        trace, table, count, entries, buckets = self.check('symbol_build', build)
        self.assertEqual(trace, [('delete', TABLE), ('alloc', 65540, 1024),
                                 ('format', '0'), ('format', '0'), ('format', '1')])
        self.assertEqual((table, count), (SYMBOLS, 3))
        self.assertEqual(entries, [(0x26F542A7, VAR + 16, 0), (0x26F542A7, VAR + 48, SYMBOLS + 4),
                                   (0x11D2DC56, VAR + 256, 0)])
        self.assertEqual(buckets, [0, SYMBOLS + 16, SYMBOLS + 28])

    def test_lookup_and_fallback(self):
        for case, value in [('chain', DATA + 48), ('fallback', DATA), ('immutable', 0), ('missing', 0)]:
            with self.subTest(case=case):
                result, trace = self.check('symbol_lookup', lookup, case)
                self.assertEqual(result, value)
                names = [text for _, text in trace if text != '0']
                self.assertEqual(len(names), {'chain': 1, 'fallback': 2}.get(case, 0))
