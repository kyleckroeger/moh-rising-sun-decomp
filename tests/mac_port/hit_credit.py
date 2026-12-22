"""AI-assisted GR8E69 collision, hit-credit and medal tests.
Run only on the original ELF. See docs/research/mac-port-hit-credit.md.
"""

import struct
import zlib
from functools import lru_cache, partial

from mac_port.disc import Layout, builtin, script_words
import test_explosion_grenade as ppc
import test_mac_port_ai as h
from test_mac_port_ai import BODY, AREA, AI, PLAYER, TRIGGER, OBJ, VT
import test_frontend_screens as fe
from test_frontend_screens import addr, CORE


# Expected (accuracy cutoffs, gold hits-taken limit) checked against each mission.
def thresholds(n):
    accuracy = [60, 75, 85] if n in (7, 8) else [50, 65, 75]
    return accuracy, {2: 100, 8: 90}.get(n, 50)


save = CORE + 0x31664
stats = save + 0xE0

LFC, TABLE, PC, STACK = 0x10500000, 0x10400000, 0x10410000, 0x10411000
WEAPON = TRIGGER + 0x1000
NPC = 0x10300000
BASELINE, OTHER = 0x10310000, 0x10320000
STOP = 0x10001000
collision = "HandleBulletCollision__14CSoldierObjectP7CBulletRC10CCollision"
update = "BeginUpdate__14CSoldierObjectf"
rate = "CalculatePerformanceRating__13CGameSettingsR16PerformanceStarsN21"
endlevel = "Gameloop_Level_Epilogue__Fv"

# Seven updates total 15 ticks. A single 3-tick update changes position.
# The common tail gives 61 ticks total, beyond the 55 field on the shotgun row.
drop = (2, 2, 2, 2, 3, 2, 2) + (2,) * 23
good = (2, 2, 2, 3, 2, 2, 2) + (2,) * 23
assert sum(drop) == sum(good) == 61 and sorted(drop) == sorted(good)


def original_registers(r):
    r.rw(13, addr("_SDA_BASE_"))
    r.rw(2, addr("_SDA2_BASE_"))


def call_long(r, name):
    r.rw(1, 0x10FF0000)
    r.u.reg_write(ppc.R.UC_PPC_REG_LR, STOP)
    r.u.emu_start(addr(name), STOP, count=6000000)
    assert r.u.reg_read(ppc.R.UC_PPC_REG_PC) == STOP
    return r.rr(3)


def assigned_shotguns(layout):
    """Follow WeaponSlot1 through the placed NPC's class, independent of the filename table."""
    names = []
    pickups = set()
    for name, kind, offset, _ in layout.objects:
        for field, ty, position, value in layout.fields(offset):
            if ty != 8 or value >= len(layout.strings):
                continue
            resource = layout.strings[value]
            if resource.endswith("PlayerShotgun.crp"):
                pickups.add(name)
            if kind == "NPC" and field == zlib.crc32(b"WeaponSlot1"):
                assert position == 72
                if resource.endswith("NpcWpn_shotgun.crp"):
                    names.append(name)
    assert pickups == {7: {"Shotgun"}, 8: {"ShotgunPlayerWeapon01"}}.get(layout.n, set())
    return tuple(names)


