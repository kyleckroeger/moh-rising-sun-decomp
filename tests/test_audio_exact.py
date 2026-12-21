"""Isolated PowerPC checks of reconstructed sound entries and EA audio decoders."""
import struct
import unittest
from itertools import product

import test_explosion_grenade as ppc
from test_sound_controls import DATA, OBJ, OTHER, VTABLE, Run, addr, memory, native


def clear(r):
    def memset():
        r.u.mem_write(r.rr(3), bytes([r.rr(4) & 255]) * r.rr(5))
        return r.rr(3)

    r.at('memset', memset)


def entry(r, case):
    reverse, count = case
    clear(r)

    def random():
        # Return the first signed 64-bit bound already in r3:r4.
        r.tracecall('bounds', *(r.rr(i) for i in range(3, 7)))

    r.at('MathFunRandomI64__Fxx', random)
    r.u.mem_write(OBJ, b'\x5a' * 0xd8)
    r.u.mem_write(VTABLE, b'\xa5' * 0xd8)
    r.call('__10SoundEntry', OBJ)
    initial = memory(r, OBJ, 0xd8)
    columns = [
        (0xbc1069ff, 2, 0x81230000), (0x55c19453, 1, 0xf3000000),
        (0x20ad4490, 3, 0x12345678), (0x7fff5f24, 4, 0x80000001),
        (0x9f89304e, 0, 0x01000000), (0x016db2d0, 1, 0),
        (0xa2bf7614, 2, 3000 << 16), (0x9eb2494d, 2, 4500 << 16),
        (0xceb353d1, 1, 25 << 24), (0xf2be6c88, 1, 80 << 24),
        (0x80d01564, 5, 0x3f400000), (0x4045bdb6, 2, 2 << 16),
        (0x7c4882ef, 2, 9 << 16), (0xbd78c7a3, 2, 0),
        (0x67b36715, 2, 32 << 16), (0x986307c7, 6, 0x12340000),
        (0xb1d72e09, 7, 0x56780000), (0xffffffff, 1, 0),
    ]
    if reverse:
        columns.reverse()
    for i, (crc, kind, value) in enumerate(columns):
        r.wr(DATA + i * 4, value)
        r.wr(OTHER + i * 12, crc, kind, i * 4)
    result = r.call('SetSoundEntry__10SoundEntryPUcP9ColumnMapi',
                    OBJ, DATA, OTHER, len(columns) if count is None else count)
    r.call('copyData__10SoundEntryRC10SoundEntry', VTABLE, OBJ)
    return initial, memory(r, OBJ, 0xd8), memory(r, VTABLE, 0xd8), result, r.trace


def generic_patch(r, extra):
    clear(r)
    r.at('SND_attrsetdef', lambda: r.tracecall('defaults', r.rr(3)))
    r.u.mem_write(addr('sndgs') + 0x2cc, struct.pack('>36H', *range(36)))
    r.u.mem_write(DATA, b'GSTR\0\0\0\0' + extra + b'\xff')
    name = ('SNDI_patchtohdrgen__FPvPQ29Sndgendef14GENTAGGEDPATCH'
            'P15SNDSAMPLEFORMATP13SNDSAMPLEATTRP13SNDSAMPLEDESC')
    r.call(name, 0, DATA, OBJ, OTHER, VTABLE)
    return memory(r, OBJ, 4), memory(r, OTHER, 104), memory(r, VTABLE, 28), r.trace


def resample(r, case):
    pitch, started, lead, source = case
    r.wr(OBJ + 8, VTABLE if source is not None else 0)
    r.u.mem_write(OBJ + 26, b'\x02')
    r.wr(OBJ + 28, pitch, 0x4000, 0x80001004, (started << 16) | lead)
    r.wf(OBJ + 44, 1.0, 2.0, 3.0, 4.0)
    r.wf(DATA, *range(40))
    r.wf(OTHER, *range(40, 80))

    def process():
        r.tracecall('source', *(r.rr(i) for i in range(3, 8)))
        if source > 0:
            r.wf(r.rr(6), *[float(i + 100) for i in range(r.rr(4))])
        return source

    def interpolate():
        r.tracecall('interpolate', *(r.rr(i) for i in range(3, 10)), r.rd(r.rr(7)))
        r.wr(r.rr(6), 6)
        r.wr(r.rr(7), 0xabcd0000)

    r.wr(VTABLE, r.callback(0x80001000, process))
    r.callback(0x80001004, interpolate)
    result = r.call('SFILTER_rsf__FPviT0T0i', OBJ, 8, DATA, OTHER, 0)
    return result, r.trace, memory(r, OBJ, 60), memory(r, DATA, 160), memory(r, OTHER, 160)


