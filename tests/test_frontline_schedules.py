"""Isolated native/original checks for the Frontline follow-up on GR8E69.

The scheduler's own pool, lookup and list operations execute on the emulated
CPU. Level data, allocation, event and time services use controlled callbacks.
"""

import struct
import unittest

import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from test_sound_controls import addr, memory, native

RESOURCE, TABLE, ENTRY, POOL, SCHEDULE, OBJ, OUT = [
    0x10100000 + 0x10000 * i for i in range(7)
]
REGISTER = "Register__10BSScheduleP8BSObjectUsbiiiii"
INIT = "Init__10BSSchedulePFP8BSObjectiiiiiPiPi_bii"


def schedule(r, capacity, delay, stale, once):
    r.wr(RESOURCE + 8, TABLE)
    r.wr(TABLE + 59 * 4, ENTRY)
    r.wr(ENTRY + 8, capacity)

    def resource():
        assert (r.rr(3), r.rr(4)) == (27, 0)
        return RESOURCE

    def allocate():
        assert (r.rr(3), r.rr(4)) == (44 * (capacity if capacity > 0 else 148), 0)
        return POOL

    def check():
        r.tracecall("check", *(r.rr(i) for i in range(3, 9)))
        r.wr(r.rr(9), OUT)
        r.wr(r.rr(10), delay)
        return 1

    def event(name):
        return lambda: r.tracecall(name, *(r.rr(i) for i in range(3, 8)))

    r.at("TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_", resource)
    r.at("BSUtilGetMemory__Fii", allocate)
    r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b", event("trigger"))
    r.at("BSRegisterTimerEvent__FiUsP8BSObjectPv19ETimerReplaceMethod", event("timer"))
    r.call("BSInitSchedule__Fv")
    r.call("__10BSSchedule", SCHEDULE)
    r.call(INIT, SCHEDULE, r.callback(0x10004400, check), 1, 2)
    r.wr(OBJ + 36, 123)
    r.wr(OBJ + 0x100 + 36, 456)
    # The fifth callback argument is the ninth integer argument to Register.
    r.wr(0x10ff0000 + 8, 55)
    first = r.call(REGISTER, SCHEDULE, OBJ, 10, int(once), 1, 2, 3, 4)
    again = r.call(REGISTER, SCHEDULE, OBJ, 11, int(once), 11, 22, 33, 44)
    second = r.call(REGISTER, SCHEDULE, OBJ + 0x100, 20, 0, 5, 6, 7, 8)
    assert first == again == POOL
    assert second == (0 if capacity == 1 else POOL + 44)
    if stale:
        r.wr(OBJ + 36, 124)
    r.call("Update__10BSSchedule", SCHEDULE)
    assert not r.trace
    r.call("Update__10BSSchedule", SCHEDULE)
    if not stale:
        assert r.trace[0] == ("check", OBJ, 11, 22, 33, 44, 55)
        if delay:
            assert r.trace[1] == ("timer", delay, 11, OBJ, OUT, 1)
        else:
            assert r.trace[1] == ("trigger", OBJ, 11, OUT, 0, 0)
    else:
        assert all(t[1] != OBJ for t in r.trace if t[0] == "check")
    expected = 1 + int(capacity != 1) - int(stale or once)
    assert r.rd(SCHEDULE + 4) == expected
    result = (memory(r, SCHEDULE, 28), memory(r, POOL, 88), r.trace)
    r.call("Unregister__10BSScheduleP8BSObject", SCHEDULE, OBJ)
    r.call("Shutdown__10BSSchedule", SCHEDULE)
    assert r.rd(SCHEDULE) == 0 and r.rd(SCHEDULE + 8) == 0
    r.call("BSEndSchedule__Fv")
    assert r.rd(addr("g_AllRecords")) == r.rd(addr("g_FreeRecordList")) == 0
    return result


@unittest.skipUnless(ppc.Uc, "Requires Unicorn")
class FrontlineSchedules(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not (ppc.ROOT / "orig/GR8E69/MOH3RDVD.ELF").exists():
            raise unittest.SkipTest("Requires original GR8E69")
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        folder = native(unit)
        if not (folder / "compiled.elf").is_file():
            self.skipTest("Build native objects first")
        return Run(), Run(folder)

    def test_schedule_lifetime(self):
        for capacity in (-1, 0, 1, 2):
            for delay in (0, 15):
                for stale, once in [(False, False), (False, True), (True, False)]:
                    with self.subTest(capacity=capacity, delay=delay, stale=stale, once=once):
                        a, b = self.runs("script_bsschedule")
                        args = capacity, delay, stale, once
                        self.assertEqual(schedule(a, *args), schedule(b, *args))

    def test_hierarchy_velocity(self):
        for state in (0, 1, 2, 3, 0xffffffff):
            for r in self.runs("scene_hier_velocity"):
                r.wr(OBJ + 300, state)
                r.wf(OBJ + 256, -2.0)
                r.wf(OBJ + 96, 2.5, -4.0, 3.0, 0.0)
                r.wf(OBJ + 400, 1.5, 3.0, -2.0, 0.0)
                r.call("GetWorldLinearVelocity__C11CHierObject", OUT, OBJ)
                expected = (-5.0, 8.0, -6.0) if state > 1 else (1.5, 3.0, -2.0)
                self.assertEqual(r.rf(OUT, 4), (*expected, 1.0))

    def test_compartment_volume(self):
        for kind in (0, 1, 5, 6):
            for database in (0, TABLE):
                for r in self.runs("compartment_local_volume"):
                    r.wr(OBJ + 116, database)
                    result = r.call("GetLocalBoundingVolume__C12CCompartmentQ210ISceneNode11EVolumeType",
                                    OBJ, kind)
                    self.assertEqual(result, OBJ + 64 if kind != 5 else (OBJ + 112 if database else 0))

    def test_angle_reduction(self):
        for angle in (0.0, -0.0, 3.1415927, -3.1415927, 6.2831855, -6.3, 16.5, 25000.0):
            result = []
            for r in self.runs("mathfun_normalize"):
                r.fw(1, struct.unpack(">f", struct.pack(">f", angle))[0])
                r.call("MathFunNormalizeAngleNegativePiToPi__Ff")
                self.assertLessEqual(abs(r.fr(1)), 3.141593)
                result.append(struct.pack(">f", r.fr(1)))
            self.assertEqual(*result)