@lru_cache(None)
def load_level(disc, n):
    files = disc.level(
        n,
        lambda key: key in ("levelfile.lfc", "bsbifunc.dat", "Player.cbs", "Player.sin")
        or key.startswith("weapbul_"),
    )
    loadouts = assigned_shotguns(Layout(disc, n))
    expected = {
        2: (
            "AO_Buddy_Gunny_Bridge",
            "AO_Buddy_Gunny_Tank_Gag_02",
            "AO_Buddy_Gunny_Tank_Town_Square",
        ),
        3: ("NPC_Ally_Gunny_01",),
    }
    assert loadouts == expected.get(n, ())
    buf = files["levelfile.lfc"]
    assert struct.unpack_from(">II", buf) == (2, 0xA5658)
    r = h.Run()
    original_registers(r)
    r.u.mem_write(LFC, buf)

    def load():
        assert r.text(r.rr(3)).lower() == "levelfile.lfc"
        r.wr(r.rr(4), len(buf))
        return LFC

    r.at("TLT_LoadFileFromLevelBigFile__FPCcPi", load)
    assert call_long(r, "TLT_Load_InitContent__Fv") == 1
    contents = bytes(r.u.mem_read(addr("g_toilet") + 0x160, 12))
    a = r.call("TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_", 27, 0)
    assert a and r.rd(a) == 27 and r.rd(a + 4) >= 80
    fields = [
        struct.unpack(">i", r.u.mem_read(r.rd(r.rd(a + 8) + 4 * i) + 8, 4))[0]
        for i in range(71, 80)
    ]

    # Check both calls at the start of event 126. The player scripts
    # and built-in catalog on this disc are little-endian.
    builtins = {}
    for slot, name, argc in [(364, "UpdatePlayerStats", 2), (242, "PlayerFireMyWeapon", 1)]:
        crc, function = struct.unpack(">II", r.u.mem_read(addr("g_BIFCRCArray") + slot * 8, 8))
        assert function == addr("BIFunc_" + name + "__FPPiPv")
        entry = struct.unpack_from("<IIhhhh", files["bsbifunc.dat"], 20 + 16 * slot)
        assert entry == (0, crc, slot, argc, argc, 0)
        builtins[slot] = struct.pack(">IIhhhh", function, *entry[1:])
    code = files["Player.cbs"]
    key = struct.pack("<5I", 0x11, 0, 0x11, 1, builtin(364))
    assert code.count(key) == 1
    offset = code.index(key)
    assert offset == 108 + 4 * 1565
    assert files["Player.sin"].count(struct.pack("<IHBB", 0x01000000 | 1565, 126, 1, 1)) == 1
    words = script_words(code, 1565, 8)
    assert words[5:] == (0x11, 0x437F0000, builtin(242))

    # Interpret the weapon records using the observed GR8E69 parameter loader layout.
    weapons, params = {}, {}
    for name in (
        "PlayerShotgun",
        "NpcWpn_shotgun",
        "PlayerColt45",
        "PlayerThompson",
        "PlayerM1Garand",
    ):
        r.cstring(PC, name)
        weapon_crc = r.call("GetStringCRC__FPCc", PC)
        for mode in ("easy", "medium", "hard"):
            data = files["weapbul_" + mode + ".dat"]
            rows = []
            for j in range(struct.unpack_from(">I", data)[0]):
                off = 12 + 112 * j
                tag, index, row_crc = struct.unpack_from(">HHI", data, off)
                assert tag == 1
                if row_crc == weapon_crc:
                    projectile, flag, count = struct.unpack_from(">hhh", data, off + 4 + 12)
                    assert flag
                    rows.append((row_crc, projectile, count))
                    if mode == "medium":
                        params[name] = data[off + 4 : off + 112]
            assert len(rows) == 1
            assert weapons.setdefault(name, rows[0]) == rows[0]
    assert weapons["PlayerShotgun"][1:] == (22, 12)
    assert weapons["NpcWpn_shotgun"][1:] == (21, 12)
    return (
        bytes(r.u.mem_read(LFC, len(buf))),
        contents,
        fields,
        weapons,
        (builtins, words, params),
    )


