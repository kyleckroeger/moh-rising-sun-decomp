"""Compare GetObjInfo's script, scene and AI queries with the pinned PowerPC.

Each invocation gets fresh memory. Engine calls below stand in for the scene,
AI and trigger databases. No gameplay or asset loading is involved.
"""
import math
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, native

SELF, NODE, SCRIPT, CURRENT, TRIGGER, GAME, DATA, VT, AI, OUT = [
    0x10100000 + i * 0x10000 for i in range(10)
]
ORIGIN = (4, 5, 6)
POINT = (1, 1, 18)
QUERY = 'GetObjInfo__FiP8BSObjectfP10ISceneNodeRbRiRf'


def query(r, kind, target=SCRIPT, receiver=SELF, game=GAME, multiplayer=False, team=2):
    r.wr(addr('g_pBSObject'), CURRENT)
    r.wr(addr('g_bInMultiplayerMode'), int(multiplayer))
    r.wr(addr('g_bCoopMultiplayer'), 0)
    r.wr(SELF, VT)
    r.wr(NODE, VT)
    r.wf(NODE + 0x190, 6, 8, 0)
    r.wr(GAME, VT)
    r.wr(SCRIPT + 8, TRIGGER)
    r.wr(SCRIPT + 32, game)
    r.wr(CURRENT + 8, TRIGGER)
    r.wr(CURRENT + 32, GAME)
    r.wr(AI + 0x72c, VT)
    r.wr(AI + 0xb0, 1, 0, SCRIPT)
    r.u.mem_write(AI + 0x598, bytes([team]))
    r.wf(DATA, 40)
    r.wf(DATA + 164, *POINT)
    r.wr(OUT, 0, 99)
    r.wf(OUT + 8, -7)

    def resolve():
        r.tracecall('node')
        return NODE

    def script_position():
        r.tracecall('position', r.rr(3), r.rr(4))
        r.wf(r.rr(5), *(ORIGIN if r.rr(3) == CURRENT else POINT))

    def prop():
        key = r.text(r.rr(4))
        r.tracecall('property', key)
        return {'Team': team, 'ID': 17, 'Retrigger': 1, 'RetriggerTime': 8,
                'NonVisDestruct': 0, 'NonVisDestructTime': 14, 'HitPoints': 90}[key]

    def vision():
        r.tracecall('vision', r.rf(r.rr(3)), r.rf(r.rr(4)), r.rr(5), r.rr(6))
        return 0

    def line():
        r.tracecall('line', r.rf(r.rr(4)), r.fr(1), r.rr(5), bool(r.rr(6)))
        return 1

    def fov():
        r.tracecall('view', r.rf(r.rr(4)), r.fr(1), round(r.fr(2), 4))
        return 1

    def rotate():
        r.tracecall('rotate', round(r.fr(1), 6))

    r.slot(VT, 32, lambda: DATA)
    r.slot(VT, 40, resolve)
    r.slot(VT, 128, line)
    r.slot(VT, 168, lambda: r.wf(r.rr(4), *(ORIGIN if r.rr(3) == SELF else POINT)))
    r.slot(VT, 184, lambda: r.wf(r.rr(4), 1, 0, 0))
    r.slot(VT, 192, lambda: r.wf(r.rr(4), 0, 1, 0))
    r.slot(VT, 248, lambda: SCRIPT)
    r.slot(VT, 288, lambda: NODE)
    r.slot(VT, 352, lambda: SELF)
    r.slot(VT, 368, lambda: NODE)
    r.slot(VT, 512, lambda: AI)
    r.at('GetPlayer__C6CScenei', lambda: NODE)
    r.at('GetTargetScript__C12CAITargeting', lambda: SCRIPT)
    r.at('GetPosition__C13TriggerObjectR8CVector3', lambda: r.wf(r.rr(4), *ORIGIN))
    r.at('GetScriptPosition__FP8BSObjectP10ISceneNodeR8CVector3', script_position)
    r.at('GetInt__C13TriggerObjectPCc', prop)
    r.at('GetBool__C13TriggerObjectPCc', prop)
    r.at('GetTargetGuessPosition__12CAITargetingR8CVector3', lambda: r.wf(r.rr(4), *POINT))
    r.at('GetCurrentObjectivePosition__13CAILocomotionR8CVector3', lambda: r.wf(r.rr(4), *POINT))
    r.at('GetLastSeenTargetPosition__12CAITargetingR8CVector3', lambda: r.wf(r.rr(4), *ORIGIN))
    r.at('IsLastSeenTargetPositionSet__12CAITargeting', lambda: 1)
    r.at('GetPosition__C9CAITarget', lambda: r.wf(r.rr(3), *POINT))
    r.at('CheckVisionLineToEnvironment__15CAIFilterGlobalRC8CVector3T1P10ISceneNodeT3', vision)
    r.at('IsObjectInFieldOfView__9CAIObjectRC8CVector3ffbP10ISceneNode', fov)
    r.at('IsObjectReachable__9CAIObjectRC8CVector3', lambda: 1)
    r.at('MathFunAtan2F__Fff', lambda: r.fw(1, math.atan2(r.fr(1), r.fr(2))))
    r.at('MathFunGetPanAngleDiffNoRoll__FP8CVector3N20', lambda: r.fw(1, 0.25))
    r.at('MathFunGetTiltAngleDiffNoRoll__FP8CVector3N30', lambda: r.fw(1, -0.75))
    r.at('MathFunRotateAboutZ__FPfT0f', rotate)
    r.at('MathFunNormalizeAngleNegativePiToPi__Ff', lambda: None)
    r.at('sqrtf', r.sqrt)
    r.fw(1, 2.5)
    r.call(QUERY, kind, target, receiver, OUT, OUT + 4, OUT + 8)
    return (r.rd(OUT), r.rd(OUT + 4), r.rf(OUT + 8, 1)[0]), r.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn for PowerPC comparisons')
