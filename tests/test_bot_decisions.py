"""Compare GR8E69 bot decisions with native PowerPC builds. External calls are stubbed."""
import struct
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

BOT, AI, ENEMY, VT, ITEM, DATA, TARGET, GUN, PROP, CHAR = [
    0x10100000 + i * 0x10000 for i in range(10)
]
BOT_CLASS = '__10CBotObject'
TRIGGER = 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b'
CHANGE = 'ChangeState' + BOT_CLASS + '9eBotStatePc'


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class BotDecisions(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case):
        path = native('ai_' + unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(case(Run()), case(Run(path)))

    def test_recovery_entry(self):
        def run(r):
            r.wr(BOT, VT)
            r.wr(BOT + 0x15A8, AI)
            r.wr(AI + 0x23C, 1)
            r.wr(AI + 0x258, network)
            r.wr(BOT + 0x1E30, 71)
            r.wr(BOT + 0x1EE0, 90, 91)
            trace(r, 'StopAStar' + BOT_CLASS, 1)
            trace(r, 'SetMoveState' + BOT_CLASS + '13eBotMoveState', 2)
            trace(r, 'GetCurrentPathNode' + BOT_CLASS, 1, TARGET)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 2, 3, 4))
            r.slot(VT, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
            r.call('BS_Enter_Recover' + BOT_CLASS, BOT)
            self.assertEqual(r.rf(BOT + 0x1ED0), (2, 3, 4))
            self.assertEqual(r.rf(BOT + 0x1B50), (2, 4, 4))
            self.assertEqual(r.rd(BOT + 0x1EE0), TARGET if network else 0)
            self.assertEqual([r.rd(a) for a in (AI + 0x23C, BOT + 0x1E30, BOT + 0x1EE4)], [0] * 3)
            return r.trace, memory(r, BOT, 0x1F08)

        for network in (0, 1):
            self.check('BotStateRecover', run)

    def test_recovery_update(self):
        def run(r):
            r.wr(BOT, VT)
            r.wr(BOT + 0x15A8, AI)
            r.wr(BOT + 0x1E30, frames)
            r.wr(BOT + 0x1EC4, countdown)
            r.wr(BOT + 0x1EE0, node, 15)
            r.wf(AI + 48, 5, 4, 1)
            r.wr(AI + 0x258, 1)
            r.wf(addr('BOT_RUNSPEED'), 4)
            r.slot(VT, 192, lambda: r.wf(r.rr(4), 1, 0, 0))
            r.at('DistanceXY__C8CVector3RC8CVector3', lambda: r.fw(1, distance))
            r.at('RotateAboutZ__8CVector3f', lambda: r.wf(r.rr(3), 0, 1, 0))
            r.at('GetCurrentPathNode' + BOT_CLASS, lambda: TARGET)
            r.at(CHANGE, lambda: r.tracecall('change', r.rr(4), r.text(r.rr(5))))
            r.at(TRIGGER, lambda: r.tracecall('event', r.rr(4), r.rf(r.rr(5) + 4, 1)[0]))
            result = r.call('BS_Recover' + BOT_CLASS, BOT)
            self.assertEqual(result, int(not expected))
            self.assertEqual(r.trace, expected)
            if result:
                self.assertEqual(r.rf(BOT + 0x1B50), (5, 3, 1) if distance < 3 else (4, 4, 1))
                self.assertEqual(r.rf(BOT + 0x1ED0), (5, 4, 1))
                self.assertEqual(r.rd(BOT + 0x1C6C), 1)
            return r.trace, memory(r, BOT, 0x1F08)

        changed = [('change', 1, 'Recovered')]
        for frames, countdown, distance, node, expected in [
            (149, 0, 2, TARGET, []), (150, 0, 2, TARGET, [('event', 40, 100.0)]),
            (150, 1, 3, TARGET, []), (10, 2, 4, TARGET, changed),
            (0, 0, 4, 0, changed), (0, 0, 4, ENEMY, changed),
        ]:
            with self.subTest(frames=frames, countdown=countdown, distance=distance, node=node):
                self.check('BotStateRecover', run)

    def test_add_health(self):
        def run(r):
            r.wr(BOT + 0x15A8, AI)
            r.wr(BOT + 0x1C88, 1, 9, 1)
            r.wr(AI + 4, ITEM)
            r.wf(AI + 0x734, maximum)
            r.wf(DATA + 20, hp)
            trace(r, 'GetBSGO__C15CAIFilterObject', 1, DATA)
            result = r.call('AddHealth' + BOT_CLASS + 'i', BOT, amount)
            self.assertEqual(result, int(hp < maximum))
            self.assertEqual(r.rf(DATA + 20, 1), (expected,))
            self.assertEqual((r.rd(BOT + 0x1C88), r.rd(BOT + 0x1C90)), (1, 0))
            return r.trace, memory(r, DATA, 24), memory(r, BOT + 0x1C80, 20)

        for hp, maximum, amount, expected in [(75, 100, 20, 95), (99, 100.5, 7, 100), (100, 100, 3, 100)]:
            self.check('BotAddHealth', run)

    def test_weapon_rating(self):
        def run(r):
            def graph():
                offset = r.rr(3) - BOT
                r.tracecall(offset, r.fr(1))
                r.fw(1, {8: 0.5, 16: 0.75}[offset])

            r.at('GetValue__6CGraphf', graph)
            r.wf(BOT, -4, -5)
            r.wf(BOT + 32, 3)
            r.wr(BOT + 36, ITEM if available else 0)
            r.wr(GUN + 0x300, PROP)
            r.u.mem_write(GUN + 0x30C, struct.pack('>hh', reserve, loaded))
            r.u.mem_write(PROP + 6, struct.pack('>h', refire))
            r.fw(1, 13.5)
            r.call('RateWeapon__10CBotWeaponP7CWeaponf', BOT, GUN if available else 0)
            self.assertEqual(r.trace, [(8, 13.5), (16, graph_input)] if available else [])
            self.assertEqual(r.fr(1), 1.125 if available else -1)
            self.assertEqual(r.rf(BOT, 2), (1.125, 0.75) if available else (-4, -5))
            return r.trace, memory(r, BOT, 40), r.fr(1)

        for available, reserve, loaded, refire, graph_input in [
            (False, 0, 0, 0, 0), (True, 0, 0, 3, 0),
            (True, 50, 10, 2, 2), (True, 24, 6, -4, -2),
        ]:
            with self.subTest(available=available, reserve=reserve, refire=refire):
                self.check('BotWeaponRating', run)

    def test_weapon_tables(self):
        def run(r):
            def install():
                r.tracecall(r.rr(3) - BOT, r.rf(r.rr(4), 2 * r.rr(5)))

            r.wr(GUN + 0x300, PROP)
            r.wr(GUN + 0x320, category)
            r.u.mem_write(PROP + 12, struct.pack('>h', bullet))
            r.wf(CHAR, 1, 2, 3, 4, 5, 6)
            r.wr(BOT + 36, GUN)
            r.at('Set__6CGraphP10SGraphPairUi', install)
            r.call('Init__10CBotWeaponP7CWeaponP13CBotCharacter', BOT, GUN, CHAR)
            self.assertEqual(r.trace[0], (16, (0, 0, 1, 0.75, 2, 1)))
            self.assertEqual(r.trace[-1], (24, (0, low, 1, high)))
            self.assertEqual(r.rf(BOT + 32, 1)[0], pref)
            self.assertEqual(r.rd(BOT + 36), 0)
            return r.trace

        for category, bullet, pref, low, high in [
            (2, 21, 2, 2, 12), (3, 22, 2, 2, 12), (2, 23, 3, 30, 60), (4, 0, 4, 40, 80),
            (1, 0, 6, 4, 30), (5, 0, 1, 4, 30), (6, 0, 5, 4, 30), (9, 0, 1, 4, 30),
        ]:
            self.check('BotWeaponInit', run)

    def test_pickup_search(self):
        def run(r):
            def adjust():
                r.tracecall('candidate', r.rf(r.rr(5)), r.rf(r.rr(4), 1))

            r.wr(BOT, VT)
            r.wr(BOT + 0x1A10, tracked)
            r.wf(ENEMY + 16, 10, 0, 0)
            r.wr(BOT + 0x1C84, 17)
            r.wr(GUN + 0x308, 17)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
            r.slot(VT + 512, 168, lambda: r.wf(r.rr(4), *r.rf(r.rr(3) + 16)))
            items = [ITEM + i * 64 for i in range(len(candidates))]
            for i, (kind, crc, amount, pos) in enumerate(candidates):
                obj = DATA + i * 64
                r.wr(items[i], obj, amount, crc)
                r.wr(items[i] + 36, kind)
                r.wr(obj, VT + 512)
                r.wf(obj + 16, *pos)
            r.at('GetFirstDumpObject__20CDumpObjectContainer', lambda: items[0])
            r.at('GetNextDumpObject__20CDumpObjectContainerP10DumpObject',
                 lambda: 0 if r.rr(4) == items[-1] else r.rr(4) + 64)
            r.at('sqrtf', r.sqrt)
            r.at('TeamAdjustDistance' + BOT_CLASS + 'RfR8CVector3', adjust)
            name = 'Find' + kind_name + BOT_CLASS + 'P8CVector3'
            if kind_name == 'Weapon':
                name += 'P7CWeapon'
            self.assertEqual(r.call(name, BOT, TARGET, GUN), 1)
            self.assertEqual(r.rf(TARGET), expected)
            return r.trace, memory(r, TARGET, 16)

        candidates = [
            (1, 17, 1, (-1, 0, 0)), (1, 17, 25, (5, 1, 0)),
            (2, 17, 0, (-2, 0, 0)), (3, 17, 0, (4, 4, 0)),
        ]
        for kind_name, tracked, expected in [
            # With an enemy, the direction score ties the larger health pickup's
            # adjusted-distance bonus. The first item wins on equal scores.
            ('Health', 0, (5, 1, 0)), ('Health', ENEMY, (-1, 0, 0)),
            ('Ammo', 0, (-2, 0, 0)), ('Ammo', ENEMY, (-2, 0, 0)), ('Weapon', ENEMY, (4, 4, 0)),
        ]:
            with self.subTest(kind=kind_name, tracked=tracked):
                self.check('BotFindPickups', run)

        # The last slot wins. Health and ammo must ignore the even closer
        # 51st candidate. Weapon has no cap in GR8E69, so stop at 50.
        tracked, expected = ENEMY, (-1, 0, 0)
        for kind_name, kind in [('Health', 1), ('Ammo', 2), ('Weapon', 3)]:
            candidates = [(kind, 17, 0, (20 + i, 0, 0)) for i in range(49)]
            candidates.append((kind, 17, 0, expected))
            if kind_name != 'Weapon':
                candidates.append((kind, 17, 0, (-0.5, 0, 0)))
            with self.subTest(kind=kind_name, candidates=len(candidates)):
                self.check('BotFindPickups', run)

    def test_posture_query_updates_capsule(self):
        def run(r):
            def set_line():
                start, end = r.rf(r.rr(4)), r.rf(r.rr(5))
                r.tracecall(start, end)
                r.wf(r.rr(3), *start, *end)

            r.string_stubs()
            r.at('strcasecmp', lambda: int(r.text(r.rr(3)).lower() != r.text(r.rr(4)).lower()))
            r.at('Set__6CLine3RC8CVector3T1', set_line)
            r.wr(BOT + 0x114, ITEM)
            r.wr(BOT + 0x1CE4, crouch)
            r.cstring(DATA, 'posturetype')
            r.call('GetValue' + BOT_CLASS + 'PCc', BOT, DATA)
            self.assertEqual(r.fr(1), 1 - crouch)
            self.assertEqual(r.trace, [((0, 0, -0.125 if crouch else -0.5), (0, 0, 0.5))])
            return r.trace

        for crouch in (0, 1):
            self.check('BotEnemyInfo', run)