def fixture(disc, n, bonus, taken, starting_medals):
    g = addr("g_GameSettings")
    obj = addr("g_Objectives")
    r = h.TestOriginalAI().soldier_fixture()
    fe.common(r)
    original_registers(r)
    for symbol in ("sprintf", "FEHashUpper__FPCc", "memset"):
        r.hooks.pop(addr(symbol), None)
    buf, contents, fields, r.weapons, script = load_level(disc, n)
    builtins, words, r.params = script
    r.wr(addr("g_pBuiltInFunctions"), TABLE)
    for slot, record in builtins.items():
        r.u.mem_write(TABLE + 16 * slot, record)
    r.wr(PC, *words)
    r.u.mem_write(LFC, buf)
    r.u.mem_write(addr("g_toilet") + 0x160, contents)
    r.call("SetCurrentMissionAndLevel__13CGameSettingsUiUi", g, 1, n)
    r.wr(save, r.rd(save) | 0x200)
    r.wr(CORE + 4 + 0xBF48, starting_medals)
    r.wr(obj + 200, 1, 2)
    for i in (1, 2, 3):
        r.wr(obj + (i - 1) * 20 + 12, int(i != 1))
        r.call("SetObjectiveStatus__17CPlayerObjectivesUib", obj, i, int(i <= 1 + bonus))
    r.call("Set_hitsTaken__13CGameSettingsUib", g, taken, 0)
    # As in the repository hit fixture, stub geometry, script receiver and animation.
    assert (fields[:3], fields[8]) == thresholds(n) and fields[5] == 2
    # Use independent soldier records for a baseline, a test victim and a control.
    for other in (BASELINE, OTHER):
        r.u.mem_write(other, bytes(r.u.mem_read(OBJ, 0x2000)))
        r.wr(other + 0x120, other + 0x3000)
    r.wr(PLAYER, VT)
    r.wr(NPC, VT)
    r.slot(VT, 752, lambda: r.firer)
    r.slot(VT, 248, lambda: TRIGGER if r.rr(3) == PLAYER else NPC + 0x1000)
    r.slot(VT, 368, lambda: PLAYER if r.rr(3) == PLAYER else 0)
    r.slot(VT, 512, lambda: AI)
    r.u.mem_write(AI + 0x598, bytes([2]))
    for soldier in (OBJ, BASELINE, OTHER):
        r.wr(soldier + 0x15A8, AI)
    r.wr(AI + 0x72C, VT)
    r.slot(VT, 40, lambda: None)
    r.wr(addr("g_bHulkArms"), 0)
    for name in [
        "BeginUpdate__11CAnimObjectf",
        "Update__16CCharacterShadowf",
        "Update__18CObjectFadeManagerf",
        "AreFading__18CObjectFadeManager",
        "Disable__Q34EALA9Character13ChoreographerPQ44EALA9Character8Skeleton9Partition",
        "SoundQuickRestart__Fv",
        "Process__12ShellManagerUi",
        "WaitScreen__Fv",
        "Update__10CPauseMenuf",
        "TLT_LoadFileNormal_UnLock__Fv",
        "printf",
    ]:
        r.at(name, lambda: 0)

    prepare_firing(r)

    def received():
        if r.rr(3) == TRIGGER:
            r.events.append(r.rr(4))
            return 0
        info = r.rr(5)
        assert r.rr(4) == 40 and r.rd(info + 16) == 3
        assert r.rd(info) == (TRIGGER if r.firer == PLAYER else NPC + 0x1000)
        assert r.rf(info + 4, 1)[0] == 5.0
        r.tracecall("hit", r.rr(4), r.rd(info + 12), r.rd(info + 20), r.rf(info + 4, 1)[0])

    r.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b", received)
    # Use a separate game object for the player script, with GetSceneNode returning the player.
    r.wr(addr("g_pBSObject"), TRIGGER)
    r.wr(addr("g_pObj"), PLAYER)
    r.wr(TRIGGER + 32, TRIGGER + 64)
    r.wr(TRIGGER + 64, VT + 0x1000)
    r.slot(VT + 0x1000, 40, lambda: PLAYER)
    r.wr(PLAYER + 0xE70, TRIGGER + 0x100)
    r.wr(TRIGGER + 0x100 + 0x2EC, TRIGGER + 0x1000)

    def outro():
        r.tracecall("outro", r.text(r.rr(4)), r.rd(CORE + 4 + 0xBF48))

    r.at("DoGameloop__10CPauseMenuPCc", outro)
    return r


def prepare_firing(r):
    # Dispatch the shoot animation opcode to the player's real event method.
    r.wr(VT + 0x100, 0, addr("TriggerScriptEvent__13CPlayerObjectiPvb"))
    r.wr(PLAYER + 0x220, TRIGGER)
    r.wr(STACK + 0x100, 0, PLAYER)
    r.wr(STACK + 0x200, 0xC804)
    r.wr(VT + 0x108, 0, addr(collision))
    for slot in (0x130, 0x1E0, 0x110):
        r.slot(VT, slot, lambda: 0)
    # We select impacts explicitly. Disable aim variation, world and audio services.
    r.at("MathFunRandomReal__Fff", lambda: r.fw(1, 0.0))
    r.at("sqrtf", r.sqrt)
    for fn in (
        "BuildRot__7CMatrixRC8CVector3f",
        "Rotate__7CMatrixRC8CVector3f",
        "MakeNoise__FP10ISceneNodeifi",
        "SendEvent__17GunshotSoundEvent",
        "SetPosition__20PositionSoundEmitterRC8CVector3",
        "SendEvent__15SoundAliasEvent",
        "GetAzimuth__FRC8CVector3PC13CPlayerObject",
    ):
        r.at(fn, lambda: 0)
    r.at("GetPlayer__C6CScenei", lambda: PLAYER)

    def create():
        r.projectiles.append((r.rr(4), r.rr(5), r.rr(9)))
        return BODY

    r.at("CreateBullet__14CBulletFactoryibRC8CVector3T3f7EClsnIdfP10ISceneNode", create)