class ObjectQuery(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.unit = native('script_object_query')
        if not (cls.unit / 'compiled.elf').is_file():
            raise unittest.SkipTest('Build script_object_query first')

    def check(self, kind, **kwargs):
        expected = query(Run(), kind, **kwargs)
        self.assertEqual(expected, query(Run(self.unit), kind, **kwargs), kind)
        return expected

    def test_distances_angles_and_player_health(self):
        for kind, expected in [(10, 5), (11, 13), (12, 25), (13, 169), (14, 0.25),
                               (15, -0.75), (16, 12), (24, 13), (35, 4/13), (38, 3/13),
                               (44, 40), (45, 90), (73, 25), (80, 10)]:
            with self.subTest(kind=kind):
                (flag, integer, value), trace = self.check(kind)
                self.assertEqual((flag, integer), (1, 99))
                self.assertAlmostEqual(value, expected, places=5)
                if kind == 10:
                    self.assertEqual(trace[:2], [('node',), ('node',)])
        self.assertAlmostEqual(self.check(35, receiver=0)[0][2], 4/13, places=5)
        self.assertEqual(self.check(35, game=0)[0], (1, 99, 0))
        for kind in (17, 18, 20, 21):
            self.assertEqual(self.check(kind)[0][:2], (1, 99))

    def test_obstruction_and_field_of_view(self):
        self.assertEqual(self.check(23)[0], (0, 1, -7))
        self.assertEqual(self.check(23, game=0)[0], (0, 0, -7))
        self.assertEqual(self.check(25)[1][-1], ('line', ORIGIN, 2.5, 0, True))
        self.assertEqual(self.check(26)[1][-1], ('line', POINT, 2.5, 0, False))
        for kind in (27, 28):
            self.assertEqual(self.check(kind)[1][-1], ('view', POINT, 2.5, 50))
        self.assertEqual(self.check(29, target=NODE)[1][-1], ('view', POINT, 2.5, 0.8727))
        self.assertEqual(self.check(30, target=NODE)[0], (0, 1, -7))
        # Case 37 reads uninitialized vector components on the original stack.
        # Compare its calls on a fresh zeroed stack without assuming general semantics.
        self.assertEqual(self.check(37)[1][-1], ('position', SCRIPT, NODE))

    def test_script_identity_teams_and_trigger_fields(self):
        for kind, value in [(1, SCRIPT), (2, CURRENT), (3, SCRIPT), (60, 1), (64, 17),
                            (66, 1), (67, 8), (68, 0), (69, 14), (70, 90), (71, 90), (72, NODE)]:
            self.assertEqual(self.check(kind)[0], (0, value, -7))
        for game in [0, GAME]:
            for team in [0, 1, 2]:
                for kind, wanted in [(61, 1), (62, 2), (63, 0), (65, 0)]:
                    self.assertEqual(self.check(kind, game=game, team=team)[0], (0, int(team == wanted), -7))
            self.assertEqual(self.check(60, game=game, multiplayer=True)[0], (0, int(bool(game)), -7))

    def test_null_and_unhandled_selectors(self):
        for kind in [0, 3, 4, 36, 50, 51, 60, 64, 66, 67, 68, 69, 70, 71, 72, 80, 81]:
            self.assertEqual(self.check(kind, target=0)[0], (0, 99, -7))
