"""AI-assisted, original-only route and movement experiments for GR8E69.
See docs/research/mac-port-pathing.md for assumptions and level-specific traces.
"""

import collections
import math
import struct
import sys
from functools import lru_cache

from mac_port.disc import Layout, builtin, script_words, u32
import test_explosion_grenade as ppc
from unicorn import Uc, UC_ARCH_PPC, UC_MODE_32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.ppc_const import UC_PPC_REG_PC, UC_PPC_REG_MSR, UC_PPC_REG_LR


@lru_cache(None)
def addr(k):
    sym = ppc.symbols
    if k not in sym:
        match = [s for s in sym if s.startswith(k)]
        assert len(match) == 1, (k, match[:4])
        k = match[0]
    return sym[k]["address"]


BPD = 0x10400000
BODY, MOVE, PATH, IN, STOP = (
    0x10010000,
    0x10020000,
    0x10030000,
    0x10040000,
    0x10001000,
)


class Game(ppc.Run):
    """Load the original sections, with host hooks only at explicit service boundaries.
    Import the level through the original endian, area and registration routines."""

    def __init__(self, layout, reverse=False):
        elf = ppc.original
        self.layout = layout
        self.u = Uc(UC_ARCH_PPC, UC_MODE_32 | UC_MODE_BIG_ENDIAN)
        for a in (0x10000000, 0x80000000):
            self.u.mem_map(a, 0x1000000)
        for s in elf.sections:
            if s["flags"] & 2 and s["size"] and s["type"] == 1:
                self.u.mem_write(s["address"], elf.contents(s))
        self.rw(13, addr("_SDA_BASE_"))
        self.rw(2, addr("_SDA2_BASE_"))
        self.u.reg_write(UC_PPC_REG_MSR, 0x2000)
        self.cursor = 0x10800000
        self.trace = []

        self.at("DebugMsg__FPCce", lambda: self.trace.append(self.text(self.rr(3)).strip()))
        self.at("__builtin_new", lambda: self.alloc(self.rr(3)))
        self.at("__builtin_delete", lambda: 0)
        self.at("sqrtf", self.sqrt)
        self.u.mem_write(BPD, layout.b)
        self.call("EndianSwap__FR9BPDHeader", BPD)
        self.call("ImportAreaPathNodeNetwork__", BPD)
        self.areas = self.rd(addr("g_pPathFindingAreas"))
        assert self.rd(addr("g_iNumPathFindingAreas")) == len(layout.nodes)
        self.call("Reset__15CAreaSearchNode")
        self.call("_GLOBAL_.I.RegisterLinkTo__")
        self.trigs = {}
        self.lookup = {}
        for name, c, o, p in (layout.objects[::-1] if reverse else layout.objects):
            if c not in (
                "AStarVolumeTrigger",
                "AStarLinkPoint",
                "BuddyTeleportArea",
                "ActivateTriggerWithPlayer",
                "PathFinderTrigger",
            ):
                continue
            # Build the FlexProp records from the original scalar fields and transforms.
            t = self.alloc(32)
            fmt = self.alloc(u32(layout.b, o + 8))
            fields = sorted(layout.fields(o), key=lambda x: x[0] ^ 0x80000000)
            cl = self.alloc(16 + 12 * len(fields))
            self.wr(t, 0x40000000, 0, fmt)
            self.wr(fmt, *struct.unpack_from("<%dI" % (u32(layout.b, o + 8) // 4), layout.b, o))
            self.wr(fmt + 4, cl)
            self.wr(cl, 0, 0, 0, len(fields))
            for ix, (crc, ty, off, v) in enumerate(fields):
                self.wr(cl + 16 + ix * 12, crc, ty, off)
            self.trigs[name] = t
            self.lookup[t] = name
            self.call("GetPosition__C13TriggerObjectR8CVector3", t, IN)
            assert self.rf(IN) == p
            if c == "AStarLinkPoint":
                self.call(
                    "RegisterAStarLinkPoint__18", t, *struct.unpack_from("<III", layout.b, o + 92)
                )
            if c == "AStarVolumeTrigger":
                self.call("RegisterAStarVolume__18", t, u32(layout.b, o + 92))

    def at(self, k, fn):
        a = k if isinstance(k, int) else addr(k)

        def hook(u, pc, size, data):
            val = fn()
            if val is not None:
                self.rw(3, val)
            u.reg_write(UC_PPC_REG_PC, u.reg_read(UC_PPC_REG_LR))

        self.u.hook_add(UC_HOOK_CODE, hook, begin=a, end=a)

    def alloc(self, n):
        p = self.cursor
        self.cursor += max(32, (n + 31) & ~31)
        assert self.cursor < 0x10E00000
        return p

    def call(self, k, *args):
        self.rw(1, 0x10FF0000)
        for i, x in enumerate(args, 3):
            self.rw(i, x)
        self.u.reg_write(UC_PPC_REG_LR, STOP)
        try:
            self.u.emu_start(addr(k), STOP, count=20000000)
            assert self.u.reg_read(UC_PPC_REG_PC) == STOP, k
        except Exception:
            print(
                k,
                hex(self.u.reg_read(UC_PPC_REG_PC)),
                hex(self.u.reg_read(UC_PPC_REG_LR)),
                self.trace[-2:],
                file=sys.stderr,
            )
            raise
        return self.rr(3)

    def idx(self, p):
        if not p:
            return -1
        assert (p - self.areas) % 16 == 0 and 0 <= (p - self.areas) // 16 < len(self.layout.nodes)
        return (p - self.areas) // 16

    def net(self, p):
        self.wf(IN, *p)
        return self.call("WhichNetwork__18", IN)

    def pick(self, p, net=-1):
        self.wf(IN, *p)
        return self.idx(self.call("GetClosestPathNode__13AIPathFinding", IN, net))

    def test(self, p, t):
        self.wf(IN, *p)
        return self.call("IsPointInTrigger__FRC8CVector3R13", IN, self.trigs[t])

    def path(self, p, q):
        """Start on the network with a fixed destination, leaving commit to the caller."""
        self.u.mem_write(PATH, bytes(512))
        self.u.mem_write(MOVE, bytes(512))
        self.wf(BODY + 16, *p)
        self.wr(MOVE + 4, BODY)
        self.call("__18CAIAreaPathFindingP10", PATH, BODY, MOVE, 0)
        self.wr(PATH + 40, 1)
        self.wf(MOVE + 32, *q)
        self.wf(IN, 1, 0, 0)
        self.trace.clear()
        ok = self.call("SetupAStarPathWalk__18", PATH, IN, IN, 0, 1)
        return (
            ok,
            self.idx(self.rd(PATH + 8)),
            self.idx(self.rd(PATH + 128)),
            self.lookup.get(self.rd(PATH + 168)),
            self.lookup.get(self.rd(PATH + 172)),
            self.rf(MOVE + 16),
        )


class Trial(Game):
    """Ask the original walker for objectives and feed back controlled positions."""

    def __init__(self, layout, reverse=False):
        super().__init__(layout, reverse)
        self.at("BSObjectTriggerEvent__FP8BSObjectUsPvT0b", lambda: self.events.append(self.rr(4)))
        self.pos = {a: p for a, c, o, p in layout.objects}

    def start(self, p, q):
        self.events = []
        self.wf(addr("g_aigAIFilterGlobalObject") + 4, 0)
        result = self.path(p, q)
        self.first = result[3]
        self.wr(MOVE + 48, 3)
        if result[0]:
            self.call("SetupAStarPathWalkCommit__18", PATH)
        return result

    def step(self, t, p):
        self.wf(BODY + 16, *p)
        self.wf(addr("g_aigAIFilterGlobalObject") + 4, t)
        self.call("Update__18CAIAreaPathFinding", PATH)
        self.call("WalkAStarPath__18", PATH)
        return self.rf(MOVE + 16)

    def walk(self, p, q, ds=0.15):
        res = self.start(p, q)
        links = []
        dist = 0
        if res[0]:
            for k in range(6000):
                if self.rd(PATH + 164):
                    pair = (self.lookup[self.rd(PATH + 168)], self.lookup[self.rd(PATH + 172)])
                    if not links or links[-1] != pair:
                        links.append(pair)
                v = self.step(k / 30, p)
                if self.events:
                    break
                if self.rd(MOVE + 112):
                    self.events.append("teleport")
                    break
                d = math.dist(p, v)
                if d <= ds:
                    p = v
                else:
                    p = tuple(a + ds * (b - a) / d for a, b in zip(p, v))
                dist += min(d, ds)
        self.call("StopAStarPathWalk__18", PATH)
        return res[:3], links, tuple(self.events), round(dist, 3), p


def consume(r, p):
    # Stop just after the real SetPosition call and flag clear, before animation.
    soldier = 0x10090000
    r.wr(soldier, addr("_vt.14CSoldierObject"))
    r.wr(soldier + 0x15A8, MOVE - 0x1B0)
    r.wf(soldier + 0x100, *p)
    assert r.rd(addr("_vt.14CSoldierObject") + 0x27C) == addr(
        "SetPosition__11CAnimObjectRC8CVector3"
    )
    r.rw(1, 0x10FF0000)
    r.rw(3, soldier)
    r.fw(1, 2)
    r.u.emu_start(addr("BeginUpdate__14CSoldierObjectf"), 0x800BD8DC, count=500)
    assert r.u.reg_read(UC_PPC_REG_PC) == 0x800BD8DC and r.rd(MOVE + 112) == 0
    return r.rf(soldier + 0x100)


def hold(r, a, b, mode="fixed", seconds=12, fps=30):
    start = r.pos[a]
    goal = r.pos[b]
    res = r.start(start, goal)
    if not res[0]:
        r.call("StopAStarPathWalk__18", PATH)
        return None
    p = start
    v = r.step(0, p)
    initial = v
    steps = []
    s = 0
    reason = "timeout"
    jump = 0
    best = math.dist(p, v)
    for k in range(1, seconds * fps + 1):
        if mode == "alternating" and (k - 1) // fps % 2 == 1:
            s += 0.4 / fps
        if mode == "steady":
            s += 1.2 / 7 / fps
        d = math.dist(p, v)
        if mode == "free" and d:
            p = tuple(x + min(3 / fps / d, 1) * (y - x) for x, y in zip(p, v))
        elif mode != "free" and best:
            p = tuple(x + min(s / best, 0.7) * (y - x) for x, y in zip(start, initial))
        v = r.step(k / fps, p)
        if k % fps == 0:
            steps.append(r.rd(PATH + 160))
        if r.events:
            reason = str(r.events)
            break
        if r.rd(MOVE + 112):
            aim = r.rf(MOVE + 96)
            dest = consume(r, p)
            assert dest == aim
            jump = math.dist(p, dest)
            reason = "set_position"
            break
    r.call("StopAStarPathWalk__18", PATH)
    return (
        res[1:3],
        round(best, 3),
        "".join(map(str, steps)),
        reason,
        round(k / fps, 3),
        round(jump, 3),
        round(math.dist(p, start), 3),
    )


BUDDY = 0x10200000
SOURCE = BUDDY + 0x2000
SCRIPT = BUDDY + 0x4000
AI = BUDDY + 0x6000
STACK = BUDDY + 0x8000
TABLE = BUDDY + 0x9000


def shifted(p, z):
    return (*p[:2], p[2] + z)


class Away(Trial):
    """Use a synthetic buddy and a source position. Keep the script movement
    request and A* route startup separate so a failed proposal is distinguishable
    from an unreachable goal. All height controls are in disposable memory."""

    def __init__(self, layout, z=0):
        super().__init__(layout)
        if z:
            # Translate all nav vertices, partition planes and trigger transforms equally.
            for i, p in enumerate(layout.points):
                self.wf(self.rd(addr("g_pAreaVertices")) + 12 * i, *shifted(p, z))
            for net, tree in layout.trees.items():
                b = self.call("GetBSP__13AIPathFindingi", net)
                for i, (a, b0, c, d, _, _) in enumerate(tree):
                    self.wf(b + 24 * i + 12, d - c * z)
            for name, t in self.trigs.items():
                self.wf(self.rd(t + 8) + 48, *shifted(self.pos[name], z))
        self.at("IsNodeInScene__C6CScenePC10ISceneNode", lambda: 1)
        self.at("StopWalkByType__13CAILocomotion", lambda: 0)
        self.at(0x80001000, lambda: BUDDY)
        self.at(0x80001010, lambda: SCRIPT + 0x400)
        self.wr(BUDDY, addr("_vt.14CSoldierObject"))
        self.wr(BUDDY + 0x15A8, AI)
        self.wr(BUDDY + 0x120, SCRIPT)
        self.wr(SOURCE, addr("_vt.14CSoldierObject"))
        self.wr(SCRIPT + 32, SCRIPT + 64)
        self.wr(SCRIPT + 64, SCRIPT + 128)
        self.wr(SCRIPT + 128 + 32, 0, 0x80001010, 0, 0x80001000)
        v = layout.disc.level(layout.n, lambda k: k in ("BuddyFollow.cbs", "bsbifunc.dat"))
        # The script passes a six-unit distance and option zero to slot 110.
        assert script_words(v["BuddyFollow.cbs"], 21, 5) == (
            0x11,
            0x40C00000,
            0x11,
            0,
            builtin(110),
        )
        self.wr(addr("g_pBuiltInFunctions"), TABLE)
        index = 110
        self.wr(addr("g_iCurrentBIFIndex"), index)
        row = struct.unpack_from("<IIhhhh", v["bsbifunc.dat"], 20 + 16 * index)
        assert row[1] == self.rd(addr("g_BIFCRCArray") + index * 8) and row[2:] == (index, 3, 4, 0)
        f = self.rd(addr("g_BIFCRCArray") + index * 8 + 4)
        assert f == addr("BIFunc_AISetRunAwayMovepoint__")
        self.u.mem_write(TABLE + 16 * index, struct.pack(">IIhhhh", f, *row[1:]))

    def avoid(self, p, q, floor=False):
        self.wf(SOURCE + 0x100, *q)
        self.wf(AI + 0x30, *p)
        self.wf(BODY + 16, *p)
        move = AI + 0x1B0
        path = AI + 0x230
        self.u.mem_write(move, bytes(0x200))
        self.wr(move + 4, BODY)
        self.call("__18CAIAreaPathFindingP10", path, BODY, move, 0)
        self.call("Update__18CAIAreaPathFinding", path)
        if not self.rd(path + 40):
            return None
        self.wr(STACK, STACK + 16, SCRIPT, SOURCE, 0x40C00000, 0)
        self.call("BIFunc_AISetRunAwayMovepoint__", STACK, 0)
        if not self.rd(STACK + 4):
            return False
        assert self.rd(move + 48) == 3
        out = self.rf(self.rd(move + 56))
        if floor:
            self.wf(self.rd(move + 56) + 8, p[2])
        self.trace.clear()
        ok = self.call("StartAStarPathWalk__18CAIAreaPathFinding21", path, 1)
        self.selection = (
            self.idx(self.rd(path + 128)),
            self.lookup.get(self.rd(path + 168), ""),
            self.lookup.get(self.rd(path + 172), ""),
        )
        self.call("StopAStarPathWalk__18", path)
        return out, ok


def inside(r, i, p):
    if r.pick(p) != i:
        return False
    r.wf(IN, *p)
    return bool(r.call("ContainsPoint__C13CAreaPathNode", r.areas + 16 * i, IN))


def doors(disc, n):
    """Compare original, translated scene and output-height-only controls at doors."""
    layout = Layout(disc, n)
    r = Away(layout)
    for door, c, _, d in layout.objects:
        if c != "Door":
            continue
        i = r.pick(d)
        if i < 0:
            continue
        p = layout.center(i)
        if math.dist(p, d) > 4 or not inside(r, i, p):
            continue
        heights = [layout.points[v][2] for v in layout.nodes[i][1]]
        if max(heights) - min(heights) > 0.05:
            continue
        flat = Away(layout, -p[2])
        for k in range(8):
            q = (
                p[0] + 0.6 * math.cos(k * math.pi / 4),
                p[1] + 0.6 * math.sin(k * math.pi / 4),
                p[2],
            )
            if not inside(r, i, q):
                continue
            for model, test, dz in [("original", r, 0), ("rebased", flat, -p[2])]:
                start = shifted(p, dz)
                player = shifted(q, dz)
                assert inside(test, i, start) and inside(test, i, player)
                res = test.avoid(start, player)
                out = dict(
                    level=n,
                    door=door,
                    cell=i,
                    angle_deg=k * 45,
                    model=model,
                    z=round(start[2], 4),
                    found=int(bool(res)),
                    network=test.net(start),
                    out_z="",
                    xy_from_player="",
                    output_network="",
                    target_cell="",
                    selected_link="",
                    setup="",
                    z_only_setup="",
                )
                if res:
                    t, ok = res
                    leg = test.selection[1]
                    other, alt = test.avoid(start, player, floor=True)
                    assert other == t
                    out.update(
                        out_z=round(t[2], 4),
                        xy_from_player=round(math.dist(player[:2], t[:2]), 4),
                        output_network=test.net(t),
                        target_cell=test.pick(t),
                        selected_link=leg,
                        setup=ok,
                        z_only_setup=alt,
                    )
                yield out


def memberships(r):
    """Sample each cell center. An empty result cannot rule out overlap at its edges."""
    layout = r.layout
    triggers = [
        (name, u32(layout.b, offset + 92))
        for name, kind, offset, _ in layout.objects
        if kind == "BuddyTeleportArea"
    ]
    hit = {}
    for i in range(len(layout.nodes)):
        q = layout.center(i)
        hit[i] = tuple(sorted({zone for name, zone in triggers if r.test(q, name)}))
    return hit


def components(layout):
    ids = {}
    for i in range(len(layout.nodes)):
        if i in ids:
            continue
        q = [i]
        ids[i] = i
        for u in q:
            for edge, j, k in layout.nodes[u][2]:
                v = edge & 16383
                assert layout.nodes[u][0] == layout.nodes[v][0] and any(
                    t & 16383 == u for t, _, _ in layout.nodes[v][2]
                )
                if v not in ids:
                    ids[v] = i
                    q.append(v)
    return ids


LEVELS = {1: (1, 11, 2, 3, 4, 5), 2: (7, 8, 9)}
BUDDY_LEVELS = {1: (3, 4, 5), 2: (7, 8, 9)}


def inventory(disc):
    for n in LEVELS[disc.number]:
        layout = Layout(disc, n)
        ids = components(layout)
        classes = collections.Counter(c for _, c, _, _ in layout.objects)
        links = {
            (a, b, k)
            for name, c, o, p in layout.objects
            if c == "AStarLinkPoint"
            for a, b, k in [struct.unpack_from("<3I", layout.b, o + 92)]
        }
        assert len(links) == classes["AStarLinkPoint"] and all(
            (b, a, k) in links for a, b, k in links
        )
        # Confirm the field order in actual registration scripts.
        v = disc.level(
            n,
            lambda a: a
            in ("AStarLinkPoint.cbs", "AStarVolumeTrigger.cbs", "BuddyTeleportArea.cbs"),
        )
        if links:
            code = v["AStarLinkPoint.cbs"]
            # Each field read supplies one argument in the order used above.
            for index, key in enumerate((0x9F3D30A8, 0xD698150F, 0x95A7AE8A)):
                assert script_words(code, 1 + 3 * index, 3) == (0x11, key, builtin(433))
            assert script_words(code, 10, 1) == (builtin(83),)
        if classes["AStarVolumeTrigger"]:
            assert script_words(v["AStarVolumeTrigger.cbs"], 2, 3) == (
                0x11D3633A,
                builtin(433),
                builtin(84),
            )
        if classes["BuddyTeleportArea"]:
            for offset, slot in ((3, 457), (9, 458)):
                assert script_words(v["BuddyTeleportArea.cbs"], offset, 3) == (
                    0x11D3633A,
                    builtin(433),
                    builtin(slot),
                )
        yield dict(
            level=n,
            disc=disc.number,
            areas=len(layout.nodes),
            directed_edges=sum(len(x[2]) for x in layout.nodes),
            networks=len(layout.trees),
            connected_pieces=len(set(ids.values())),
            paired_transitions=len(links) // 2,
            buddy_areas=classes["BuddyTeleportArea"],
            npcs=classes["NPC"],
        )


def routes(disc):
    """Compare direct and staged routes through the cave, in each registration order."""
    for reverse in (False, True):
        r = Trial(Layout(disc, 4), reverse)
        ids = components(r.layout)
        assert ids[1408] == ids[1417] != ids[1428] and ids[1759] == ids[1428]
        names = {
            a[-5:] if "InfantryRifle" in a else a[-2:]: a
            for a in r.pos
            if a.startswith(("Enemy_Cave01_InfantryRifle_", "AStarLinkPoint"))
        }
        for case, a, b, c, expected in [
            ("near_exit", "63_04", "05", "63_01", "rejected"),
            ("far_exit", "63_01", "63_02", "74_03", "194"),
            ("split_network", "66_01", "63_01", "63_02", "rejected"),
        ]:
            for leg, s, t in [("direct", a, c), ("via_1", a, b), ("via_2", b, c)]:
                p = last if leg == "via_2" else r.pos[names[s]]
                q = r.pos[names[t]]
                result, links, events, dist, last = r.walk(p, q)
                how = "rejected" if not result[0] else "/".join(map(str, events))
                assert how == (expected if leg == "direct" else "154"), (
                    a,
                    b,
                    c,
                    leg,
                    result,
                    events,
                )
                assert result[1] == r.pick(p)
                if leg == "direct" and case == "near_exit":
                    assert result[2] == 1428
                if leg == "direct" and case == "far_exit":
                    assert links == [("AStarLinkPoint07", "AStarLinkPoint08")]
                yield dict(
                    case=case,
                    reversed_registration=int(reverse),
                    leg=leg,
                    start=names[s],
                    end=names[t],
                    start_cell=result[1],
                    target_cell=r.pick(q),
                    first_leg_cell=result[2],
                    first_link=r.first or "",
                    traversal_requests="/".join(a + " to " + b for a, b in links),
                    result=how,
                    simulated_distance=dist,
                )


def stalls(disc):
    targets = [
        (4, "Enemy_Plantation_InfantryRifle_20_01", "PathFinderTrigger_Tree Area", True),
        (4, "Enemy_Plantation_InfantryRifle_20_01", "NavPoint11", True),
        (8, "Ally_Bromley64_02", "NavPointID24", True),
        (8, "Ally_Bromley64_02", "NavPointID15", False),
    ]
    for n, a, b, multi in targets:
        if n not in LEVELS[disc.number]:
            continue
        r = Trial(Layout(disc, n))
        for fps in (30, 60):
            for m in ("fixed", "alternating", "steady", "free"):
                seconds = 60 if m in ("fixed", "free") else 7
                (src, dst), dist, checks, why, elapsed, jump, progress = hold(
                    r, a, b, m, seconds, fps
                )
                assert (src != dst) == multi
                if m == "free":
                    assert why == "[154]"
                elif m == "steady" or not multi:
                    assert why == "timeout" and jump == 0
                    assert elapsed == seconds and checks == "0" * seconds
                else:
                    assert why == "set_position" and jump > 0
                    assert elapsed == (4 if m == "fixed" else 7)
                    assert checks == ("1230" if m == "fixed" else "1122330")
                yield dict(
                    level=n,
                    actor_position=a,
                    goal=b,
                    from_cell=src,
                    to_cell=dst,
                    updates_per_sec=fps,
                    input=m,
                    first_waypoint_distance=dist,
                    stall_count_each_second=checks,
                    outcome=why,
                    elapsed_s=elapsed,
                    jump_distance=jump,
                    displacement_before_end=progress,
                )


def zones(disc):
    for n in (3, 4):
        r = Trial(Layout(disc, n))
        h = memberships(r)
        both = {i: v for i, v in h.items() if len(v) > 1}
        assert both == ({222: (1, 2), 322: (1, 2), 340: (1, 2), 2639: (9, 10)} if n == 3 else {})
        if n == 4:
            continue
        for x, y in ((326, 222), (339, 340), (2640, 2639), (2502, 2639)):
            assert y in [u & 16383 for u, _, _ in r.layout.nodes[x][2]]
            buddy = r.alloc(512)
            r.call("__20CBuddyFollowBehaviorP15CAIActivityZone", buddy, r.alloc(512))
            all_ids = h[y]
            previous = set()
            for step, i in enumerate((x, y, x), 1):
                assert inside(r, i, r.layout.center(i))
                current = set(h[i])
                for j in current - previous:
                    r.call("EnterBuddyTeleportArea__20", buddy, j)
                for j in previous - current:
                    r.call("ExitBuddyTeleportArea__20", buddy, j)
                previous = current
                actual = tuple(j for j in all_ids if r.call("IsBuddyInArea__20", buddy, j))
                assert len(actual) == 1
                assert (actual[0] not in current) == (step == 3)
                yield dict(
                    roundtrip=f"{x}-{y}-{x}",
                    step=step,
                    cell=i,
                    geometric_ids="/".join(map(str, h[i])),
                    id_reported=actual[0],
                    outside=int(actual[0] not in current),
                )


def tank(disc):
    r = Trial(Layout(disc, 2))
    layout = r.layout
    create = "AO_Trig_Create_Tank_Town_Square_Gag"
    retire = "AO_Trig_Commit_Suicide_Buddy_Tank_01_Temp"

    def lists(name):
        o = next(o for a, c, o, p in layout.objects if a == name)
        return {
            offset: set(struct.unpack_from("<%dI" % u32(layout.b, v), layout.b, v + 4))
            for k, t, offset, v in layout.fields(o)
            if t == 6 and v
        }

    assert 0x10023 in lists(create)[32] & lists("AO_Mech_Tank_Town_Square")[8]
    assert 0x600B5 in lists(retire)[32] & lists("AO_Mech_Buddy_Tank")[8]
    assert lists(create)[36] == {4} and lists(retire)[36] == {43}
    for i, expected in [(568, (0, 0)), (462, (1, 0)), (463, (1, 1))]:
        p = layout.center(i)
        assert inside(r, i, p)
        got = tuple(r.test(p, t) for t in (create, retire))
        assert got == expected
        yield dict(level=2, cell=i, create_trigger=got[0], retire_trigger=got[1])


def bump(disc):
    # Separate event production from script delivery. The script description
    # references event 269 at word 194, which calls the helper at word 9.
    for n in BUDDY_LEVELS[disc.number]:
        v = disc.level(n, lambda k: k in ("BuddyFollow.sin", "BuddyFollow.cbs"))
        assert v["BuddyFollow.sin"].count(struct.pack("<IHBB", 194, 269, 1, 3)) == 1
        code = v["BuddyFollow.cbs"]
        assert script_words(code, 196, 2) == (0x20014, 9)
        assert script_words(code, 9, 2) == (0x1000F, 0x320000)
        assert script_words(code, 21, 5) == (0x11, 0x40C00000, 0x11, 0, builtin(110))
        r = Game(Layout(disc, n))
        received = []
        r.at(
            "BSObjectTriggerEvent__FP8BSObjectUsPvT0b", lambda: received.append((r.rr(4), r.rr(5)))
        )
        for count in (0, 30):
            b = r.alloc(512)
            r.call("__20CBuddyFollowBehaviorP15CAIActivityZone", b, r.alloc(256))
            r.wr(b, AI)
            r.wr(b + 8, 1)
            r.wr(AI + 12, SCRIPT)
            r.wr(addr("_20CBuddyFollowBehavior.m_pBuddyFollowObject"), SCRIPT + 32)
            received.clear()
            for sec in range(count):
                r.wf(addr("g_aigAIFilterGlobalObject") + 4, sec)
                r.call("BumpPlayer__20CBuddyFollowBehavior", b)
            deadline = r.rf(b + 0x44, 1)[0]
            assert deadline == (35 if count else 0)
            assert received == ([(268, 0)] if count else [])
            # Explicit start, not a simulated AI behavior scheduler.
            r.call("StartBehavior__20CBuddyFollowBehavior", b)
            assert received[-2:] == [(269, int(bool(count))), (336, 0)]
            yield dict(
                level=n,
                bumps=count,
                notifications_268=len(received) - 2,
                expiry=deadline,
                move_away_flag=received[-2][1],
            )