def shoot(r):
    assert r.call("GetCurrentWeapon__C13CPlayerObject", PLAYER) == WEAPON
    assert (
        r.call(
            "Execute__Q211CAnimObject16AO_OpcodeHandlerRQ34EALA9Character6Opcode",
            STACK + 0x100,
            STACK + 0x200,
        )
        == 1
    )
    assert r.events == [126]
    # Dispatch the verified event 126 prefix from Player.cbs on the host.
    # The original interpreter executes UpdatePlayerStats and PlayerFireMyWeapon.
    r.wr(addr("g_piIP"), PC)
    r.wr(addr("g_piStackTop"), STACK)
    for opcode in ("PUSH", "PUSH", "BIFNCALL", "PUSH", "BIFNCALL"):
        r.call("BSOpCodeFunc_" + opcode + "__Fv")
    assert r.rd(addr("g_piIP")) == PC + 32 and r.rd(addr("g_piStackTop")) == STACK
    assert r.rd(WEAPON + 0x314) == 0 and r.rf(WEAPON + 0x318, 1)[0] == 255.0


def hit(r, name, impacts=1, target=OBJ):
    # Every invocation gets a ready, loaded weapon. No reload timing or AI
    # firing decisions are modeled here. Run the original projectile loop.
    is_player = name != "NpcWpn_shotgun"
    r.firer = PLAYER if is_player else NPC
    crc, kind, count = r.weapons[name]
    r.events, r.projectiles = [], []
    r.u.mem_write(WEAPON, bytes(0x400))
    r.wr(WEAPON, VT)
    r.u.mem_write(WEAPON + 0x500, r.params[name])
    r.wr(WEAPON + 0x300, WEAPON + 0x500, 0, crc, 4)
    r.wr(WEAPON + 0x370, r.firer)
    r.wf(WEAPON + 0x330, 0, 1, 0)
    r.wf(WEAPON + 0x36C, 1.0)
    if is_player:
        r.wr(WEAPON + 0x314, 1)
        shoot(r)
    r.fw(1, 2)
    r.call("Update__7CWeaponfb", WEAPON, 0)
    assert r.rd(WEAPON + 0x30C) == 3
    assert r.projectiles == [(kind, 1, r.firer)] * count
    assert r.events == ([126] + [24] * count if is_player else [])
    if kind in (21, 22):
        assert r.rf(WEAPON + 0x310, 1)[0] == 55.0
    assert 0 <= impacts <= count
    # Synthetic world contacts. Reuse a fresh bullet record for each pellet.
    for projectile, _, owner in r.projectiles[:impacts]:
        r.firer = owner
        r.wr(BODY + 0xC4, projectile)
        r.wr(BODY + 0x10C, 0)
        r.wr(AREA, BODY, target)
        r.call("OnCollision__17CProjectileBulletRC10CCollision", BODY, AREA)
        assert r.rd(BODY + 0x10C) == 0x40000000


def advance(r, steps, reset=False):
    for dt in steps:
        r.fw(1, dt)
        r.call(update, OBJ)
        # Optional experiment in disposable fixture memory only.
        if reset and r.rf(OBJ + 0x10F8, 1)[0] <= 0:
            r.wf(OBJ + 0x10F8, 0)
            r.wr(OBJ + 0x10FC, 0)


def summary(r):
    return struct.unpack(">HH", r.u.mem_read(stats, 4))


def finish(r, n):
    g = addr("g_GameSettings")
    out = 0x100D8000
    score = r.call(rate, g, out, out + 4, out + 8)
    stars = [r.rd(out + i) for i in (0, 4, 8)]
    # Run the actual stats-screen event while level objectives are still live.
    # Only the UI sinks are intercepted. FEHashUpper and sprintf run in the ELF.
    r.cstring(0x100C0000, "Update Player Stats Level Complete")
    event = r.call("FEHashUpper__FPCc", 0x100C0000)
    r.call("HandleEvent__18HandlerStatsScreenUiP8FEObjectUl", fe.OBJ, event, fe.BUTTON, 0)
    displayed = {x[2]: x[3] for x in r.trace if x[0] in ("text", "script")}
    # Calls DoBeatTheLevelDuties, CalculatePerformanceRating and, if eligible,
    # AddMedal. Skip media and menu services. Verify actual profile memory.
    r.call(endlevel)
    assert r.trace[-1][:2] == ("outro", "Outro.fng")
    mask = r.rd(CORE + 4 + 0xBF48)
    assert r.trace[-1][2] == mask
    stored = r.call("HasMedal__C13CGameSettingsi", g, n)
    assert stored == ((mask >> n) & 1)
    return score, stars, displayed, stored


