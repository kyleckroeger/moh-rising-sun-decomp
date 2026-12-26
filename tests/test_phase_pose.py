"""GR8E69 PowerPC checks for phase samples, pose maps and guarded palette evaluation."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native

OBJ, DATA, BANK, PALETTE, DOFS, VALUES, OUT = [0x10100000 + i * 0x10000 for i in range(7)]
PHASE = 'Q28EAGLAnim11FnPhaseChan'
POSE = 'Q28EAGLAnim10FnPoseAnim'
MAP = 'PQ28EAGLAnim13AnimMemoryMap'


def phase(r, flags, num_cycles, frame):
    r.wr(DATA + 4, (9 << 16) | 3)
    r.u.mem_write(DATA + 8, bytes([flags, num_cycles]))
    r.u.mem_write(DATA + 10 + max(2, num_cycles), bytes([0, 85, 170, 255] * 4))
    r.call('SetAnimMemoryMap__' + PHASE + MAP, OBJ, DATA)
    ptr = r.call('GetPhaseChan__' + PHASE, OBJ)
    ok = r.call('GetLength__C' + PHASE + 'Rf', OBJ, OUT)
    length = r.rf(OUT, 1)[0]
    r.fw(1, 40)
    r.fw(2, frame)
    r.call('Eval__' + PHASE + 'ffPf', OBJ, OUT)
    return ptr, ok, length, r.rf(OUT, 1)[0], memory(r, OBJ + 16, 9)


def palette(r, frames):
    # Two quaternions followed by two padded triples. Remap each into a different output slot.
    r.wr(OBJ + 12, DATA)
    r.wr(DATA + 4, (4 << 16) | (1 << 8), DATA + 16, DATA + 20)
    r.u.mem_write(DATA + 16, struct.pack('>4B4H', 2, 0, 1, 3, 1, 5, 9, 13))
    r.wr(BANK + 12, PALETTE)
    r.wr(PALETTE, VALUES, DOFS, 0x04020200)
    r.u.mem_write(DOFS, struct.pack('>4H', 16, 4, 8, 20))
    for i in range(4):
        r.wf(VALUES + 64 * i, 0, 0, 0, (-1)**i, 0, i, 0, 1,
             i * 16, i + 1, i + 2, 999, i * 32, i, i, 888)
    r.at('sqrtf', r.sqrt)
    snapshots = []
    for frame in frames:
        r.wf(OUT, *([-99] * 24))
        r.fw(1, frame)
        ok = r.call('EvalPose__' + POSE + 'fPCQ28EAGLAnim15PosePaletteBankPf', OBJ, BANK, OUT)
        snapshots.append((ok, r.rd(OBJ + 16) >> 16, r.rf(OUT, 24)))
    return snapshots


def lifecycle(r):
    r.wr(DATA, 0xAABB1234)
    r.call('__' + POSE, OBJ)
    r.call('SetAnimMemoryMap__' + POSE + MAP, OBJ, DATA)
    ok = r.call('GetLength__C' + POSE + 'Rf', OBJ, OUT)
    checksum = r.call('GetTargetCheckSum__C' + POSE, OBJ)
    return r.rd(OBJ), r.rd(OBJ + 8), r.rd(OBJ + 12), checksum, ok, r.rf(OUT, 1)[0]


def init_map(r):
    r.u.mem_write(DATA - 16, bytes([0xAA]) * 32)
    r.call('InitAnimMemoryMap__Q28EAGLAnim8PoseAnim' + MAP, DATA)
    return r.rd(DATA - 16), memory(r, DATA - 12, 28)


def destroy(r, cls, flags):
    r.wr(addr('_12EAGLInternal.EAGLFree'), 0x80001000)
    r.hooks[0x80001000] = lambda: r.tracecall('free', r.rr(3), r.rr(4))
    r.call('_._' + cls, OBJ, flags)
    return r.trace, r.rd(OBJ)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class PhaseAndPose(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def compare(self, unit, fn, *args):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        result = fn(Run(path), *args)
        self.assertEqual(result, fn(Run(), *args))
        return result

    def test_phase_rates_and_wrapping(self):
        for flags, cycles, frame, rate, expected in [
            (0, 0, 1.5, 1, 0), (1 | 16, 1, 3, 2, 0), (32, 3, 1, 4, -150),
            (64, 4, 4, 8, -120), (8 | 16, 3, 2.5, 1, 120),
            (2, 1, 10.5, 1, 120), (2, 4, -1.25, 1, -30),
        ]:
            ptr, ok, length, angle, state = self.compare('eagl_anim_phase_channel', phase, flags, cycles, frame)
            self.assertEqual((ptr, ok, length), (DATA, 1, 9))
            self.assertAlmostEqual(angle, expected, places=4)
            self.assertEqual(state, struct.pack('>HHIB', 0, 3, int(not (flags & 1)), rate))

    def test_palette_selection_and_smoothstep(self):
        frames = [-3, 1, 5, 6, 7, 10, 14, 2]
        expected = [(0, 32), (0, 32), (1, 0), (1, 2.5), (1, 8), (2, 21), (3, 48), (0, 27)]
        result = self.compare('eagl_anim_FnPoseAnim', palette, frames)
        for (ok, key, pose), (index, x) in zip(result, expected):
            self.assertEqual((ok, key, pose[8], pose[20]), (1, index, x, x * 2))
            self.assertEqual((pose[0], pose[11], pose[12], pose[23]), (-99,) * 4)
        self.assertEqual(result[4][2][16:20], (0, 0, 0, 1))

    def test_pose_map_and_length(self):
        table = addr('_vt.' + POSE)
        self.assertEqual(self.compare('eagl_anim_FnPoseAnim', lifecycle),
                         (table, 25, DATA, 0x1234, 1, 0))
        self.assertEqual(self.compare('eagl_anim_pose_anim_init', init_map), (table, bytes([0xAA]) * 28))

    def test_implicit_destructors(self):
        for unit, cls, size in [('eagl_anim_phase_channel', PHASE, 28), ('eagl_anim_FnPoseAnim', POSE, 20)]:
            for flags in (0, 1, 2):
                trace, _ = self.compare(unit, destroy, cls, flags)
                self.assertEqual(trace, [('free', OBJ, size)] if flags & 1 else [])