def modules(r, case):
    version, connected = case
    clear(r)
    header = addr('filehead')
    r.u.mem_write(header + 2, bytes([version]))
    r.wr(header + 12, 10)
    r.wr(header + 36, connected)
    r.wr(addr('validstructoutputs'), 2)
    r.u.mem_write(addr('sndmix') + 5, b'\x02')
    r.wr(addr('modlist'), DATA)
    r.wr(addr('conlist'), OTHER)
    r.u.mem_write(addr('sndfx'), b'\x5a' * 1924)
    blocks = bytearray()
    for kind in (1, 2, 3, 4, 5, 6, 7, 8, 9, 0):
        output = 0x21 if kind == 9 and version > 10 else int(kind > 0)
        size = r.rd(addr('filtermodsizetable') + 4 * kind)
        blocks.extend(bytes([kind, output, 0, 3, 0, 5, 0, 7])[:size])
    r.u.mem_write(DATA, bytes(blocks))
    r.wr(OTHER, 9, 1, 0x01020000)
    allocation = OBJ

    def alloc():
        nonlocal allocation
        start = allocation
        allocation += r.rr(3)
        r.tracecall('allocation', r.rr(3))
        return start

    def modify(stage):
        r.tracecall(stage, r.rr(3), memory(r, r.rr(4), 16))

    r.at('SNDMEMI_allocz__Fi', alloc)
    r.at('SFILTER_connect', lambda: r.tracecall('connect', *(r.rr(i) for i in range(3, 7))))
    for name in ppc.symbols:
        if name.startswith('SFILTER_create'):
            r.at(name, lambda stage=name: r.tracecall(stage, r.rr(3)))
        if name.startswith('SFILTER_modify'):
            r.at(name, lambda stage=name: modify(stage))
    r.call('SNDMIXI_initfx__FiPv', 32000, DATA)
    return (r.trace, memory(r, OBJ, allocation - OBJ), memory(r, addr('sndfx'), 1924),
            r.rd(addr('FXfilterindex')), memory(r, addr('pheaderinfo'), 20))


def xa(r, case):
    raw, frames, requests = case
    encoded = bytes([0x21]) + bytes(range(14))
    if raw:
        encoded = b'\xee' + struct.pack('>30h', *range(-15, 15))
    r.u.mem_write(DATA, encoded * 3)
    r.wr(OBJ + 8, frames, 3 * len(encoded))
    r.wf(OBJ + 0x98, 2.0, -3.0)
    r.wr(OBJ + 0xa0, DATA)
    results = []
    for index, request in enumerate(requests):
        out = OTHER + index * 512 + 8
        r.wr(VTABLE, out)
        n = r.call('Decode__Q23Snd12CEAXABLKDecfPPfi', OBJ, VTABLE, request)
        results.append((n, memory(r, OBJ, 0xa8), memory(r, out - 8, 384)))
    return results


def microtalk(r, case):
    frame, huffman, grid, seed = case
    r.u.mem_write(DATA, bytes([seed, 0x13, 0x27, 0x40, 0x09, 0x55, 0x08, 0]) * 256)
    r.wr(OBJ, DATA, seed, 8, grid, 64 if huffman else 0)
    r.wf(OBJ + 0x14, *[float(i + 1) for i in range(64)])
    r.u.mem_write(OTHER, b'\xa5' * 432)
    if frame:
        r.call('decodemut__3SndPQ23Snd15UTALKSTATE_CODA', OBJ)
    else:
        r.call('readsamples__3SndPQ23Snd15UTALKSTATE_CODAiPfi', OBJ, huffman, OTHER, grid + 1)
    return memory(r, OBJ, 0xd44), memory(r, OTHER, 432)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run the PowerPC checks')
class AudioExact(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, run, cases):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build the audio units first')
        for case in cases:
            with self.subTest(unit=unit, case=case):
                self.assertEqual(run(Run(), case), run(Run(path), case))

    def test_entry(self):
        self.check('sound_entry', entry, product([0, 1], [-1, 0, 7, None]))

    def test_generic_patch(self):
        self.check('sound_sgparse', generic_patch, [
            b'', bytes([130, 1, 2, 132, 2, 0xac, 0x44, 133, 1, 42, 160, 1, 7]),
            bytes([20, 2, 4, 5, 20, 1, 3, 100, 1, 0, 254, 130, 1, 3]),
        ])

    def test_resampling(self):
        self.check('sound_sfrsf_process', resample, product(
            [0x10000, 0xc000], [0, 1], [0, 2], [None, -1, 8]))

    def test_modules(self):
        self.check('sound_sfxrevc_modules', modules, product([10, 11], [0, 1]))

    def test_xa(self):
        for unit in ('eaxadecf_decode', 'eaxadecf_blocks', 'eaxadecf_raw'):
            self.check(unit, xa, product([0, 1], [0, 7, 28, 71], [(56,), (5, 12, 34, 40)]))

    def test_microtalk(self):
        for frame, unit in enumerate(('mtdecf_samples', 'mtdecf_frame')):
            self.check(unit, microtalk, product([frame], [0, 1], [0, 1], [0, 0x23, 0x55]))