ALLY = "NpcWpn_shotgun"
SHOTGUN = "PlayerShotgun"
COLT = "PlayerColt45"
RIFLE = "PlayerM1Garand"
SMG = "PlayerThompson"
stars_text = ["No Star", "Bronze Star", "Silver Star", "Gold Star"]


def check_case(
    disc,
    label,
    first,
    last,
    steps,
    expected_credit,
    *,
    n=3,
    base_hits=None,
    shots=100,
    first_impacts=1,
    last_impacts=1,
    separate=False,
    reset=False,
    bonus=2,
    taken=0,
    owned=False,
):
    initial = (1 << n) if owned else 0
    r = fixture(disc, n, bonus, taken, initial)
    cutoffs, damage_limit = thresholds(n)
    # No counter seeding. Each earlier player shot runs the Player.cbs stats
    # sequence. Earlier hits use an independent dummy soldier with no HP script.
    prior_shots = shots - 1 - int(first != ALLY)
    if base_hits is None:
        base_hits = cutoffs[2] - 1 - int(first != ALLY)
    assert 0 <= base_hits <= prior_shots
    assert summary(r) == (0, 0)
    for i in range(prior_shots):
        hit(r, COLT, int(i < base_hits), BASELINE)
    assert summary(r) == (prior_shots, base_hits)
    r.trace.clear()
    hit(r, first, first_impacts)
    before = summary(r)
    assert before == (shots - 1, base_hits + int(first != ALLY))
    advance(r, steps, reset)
    target = OTHER if separate else OBJ
    timer = r.rf(target + 0x10F8, 1)[0]
    count = r.rd(target + 0x10FC)
    hit(r, last, last_impacts, target)
    fired, hits = summary(r)
    messages = [x for x in r.trace if x[0] == "hit"]
    assert len(messages) == first_impacts + last_impacts
    assert [m[2] for m in messages] == [
        dict(zip((ALLY, SHOTGUN, COLT, RIFLE, SMG), (1, 1, 0, 5, 6)))[w]
        for w in [first] * first_impacts + [last] * last_impacts
    ]
    assert (fired, hits) == (shots, before[1] + expected_credit), (label, fired, hits, before)
    assert r.rd(CORE + 4 + 0xBF48) == initial
    medal, stars, ui, has_medal = finish(r, n)
    expected_percent = hits * 100 // fired
    expected_accuracy = sum(expected_percent >= x for x in cutoffs)
    assert stars[0] == expected_accuracy
    assert (stars[1] == 3) == (taken < damage_limit)
    assert (stars[2] == 3) == (bonus == 2)
    assert medal == int(stars == [3, 3, 3])
    assert [ui[x + " star"] for x in ("Accuracy", "Hits", "Bonus")] == [
        stars_text[s] for s in stars
    ]
    assert ui["Medal Awarded text"] == ("Show" if medal else "Hide")
    assert has_medal == int(owned or medal)
    assert r.rd(CORE + 4 + 0xBF48) == (initial | (medal << n))
    assert ui["Shots Fired value"] == str(fired) and ui["Hits value"] == ui[
        "Left Arm value"
    ] == str(hits)
    assert ui["Accuracy value"] == f"{min(expected_percent,100)}%"
    # Separately test rollup. Repeating it must not double-count.
    for _ in range(2):
        r.call("CalculateCumulativeStats__13CGameSettings", addr("g_GameSettings"))
        totals = struct.unpack(">HH", r.u.mem_read(CORE + 4 + 0xBAFC + (n - 1) * 0x64, 4))
        assert totals == (fired, hits)
    return dict(
        case=label,
        level=f"1_{n}",
        first=first,
        last=last,
        same_soldier=int(not separate),
        first_id=r.weapons[first][1],
        last_id=r.weapons[last][1],
        first_impacts=first_impacts,
        last_impacts=last_impacts,
        ticks=sum(steps),
        updates=len(steps),
        reset_experiment=int(reset),
        timer_before_last=timer,
        counter_before_last=count,
        event40_group_counts="/".join(str(m[3]) for m in messages),
        last_hit_credit=hits - before[1],
        fired=fired,
        hits=hits,
        displayed_accuracy=ui["Accuracy value"],
        accuracy_star=ui["Accuracy star"],
        hits_taken=taken,
        damage_star=ui["Hits star"],
        bonus_done=bonus,
        bonus_star=ui["Bonus star"],
        medal_ui=ui["Medal Awarded text"],
        qualifies=medal,
        already_owned=int(owned),
        has_medal_after=has_medal,
        cumulative_fired=totals[0],
        cumulative_hits=totals[1],
    )


