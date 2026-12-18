"""Compare the original grenade assignment and cleanup with source-built PowerPC.

Scene, script, weapon and AI queries are stubs. Each fixture also checks the
expected outcome independently of the comparison between binaries.
"""
import unittest

import test_explosion_grenade as ppc
from test_audio_scheduling import chain
from test_sound_controls import Run, addr, memory, native, trace
from test_sound_lists import allocator

BULLET, NODE, FIRST, SECOND, VT, BEHAVIOR, AI, SCRIPT, GO, DATA, RESPONSE = [
    0x10120000 + i * 0x10000 for i in range(11)
]
OWNER = '__24CGrenadeResponseBehaviorP13CThrownBullet'
TRIGGER = 'BSObjectTriggerEvent__FP8BSObjectUsPvT0b'


def record(r):
    chain(r, addr('g_ActiveGrenades'), [NODE])
    r.wr(NODE + 8, 0, BULLET, 0, -1)


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class GrenadeResponse(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, suffix, run):
        path = native('ai_GrenadeResponse' + suffix)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + suffix + ' first')
        self.assertEqual(run(Run()), run(Run(path)))

    def test_update(self):
        def run(r):
            record(r)
            r.wr(BULLET, VT)
            r.wr(addr('g_pGermanList'), FIRST)
            r.wr(FIRST, VT, 0, 0, SECOND)
            r.wr(SECOND, VT)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 0, 0, 0))
            r.slot(VT, 752, lambda: 0)
            for slot in (40, 352, 512):
                r.slot(VT, slot, lambda: r.rr(3))
            trace(r, 'IsAlive__FP14CSoldierObject', 1, 1)
            r.at('GetVectorToGrenade__FP14CSoldierObjectPC13CThrownBullet',
                 lambda: r.wf(r.rr(3), distances[r.rr(4)], 0, 25))
            r.at('sqrtf', lambda: r.fw(1, 0))
            r.at('IsCatchable__FP14CSoldierObjectP13CThrownBulletRC8CVector3f',
                 lambda: int(r.rr(3) == catcher))
            r.at('IsStoppedOnGround__FRC8CVector3f', lambda: 1)
            r.at('IsPointOnNetwork__13AIPathFindingRC8CVector3', lambda: 1)
            r.at('GetAIStatusVar__C9CAIObject12aistatus_var', lambda: 1)
            trace(r, 'InDanger__FP14CSoldierObjectP13CThrownBullet', 1, 1)
            r.at('IsValidTargetTeam__9CAIObjectUc', lambda: 0)
            r.call('UpdateGrenade' + OWNER, BULLET)
            self.assertEqual(r.rd(NODE + 16), winner)
            self.assertEqual(r.rd(NODE + 20), event & 0xFFFFFFFF)
            self.assertEqual(r.rd(BULLET + 604), 0x02000000 if winner else 0)
            if winner:
                self.assertEqual((r.rd(NODE + 24), r.rd(NODE + 28), r.rd(NODE + 32)), (0, BULLET, 1))
                before = list(r.trace)
                r.call('UpdateGrenade' + OWNER, BULLET)
                self.assertEqual(r.trace, before)
            return memory(r, NODE, 36), r.trace

        for x, y, catcher, winner, event in [
            (1, 8, SECOND, SECOND, 165), (4, 2, 0, SECOND, 174),
            (3, 3, 0, FIRST, 175), (6, 7, 0, 0, -1)
        ]:
            distances = {FIRST: x, SECOND: y}
            with self.subTest(event=event):
                self.check('Update', run)

    def test_destroy(self):
        def run(r):
            record(r)
            active = addr('g_ActiveGrenades')
            chain(r, addr('g_RespondingAIs'), [NODE + 64])
            r.wr(NODE + 72, BEHAVIOR)
            r.wr(BEHAVIOR, AI)
            r.wr(BEHAVIOR + 24, response, 0, BULLET, caught)
            r.wf(BEHAVIOR + 44, 95)
            r.wr(AI + 12, SCRIPT)
            r.wr(SCRIPT + 32, GO)
            r.wr(GO, VT)
            r.slot(VT, 32, lambda: DATA)
            r.wr(DATA + 136, watched)
            r.at('DebugMsg__FPCce', lambda: None)
            trace(r, TRIGGER, 2)
            r.call('GrenadeDestroyed' + OWNER, BULLET)
            expected = [(TRIGGER, response, 433)] if response and not caught else []
            if not caught:
                expected.append((TRIGGER, SCRIPT, 268))
            self.assertEqual(r.trace, expected)
            self.assertEqual(r.rf(BEHAVIOR + 44, 1), (95 if caught or response else 0,))
            self.assertEqual(r.rd(DATA + 136), 0 if watched == BULLET else watched)
            self.assertEqual(r.rd(BEHAVIOR + 32), 0)
            self.assertEqual((r.rd(active), r.rd(active + 12)), (0, NODE))
            return memory(r, BEHAVIOR, 48), memory(r, active, 24), r.trace

        for caught, response, watched in [(0, RESPONSE, BULLET), (0, 0, FIRST), (1, RESPONSE, BULLET)]:
            with self.subTest(caught=caught, response=response):
                self.check('Tracking', run)

    def test_lists(self):
        def run(r):
            sizes = allocator(r)
            active, responders = addr('g_ActiveGrenades'), addr('g_RespondingAIs')
            for base in (active, responders):
                chain(r, base, [])
                r.wr(base + 4, 0)
            r.call('Initialize__24CGrenadeResponseBehavior')
            self.assertEqual(sizes, [20 * 36, 15 * 12])
            for base, count in [(active, 20), (responders, 15)]:
                self.assertEqual((r.rd(base), r.rd(base + 4)), (0, count))
            r.call('Shutdown__24CGrenadeResponseBehavior')
            for base in (active, responders):
                self.assertEqual((r.rd(base), r.rd(base + 4), r.rd(base + 20)), (0, 0, base + 16))
            return memory(r, active, 56), memory(r, responders, 32), r.trace

        self.check('Lists', run)

    def test_score(self):
        def run(r):
            record(r)
            r.wr(NODE + 16, assigned, 165)
            r.wr(BEHAVIOR + 20, FIRST)
            r.at('IsStoppedOnGround__FP14CSoldierObjectPC13CThrownBullet', lambda: 1)
            r.at('InDanger__FP14CSoldierObjectP13CThrownBullet', lambda: 1)
            r.at('DistanceSquaredToGrenade__FP14CSoldierObjectP13CThrownBullet', lambda: r.fw(1, distance))
            r.at('GetCurrentWeapon__C14CSoldierObject', lambda: GO)
            r.at('SupportsGrenadeResponseBehavior__7CWeapon', lambda: support)
            result = r.call('UpdateHeuristicScore__24CGrenadeResponseBehavior', BEHAVIOR)
            self.assertEqual(result, int(bool(event)))
            self.assertEqual(r.rf(BEHAVIOR + 44, 1), (95 if event else 0,))
            self.assertEqual(r.rd(BEHAVIOR + 16), event)
            if event:
                self.assertEqual((r.rd(BEHAVIOR + 32), r.rd(BEHAVIOR + 40)), (BULLET, NODE + 24))
            return memory(r, BEHAVIOR, 48)

        for assigned, distance, support, event in [
            (FIRST, 200, 1, 165), (SECOND, 143, 1, 176), (0, 144, 1, 0), (FIRST, 1, 0, 0)
        ]:
            with self.subTest(assigned=assigned, distance=distance, support=support):
                self.check('Score', run)

    def test_start(self):
        def run(r):
            r.wr(BEHAVIOR, AI)
            r.wr(AI + 12, SCRIPT)
            r.wr(BEHAVIOR + 16, event, FIRST, 0, 1, BULLET, 1, DATA)
            r.wf(BEHAVIOR + 44, 95)
            r.at('IsNodeInScene__C6CScenePC10ISceneNode', lambda: present)
            r.at('CreateBSObject__FPCcPP8BSObjectP10BSGO_BasicP13TriggerObjectPPv',
                 lambda: r.wr(r.rr(4), RESPONSE))
            trace(r, TRIGGER, 5)
            self.assertEqual(r.call('StartBehavior__24CGrenadeResponseBehavior', BEHAVIOR), present)
            if not present:
                self.assertEqual((r.rd(BEHAVIOR + 32), r.rd(BEHAVIOR + 40), r.rd(BEHAVIOR + 44)), (0, 0, 0))
                self.assertFalse(r.trace)
            else:
                expected = [(TRIGGER, SCRIPT, 336, 0, RESPONSE, 1), (TRIGGER, RESPONSE, 41, 0, 0, 1),
                            (TRIGGER, RESPONSE, 269, BULLET if event == 176 else 0, SCRIPT, 1)]
                if event != 176:
                    expected.append((TRIGGER, RESPONSE, event, DATA, SCRIPT, 1))
                self.assertEqual(r.trace, expected)
            return memory(r, BEHAVIOR, 48), r.trace

        for event, present in [(176, 1), (174, 1), (165, 0)]:
            with self.subTest(event=event, present=present):
                self.check('Start', run)
