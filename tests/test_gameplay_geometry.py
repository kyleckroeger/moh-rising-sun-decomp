"""Isolated original/native GR8E69 checks for actor movement and geometry.

Requires local builds and Unicorn. World collision, random draws, script
lookup, base objects and observer callbacks use controlled stubs.
"""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, TABLE, DATA, SECOND, RESULT = [0x10100000 + i * 0x10000 for i in range(5)]


def adjust(r, enabled, distances):
    r.wr(OBJ + 4, TABLE)
    r.wr(TABLE + 36, 81)
    r.wr(DATA, enabled)
    r.wr(addr('auto_adjust_offset.6514'), 0)
    r.wr(addr('_.tmp_2.6515'), 0)
    remaining = iter(distances)

    def field():
        r.tracecall('field', r.rr(3), r.text(r.rr(4)))
        return 32

    def line():
        r.tracecall('line', r.rf(r.rr(3)), r.rf(r.rr(4)), r.fr(1))
        r.fw(1, next(remaining))

    r.at('GetFieldOffset__C13TriggerObjectPCc', field)
    trace(r, 'GetData__C13TriggerObjecti', 2, DATA)
    r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), 2, 3, 10))
    r.at('GetCollisionDistLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P15CAIFilterObjectf', line)
    r.at('DebugMsg__FPCce', lambda: r.tracecall('debug', r.rr(4), r.fr(3), r.fr(4)))
    r.at('SetPositionZ__13TriggerObjectf', lambda: r.tracecall('set', r.rr(3), r.fr(1)))
    r.call('FixHeight__11CCoverPoint', OBJ)
    r.wr(DATA, 0)
    r.call('FixHeight__11CCoverPoint', OBJ)
    return r.trace, r.rd(addr('auto_adjust_offset.6514')), r.rd(addr('_.tmp_2.6515'))


def weapon(r, refs):
    r.u.mem_write(OBJ, b'\xff' * 0x3b0)
    for name in ('__13CStaticObject', '_._13CStaticObject', '_._9IObserver', '_._8ISubject'):
        trace(r, name, 1)
    r.call('__7CWeapon', OBJ)
    state = memory(r, OBJ, 0x3b0)
    fields = [r.rd(OBJ + off) for off in (768, 772, 776, 780, 784, 788, 848, 884, 904)]
    r.wr(OBJ + 772, DATA if refs else 0)
    r.wr(DATA, refs, TABLE)
    r.slot(TABLE, 8, lambda: r.tracecall('drop', r.rr(3), r.rr(4)))
    r.call('_._7CWeapon', OBJ, 0)
    return state, fields, r.rd(DATA), r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC checks')