def scenarios(disc):
    check = partial(check_case, disc)
    if disc.number == 2:
        for n in (7, 8):
            for label, steps, credit in (("cleared", good, 1), ("exact_zero", drop, 0)):
                yield check(
                    label, SHOTGUN, SHOTGUN, steps, credit, n=n, first_impacts=3, last_impacts=3
                )
        return
    # The ally and the Colt have independent entries in these Disc 1 levels.
    for n in (2, 3):
        yield check("ally_same_100ms", ALLY, COLT, (2,) * 3, 0, n=n)
        yield check("ally_same_300ms", ALLY, COLT, (2,) * 9, 1, n=n)
        yield check("ally_different_100ms", ALLY, COLT, (2,) * 3, 1, n=n, separate=True)
    for k in (0, 1, 7, 8):
        yield check(f"ally_boundary_{2*k}", ALLY, COLT, (2,) * k, int(k >= 8))
    yield check("ally_exact_zero_then_colt", ALLY, COLT, drop, 1)
    yield check("ally_many_pellets", ALLY, COLT, (2,) * 3, 0, first_impacts=3)
    yield check("ally_timer_reset_only", ALLY, COLT, (2,) * 3, 0, reset=True)
    for weapon in (RIFLE, SMG):
        for frames in (3, 9):
            yield check(f"ally_{weapon}_{frames}", ALLY, weapon, (2,) * frames, int(frames == 9))
    for weapon in (COLT, RIFLE, SMG):
        for tag, steps in [("cleared", good), ("exact_zero", drop)]:
            yield check(f"ordinary_{weapon}_{tag}", weapon, weapon, steps, 1)
    # The player shotgun exists in the weapon tables. Inject its contacts for
    # mechanism tests only. The BPD scans do not establish a player pickup.
    for n in (2, 3, 4, 5):
        yield check("two_shells_cleared", SHOTGUN, SHOTGUN, good, 1, n=n)
        yield check("two_shells_exact_zero", SHOTGUN, SHOTGUN, drop, 0, n=n)
    for tag, steps, credit, reset in [
        ("cleared", good, 1, False),
        ("exact_zero", drop, 0, False),
        ("exact_zero_reset", drop, 1, True),
        ("ten_seconds", drop + (2,) * 270, 0, False),
        ("steady_30hz", (2,) * 31, 1, False),
        ("steady_60hz", (1,) * 62, 1, False),
    ]:
        yield check(
            "pellets_" + tag,
            SHOTGUN,
            SHOTGUN,
            steps,
            credit,
            first_impacts=3,
            last_impacts=3,
            reset=reset,
        )
    # Landing just below zero for one update lets every pellet count separately.
    for ticks, credit, reset in ((14, 0, False), (16, 3, False), (18, 1, False), (16, 1, True)):
        yield check(
            f"cross_shotguns_{ticks}_reset{int(reset)}",
            ALLY,
            SHOTGUN,
            (2,) * (ticks // 2),
            credit,
            base_hits=72,
            last_impacts=3,
            reset=reset,
        )
    for label, kwargs in [
        ("below", dict(base_hits=73)),
        ("above", dict(base_hits=75)),
        ("missing_bonus", dict(bonus=1)),
        ("damage_limit", dict(taken=50)),
        ("medal_owned", dict(owned=True)),
        ("four_shots", dict(shots=4, base_hits=2)),
    ]:
        for k in (3, 9):
            yield check(f"{label}_{k}", ALLY, COLT, (2,) * k, int(k == 9), **kwargs)
