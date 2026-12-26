"""Compare isolated native scene and constraint functions with GR8E69."""
import json
from pathlib import Path
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native
from test_scene_update import SWEEP

ROOT = Path(__file__).resolve().parents[1]
OBJ, A, B, C, D, E = [0x10100000 + i * 0x10000 for i in range(6)]
CMP = 'CompareConstraints__FRC15SClsnConstraintT0'
CMP_PAIR = 'CmpNodePairs__FRCQ26CScene9UNodePairT0'
ADD = 'AddConstraints__20CClsnConstraintsBaseRQ23dwit8fast_vec1Z15SClsnConstraintRC10CCollisionb'
SOLVE = 'SatisfyConstraints__20CClsnConstraintsBaseR7CMatrixfff'

COLLISION = ('CompareConstraints', 'AddConstraints', 'SatisfyConstraints', 'ConstraintSort')


def unit_id(name):
    return 'geometry_collision' if name in COLLISION else 'scene_scene'


class SceneConstraintInventory(unittest.TestCase):
    def test_coverage(self):
        # collision.cpp and scene.cpp each hold their own sort instance.
        config = ROOT / 'config/GR8E69'
        expected = {
            'CompareConstraints': (0x8013439C, 24),
            'AddConstraints': (0x801343B4, 292),
            'SatisfyConstraints': (0x80134628, 8872),
            'SceneConstructor': (0x80145E18, 2924),
            'SweepAllExtents': (0x8014934C, 4340),
            'ConstraintSort': (0x802893FC, 728),
            'ScenePairSort': (0x80289E74, 684),
        }
        manifests = [name for registry in ('project', 'comparisons')
                     for name in json.loads((config / (registry + '.json')).read_text())['units']]
        for unit, (address, size) in expected.items():
            filename = unit_id(unit) + '.json'
            paths = [config / name for name in manifests if Path(name).name == filename]
            self.assertEqual(len(paths), 1)
            manifest = json.loads(paths[0].read_text())
            fn, = [f for f in manifest['functions'] if int(f['address'], 16) == address]
            self.assertEqual((int(fn['address'], 16), fn['size']), (address, size))
            if 'profile_from' in manifest:
                self.assertEqual(manifest['comparison_functions'], [fn['name']])
                self.assertFalse(manifest['context_units'])


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SceneConstraints(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, fn, *args):
        path = native(unit_id(unit))
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit_id(unit) + ' first')
        original = fn(Run(), *args)
        self.assertEqual(original, fn(Run(path), *args))
        return original

    def test_scene_storage(self):
        def run(r):
            # Poison all 368 bytes to catch any extra clears, including lastNode and skyBox.
            r.u.mem_write(OBJ, b'\xa5' * 368)
            allocations = []

            def allocate():
                allocations.append((r.text(r.rr(3)), r.rr(4), r.rr(5), r.rr(6)))
                return 0x10300000 + len(allocations) * 0x20000

            r.at('DWI_allocalign', allocate)
            r.at('DWI_free', lambda: r.tracecall('free', r.rr(3)))
            r.at('memset', lambda: r.u.mem_write(r.rr(3), bytes([r.rr(4)]) * r.rr(5)))
            self.assertEqual(r.call('__6CScene', OBJ), OBJ)
            free_lists = []
            for offset in (0xA8, 0xD4):
                free_lists.append(memory(r, r.rd(OBJ + offset + 8), 1024 * 24))
            return allocations, r.trace, memory(r, OBJ, 368), free_lists

        allocations, calls, scene, _ = self.check('SceneConstructor', run)
        self.assertEqual([a[1] for a in allocations],
                         [80] * 3 + [24576] * 2 + [32768] * 2 + [73728, 24576, 4096])
        self.assertTrue(all(a[2:] == (16, 1024) for a in allocations))
        self.assertTrue(all(args == ('free', 0) for args in calls))
        self.assertEqual(scene[4:8], b'\xa5' * 4)
        self.assertEqual(scene[32:36], b'\xa5' * 4)

    def test_compare_separation(self):
        def run(r):
            r.wf(A, 5, 1, -3, -2)
            r.wf(B, 1, 3, -5, -1)
            return [r.call(CMP, left, right) for left, right in [(A, A), (A, B), (B, A)]]

        self.assertEqual(self.check('CompareConstraints', run), [0, 1, 0])

    def test_add_contacts(self):
        def run(r, flip, capacity):
            r.wr(OBJ, A, 0, 0, capacity)
            r.wr(B + 28, C)
            r.wf(C, 1, 2, 3)
            r.wf(C + 32, -4)
            r.wr(C + 44, D)
            r.wf(D, -5, -6, -7)
            r.wf(D + 32, 8)
            result = r.call(ADD, OBJ, B, flip)
            return result, r.rd(OBJ + 8), r.rf(A, 8)
        for capacity in (0, 1, 2):
            for flip in (0, 1):
                result, count, values = self.check('AddConstraints', run, flip, capacity)
                self.assertEqual((result, count), (int(capacity == 2), capacity))
                sign = -1 if flip else 1
                expected = (sign, 2 * sign, 3 * sign, -4, -5 * sign, -6 * sign, -7 * sign, 8)
                self.assertEqual(values, expected[:4 * capacity] + (0,) * (8 - 4 * capacity))

    def test_partition_cutoff_and_recursion(self):
        def run(r, compare, n):
            sort_name = next(name for name in ppc.symbols
                             if name.startswith('sort___H3ZP' + ('15SClsnConstraint' if compare == CMP
                                                                 else 'Q26CScene9UNodePair')))
            for i in range(n):
                if compare == CMP:
                    r.wf(A + 16 * i, i, 0, 1, (i * 17) % 13)
                else:
                    r.wr(A + 16 * i, B + (i * 31) % 11, C + i % 9, i, 0)
            before = memory(r, A, n * 16)
            r.call(sort_name, A, A + n * 16, addr(compare), 0)
            return before, memory(r, A, n * 16)

        for key, cmp_name in [('ConstraintSort', CMP), ('ScenePairSort', CMP_PAIR)]:
            for size in (16, 17, 87):
                before, after = self.check(key, run, cmp_name, size)
                self.assertEqual(before == after, size <= 16)
                self.assertCountEqual([before[i:i + 16] for i in range(0, len(before), 16)],
                                      [after[i:i + 16] for i in range(0, len(after), 16)])

    def test_sweep_axis_order_and_pairs(self):
        def run(r):
            for i, (off, storage) in enumerate([(0xA8, A), (0xD4, B)]):
                head = OBJ + off + 16
                values = [(4, 0), (-1, 1), (1, 0), (-1, 0), (1, 1)]
                nodes = [storage + 24 * j for j in range(len(values))]
                r.wr(OBJ + off, len(values))
                r.wr(head, nodes[-1], nodes[0])
                for j, (pos, begin) in enumerate(values):
                    prev = nodes[j - 1] if j else head
                    r.wr(nodes[j], prev, (nodes + [head])[j + 1], j, begin)
                    r.wf(nodes[j] + 16, pos)
                r.wr(OBJ + 0x100 + 24 * i, [C, D][i], 0, 9, 40)

            def sweep():
                extents, pairs, excluded = r.rr(3), r.rr(4), r.rr(5)
                self.assertEqual(excluded, OBJ + 0x140)
                self.assertEqual(r.rd(pairs + 8), 0)
                head = extents + 16
                node = head
                order = []
                for _ in range(5):
                    prev, node = node, r.rd(node + 4)
                    self.assertEqual(r.rd(node), prev)
                    order.append(r.rd(node + 8))
                self.assertEqual((r.rd(node + 4), r.rd(head)), (head, node))
                n = 23 if extents == OBJ + 0xA8 else 3
                r.tracecall(extents, pairs, order)
                r.wr(pairs + 8, n)
                for i in range(n):
                    r.wr(r.rd(pairs) + i * 16, A + (i * 7) % 13, B + n - i, i, 0)

            r.at(SWEEP, sweep)
            r.call('SweepAllExtents__6CScene', OBJ)
            return r.trace, memory(r, C, 23 * 16), memory(r, D, 3 * 16)

        calls, _, _ = self.check('SweepAllExtents', run)
        self.assertEqual(calls, [(OBJ + off, OBJ + vec, [1, 3, 4, 2, 0])
                                 for off, vec in [(0xA8, 0x100), (0xD4, 0x118)]])

    def test_solver_projection_and_iteration_limits(self):
        def run(r, first, second, weights):
            r.wf(A, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 10, 20, 30, 1)
            for offset, ptr, records in [(4, B, first), (28, C, second)]:
                r.wr(OBJ + offset, ptr, 0, len(records), 40)
                for i, values in enumerate(records):
                    r.wf(ptr + 16 * i, *values)
            for i, weight in enumerate(weights, 1):
                r.fw(i, weight)
            result = r.call(SOLVE, OBJ, A)
            return result, r.rf(A + 48), memory(r, B, 16 * len(first)), memory(r, C, 16 * len(second))

        x, y, z = (1, 0, 0, -2), (0, 1, 0, -3), (0, 0, 1, -4)
        for first, second, weights, expected in [
            ([], [], (1, 1, 1), (1, (10, 20, 30))),
            ([x], [], (1, 1, 1), (1, (12, 20, 30))),
            ([x], [], (0, 1, 1), (0, (10, 20, 30))),
            ([], [y], (1, 0, 1), (1, (10, 20, 30))),
            ([x], [z, y], (1, 1, 1), (1, (12, 23, 34))),
            ([x, y, z] * 7, [], (1, 1, 1), (1, (12, 23, 34))),
            ([x, (-1, 0, 0, -3)], [z], (1, 1, 1), (0, (12, 20, 34))),
        ]:
            self.assertEqual(self.check('SatisfyConstraints', run, first, second, weights)[:2], expected)
