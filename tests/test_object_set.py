"""Original and rebuilt PowerPC SetObjInfo with engine calls stubbed."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, native

OBJ, VT, TARGET, GAME, TRIGGER, DATA = [0x10100000 + i * 0x10000 for i in range(6)]


@unittest.skipUnless(ppc.Uc, "Install Unicorn for the PowerPC checks")
class SetObjInfo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}
        cls.unit = native("script_object_set")
        if not (cls.unit / "compiled.elf").exists():
            raise unittest.SkipTest("Build script_object_set first")

    def check(self, which, number, has_node=True):
        def path(r):
            r.wr(OBJ, VT)
            r.wr(OBJ + 0x338, 9)
            r.wr(TARGET + 8, TRIGGER)
            r.wr(TARGET + 32, GAME)
            r.wr(GAME, VT)
            r.wf(DATA, 20.0)
            r.at("GetPlayer__C6CScenei", lambda: OBJ)
            r.slot(VT, 248, lambda: TARGET)
            r.slot(VT, 32, lambda: DATA)
            r.slot(VT, 352, lambda: OBJ)
            r.slot(VT, 512, lambda: OBJ)
            r.slot(VT, 40, lambda: OBJ if has_node else 0)
            r.slot(VT, 168, lambda: r.wf(r.rr(4), 2, 3, 4))
            r.at("GetPosition__C13TriggerObjectR8CVector3", lambda: r.wf(r.rr(4), 5, 6, 7))

            def maximum():
                r.tracecall(r.text(r.rr(4)), r.rr(3))
                return 80

            r.at("GetInt__C13TriggerObjectPCc", maximum)
            r.at("SetCurrentWeapon__14CSoldierObjectiib",
                 lambda: r.tracecall("weapon", r.rr(3), r.rr(4), r.rr(5), r.rr(6)))
            r.at("SetLastSeenTargetPosition__12CAITargetingRC8CVector3",
                 lambda: r.tracecall("target", r.rr(3), r.rf(r.rr(4))))
            result = r.call("SetObjInfo__FiPvT1P10ISceneNode", which, TARGET, number, OBJ)
            return result, r.rf(DATA, 1)[0], r.rd(OBJ + 0x338), r.trace

        expected = path(Run())
        self.assertEqual(expected, path(Run(self.unit)))
        return expected

    def test_health(self):
        for change, result in [(-30, 0), (5, 25), (63, 80)]:
            self.assertEqual(self.check(2, change), (1, result, 9, [("HitPoints", TRIGGER)]))

    def test_weapon_and_soldier_flag(self):
        self.assertEqual(self.check(4, 131), (1, 20, 9, [("weapon", OBJ, 3, 1, 0)]))
        self.assertEqual(self.check(5, -3), (0, 20, 1, []))
        self.assertEqual(self.check(5, 0), (0, 20, 0, []))
        self.assertEqual(self.check(3, 3), (0, 20, 9, []))

    def test_last_seen_position(self):
        for node, xyz in [(True, (2, 3, 4.5)), (False, (5, 6, 7))]:
            self.assertEqual(self.check(6, 0, node), (0, 20, 9, [("target", OBJ + 160, xyz)]))