class GameplayGeometry(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, body, *args):
        path = native(unit)
        if not (path / 'compiled.elf').is_file():
            self.skipTest('Build ' + unit + ' first')
        expected = body(Run(), *args)
        self.assertEqual(expected, body(Run(path), *args))
        return expected

    def test_cover_height(self):
        for enabled, distances, expected in [
                (False, [], None), (True, [-1], None), (True, [5, 0.1], None),
                (True, [5, 1], None), (True, [5, -1, -1], None), (True, [5, -1, 1], None),
                (True, [5, 0.5], 9.51), (True, [5, -1, 0.25], 10.26)]:
            with self.subTest(enabled=enabled, distances=distances):
                calls, offset, guard = self.check('ai_CoverPointHeight', adjust, enabled, distances)
                self.assertEqual((offset, guard), (32, 1))
                self.assertEqual(calls.count(('field', OBJ, 'AutoAdjustToGround')), 1)
                self.assertEqual(calls.count(('GetData__C13TriggerObjecti', OBJ, 32)), 2)
                lines = [c for c in calls if c[0] == 'line']
                self.assertEqual(len(lines), len(distances))
                if enabled:
                    self.assertEqual(lines[0], ('line', (2, 3, 110), (2, 3, -90), 200))
                writes = [c for c in calls if c[0] == 'set']
                if expected is None:
                    self.assertFalse(writes)
                else:
                    self.assertEqual(len(writes), 1)
                    self.assertAlmostEqual(writes[0][2], expected, places=5)

    def test_weapon(self):
        for refs in (0, 1, 3):
            state, fields, remaining, calls = self.check('weapons_WeaponLifetime', weapon, refs)
            self.assertEqual(fields, [0, 0, 0, 0, 0, 1, 0xfeffffff,
                                      addr('_vt.10BSGO_Dummy'), addr('_vt.t7WeakPtr2Z10ISceneNodei8')])
            self.assertEqual(struct.unpack('>f', state[804:808])[0], -1)
            self.assertEqual(remaining, max(refs - 1, 0))
            self.assertEqual(('drop', DATA, 3) in calls, refs == 1)
            self.assertEqual([c[1] for c in calls if c[0].startswith('_._')], [OBJ + 904, OBJ + 884, OBJ])

    def test_capsule_axis(self):
        def run(r, parameters):
            for index, value in enumerate(parameters, 1):
                r.fw(index, value)
            return r.call('boxcapsule_testaxis__Fffff')

        for offset, delta, apart in [(4, 0, True), (-3, 0, False), (5, -1, True), (5, -3, False),
                                     (-6, 1, True), (-6, 4, False), (-4, -1, True), (4, 1, True)]:
            self.assertEqual(self.check('geometry_BoxCapsuleAxis', run, (offset, delta, 2, 1)), int(apart))

    def test_frustum_intersection(self):
        def run(r, start, direction, cached):
            r.wf(OBJ, 0, 0, 1, 1, 5)
            r.wf(DATA, *start)
            r.wf(DATA + 32, *direction)
            squared = sum(v * v for v in direction)
            r.wf(DATA + 48, squared ** 0.5 if cached else -1)
            r.wr(DATA + 56, cached)
            r.wf(RESULT, -1, -1, -1, 7)
            r.at('GetLengthSquared__C6CLine3', lambda: r.fw(1, squared))
            r.at('sqrtf', r.sqrt)
            ok = r.call('FindIntersection__FRC6CPlaneRC6CLine3R8CVector3', OBJ, DATA, RESULT)
            return ok, r.rf(RESULT, 4), r.rf(DATA + 48, 1)[0], r.rd(DATA + 56)

        for start, direction, expected in [((1, 2, 1), (0, 0, 2), (1, 2, 5)),
                                           ((2, 0, 0), (1, 0, 0), (3, 0, 0)),
                                           ((2, 0, 2), (1, 0, 0), (1, 0, 2))]:
            for cached in (0, 1):
                ok, point, length, valid = self.check('geometry_FrustumIntersection', run, start, direction, cached)
                self.assertEqual((ok, point, valid), (1, expected + (7,), 1))
                self.assertEqual(length, sum(v * v for v in direction) ** 0.5)

    def test_flood_limits_and_link_mask(self):
        def run(r, count, limit):
            r.wr(OBJ + 80, 0)
            r.wr(OBJ + 152, limit)
            r.u.mem_write(DATA + 5, bytes([count]))
            r.wr(DATA + 12, SECOND)
            r.u.mem_write(SECOND, b''.join(struct.pack('>HBB', v, 2, 5) for v in (0x8002, 0xc010, 0x4003)))
            trace(r, 'GetPathNodeByIndex__13AIPathFindingUs', 1, DATA)

            def add():
                r.tracecall('add', r.rr(4))
                r.wr(OBJ + 80, r.rd(OBJ + 80) + 1)

            r.at('AddArea__12CFloodSearchs', add)
            r.call('AddConnectedAreas__12CFloodSearchs', OBJ, 17)
            return r.trace

        for count, limit in ((0, 2), (3, 1), (3, 3), (1, 3)):
            calls = self.check('ai_FloodConnected', run, count, limit)
            self.assertEqual([c[1] for c in calls[1:]], [2, 16, 3][:min(count, limit)])

    def test_retreat(self):
        from unicorn import UC_HOOK_MEM_READ

        def run(r, health, maximum, skill, enemy, random):
            seen = []
            r.wr(OBJ + 5544, DATA)
            r.wr(OBJ + 6672, enemy)
            r.wf(DATA + 1844, maximum)
            r.wf(OBJ + 6884, skill)

            def sample():
                seen.append('health')
                r.fw(1, health)

            r.at('GetHealth__10CBotObject', sample)
            r.u.hook_add(UC_HOOK_MEM_READ, lambda *args: seen.append('enemy'),
                         begin=OBJ + 6672, end=OBJ + 6672)
            trace(r, 'rand', 0, random)
            return r.call('RetreatForHealth__10CBotObject', OBJ), seen, r.trace

        # Health at the threshold skips the roll. Only its low twelve bits count.
        cases = (
            # health, maximum, skill, random, roll expected, retreat
            (90, 100, 0.5, 0, False, 0),
            (32.5, 100, 0.5, 0, False, 0),
            (32.49, 100, 0.5, 31, True, 1),
            (20, 100, 0.5, 31, True, 1),
            (20, 100, 0.5, 32, True, 0),
            (20, 100, 0.5, 4097, True, 1),
            (20, 50, 0.5, 0, False, 0),
            (20, 50, 0, 0, True, 1),
            (0, 100, 1, 0, False, 0),
            (float('nan'), 100, 0.5, 31, True, 1),
        )
        # The game reads the pointer but never dereferences it. Use an unmapped
        # address to catch any extra attempt to load the enemy record.
        for enemy in (0, SECOND, 0x13572468):
            for health, maximum, skill, random, roll, retreat in cases:
                with self.subTest(enemy=enemy, health=health, maximum=maximum, skill=skill, random=random):
                    result, seen, calls = self.check(
                        'ai_BotRetreatHealth', run, health, maximum, skill, enemy, random)
                    self.assertEqual(seen, ['health', 'enemy'])
                    self.assertEqual(calls, [('rand',)] if roll else [])
                    self.assertEqual(result, retreat)

    def test_lagged_vector(self):
        def run(r):
            r.u.mem_write(OBJ, b'\xa5' * 40)
            r.wf(DATA, 3, -2, 5, 1)
            r.wf(SECOND, 1, 2, 3, 4)
            r.fw(1, 16)
            sp = 0x10FF0000
            r.u.mem_write(sp - 72, b'\xa5' * 72)
            r.call('Update__15CAILaggedVectorRC8CVector3T1f', OBJ, DATA, SECOND)
            self.assertEqual(r.rr(1), sp)
            self.assertEqual(memory(r, sp - 72, 72), sp.to_bytes(4, 'big') + b'\xa5' * 68)
            return r.rf(OBJ), memory(r, OBJ + 12, 28)
        self.assertEqual(self.check('ai_AILaggedVector', run), ((3, -2, 5), b'\xa5' * 28))
