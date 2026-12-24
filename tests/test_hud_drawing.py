"""Isolated GR8E69 and native HUD checks with stubbed engine calls."""

import math
import unittest
from pathlib import Path

import test_explosion_grenade as ppc
from test_shortlist_partials import Run

HUD, PLAYER, VTABLE, FONT = 0x10020000, 0x10022000, 0x10024000, 0x10026000
POLY = "DrawPoly__7CSpriteP15_spritepolyvertiQ27CSprite13EPolyPrimType"
SPRITE = "DrawSprite__15CHeadsUpDisplayffffR7CSpriteG6CColorbf"
DISPLAY = "_15CHeadsUpDisplay."


def addr(symbol):
    return ppc.symbols[symbol]["address"]


@unittest.skipUnless(ppc.Uc, "requires Unicorn")
class HudDrawing(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (ValueError, FileNotFoundError) as exc:
            raise unittest.SkipTest(str(exc))
        ppc.symbols = {s["name"]: s for s in ppc.original.symbols() if s["section"]}

    def runs(self, unit):
        native = ppc.built_unit(unit)
        if not (native / "compiled.elf").is_file():
            self.skipTest(f"Build {unit} first")
        for variant in (None, native):
            with self.subTest(unit=unit, native=variant is not None):
                r = Run(variant)
                r.wr(HUD + 0x840, PLAYER)
                r.wr(PLAYER, VTABLE)
                r.wr(addr("g_bInMultiplayerMode"), 0)
                r.wr(addr("g_bCoopMultiplayer"), 0)
                r.wr(addr("_7CScreen.m_sWidth"), 640)
                r.wr(addr("_7CScreen.m_sHeight"), 480)
                r.wf(addr("_7CScreen.m_sWidthScale"), 1.0)
                r.wf(addr("_7CScreen.m_sHeightScale"), 1.0)
                r.wf(addr("g_viewport"), 0, 0, 640, 480, 640, 480)
                r.wr(addr(DISPLAY + "bulletText"), FONT)
                yield r

    def test_sprite_templates_rotation_and_offset(self):
        def draw(r, centered, angle):
            vertices = addr("TempVerts")
            template = addr("standardCenteredVerts" if centered else "standardTopLeftVerts")
            expected = []
            for i in range(4):
                u, v, x, y, z = r.rf(template + i * 24, 5)
                if centered:
                    x, y = x * 20, y * 12
                else:
                    if i in (1, 2):
                        x = 20
                    if i in (2, 3):
                        y = 12
                if angle:
                    x, y = -y, x
                expected.append((u, v, x + 7, y - 3, z))

            def rotate():
                x, y = r.rr(3), r.rr(4)
                self.assertEqual(y, x + 4)
                r.tracecall("rotate", x - vertices, r.fr(1))
                r.wf(x, -r.rf(y, 1)[0], r.rf(x, 1)[0])

            r.at("MathFunRotateAboutY__FPfT0f", rotate)
            r.at(POLY, lambda: r.tracecall("draw", r.rr(3), r.rr(4), r.rr(5), r.rr(6)))
            r.wr(FONT, 0x13579bdf)
            r.wr(vertices + 96, 0xcafef00d)
            for i, value in enumerate((7, -3, 20, 12, angle), 1):
                r.fw(i, value)
            r.call(SPRITE, HUD, PLAYER, FONT, int(centered))
            turns = [("rotate", 24 * i + 8, angle) for i in range(4)] if angle else []
            self.assertEqual(r.trace, turns + [("draw", PLAYER, vertices, 4, 5)])
            for i, row in enumerate(expected):
                self.assertEqual(r.rf(vertices + 24 * i, 5), row)
                self.assertEqual(r.rd(vertices + 24 * i + 20), 0x13579bdf)
            self.assertEqual(r.rd(vertices + 96), 0xcafef00d)

        for centered in (False, True):
            for angle in (0.0, 1.5):
                for r in self.runs("compare_hud_draw_sprite"):
                    draw(r, centered, angle)

    def test_constructor(self):
        for r in self.runs("compare_hud_draw"):
            r.wr(HUD + 0x7AC, 0xF1234567)
            r.wr(addr(DISPLAY + "bulletTextCount"), 2)
            r.call("__15CHeadsUpDisplay", HUD)
            self.assertEqual(r.rd(addr(DISPLAY + "bulletTextCount")), 3)
            self.assertEqual(r.rd(addr(DISPLAY + "bulletText")), 0)
            self.assertEqual(r.rd(HUD + 0x7AC), 0x01234567)
            self.assertEqual(r.rf(HUD + 0x10, 4), (0.0, 1.0, 0.0, 1.0))
            self.assertEqual(r.rf(HUD + 0x7E4), (4.5, 4.5, 4.5))

    def test_init_shared_resources(self):
        for r in self.runs("hud_draw"):
            table = 0x10030000
            r.wr(addr("g_bInMultiplayerMode"), 1)
            r.wr(addr("bReady"), 1)
            r.wr(addr("timestampFont"), FONT)
            r.wr(addr("_7CScreen.m_spScreen"), 0)
            for name in ("circle", "compass", "compassEdge", "health", "hitMeter",
                         "dot", "grey", "star", "black"):
                r.wr(addr(DISPLAY + name + "Sprite"), 0x10031000)
            r.wr(table + 8, table + 16)
            r.wr(table + 20, table + 32)
            r.wr(table + 40, table + 64)
            r.at("TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_",
                 lambda: table if r.rr(3) == 25 else 0)
            r.at("TLT_LoadFileFromLevelBigFile__FPCcPi", lambda: table + 64)
            r.at("ResetTimeStampStuff__Fv", lambda: None)
            for count, expected in ((1, (1, 1, 1)), (2, (0.8, 0.9, 0.9)), (4, (0.56, 0.65, 0.65))):
                r.wr(addr("g_NumPlayers"), count)
                r.wf(HUD + 0x7B0, 1, 1, 1, 1)
                r.call("Init__15CHeadsUpDisplay", HUD)
                self.assertEqual(tuple(round(x, 2) for x in r.rf(HUD + 0x848)), expected)
                self.assertEqual(r.rf(HUD + 0x7B0, 4), (0, 0, 0, 0))

    def test_first_frame_and_letterbox(self):
        for r in self.runs("compare_hud_draw"):
            quads = []
            r.at("Update__15CHeadsUpDisplayf", lambda: None)
            r.at("CurrentLevelIsShell__C13CGameSettings", lambda: 0)
            r.wr(addr("g_GameFlow") + 8, 0)
            r.wr(HUD + 0x818, 1, 3)
            r.wf(HUD + 0x820, 0.5)
            r.at(POLY, lambda: quads.append([r.rf(r.rr(4) + 24 * i + 8, 2) for i in range(r.rr(5))]))
            r.call("Draw__15CHeadsUpDisplayf", HUD)
            self.assertFalse(quads)
            r.call("Draw__15CHeadsUpDisplayf", HUD)
            self.assertEqual(quads, [
                [(0, 0), (640, 0), (640, 41.5), (0, 41.5)],
                [(0, 438.5), (640, 438.5), (640, 480), (0, 480)],
            ])

    def test_split_screen_scope(self):
        for r in self.runs("compare_hud_draw"):
            quads = []
            weapon, gun, props, sprite = 0x10030000, 0x10031000, 0x10032000, 0x10033000
            r.at("Update__15CHeadsUpDisplayf", lambda: None)
            r.at("CurrentLevelIsShell__C13CGameSettings", lambda: 0)
            r.at("GetCurrentPlayerWeapon__C13CPlayerObject", lambda: weapon)
            r.at("GetValue__C13CInputManagerUcUs", lambda: 0)
            r.at("DrawTargetName__15CHeadsUpDisplayf", lambda: None)
            r.at("DrawTimeRemaining__15CHeadsUpDisplay", lambda: None)
            r.at("DrawViewportEdge__15CHeadsUpDisplay", lambda: None)
            r.slot(VTABLE, 704, lambda: 0)
            r.wr(addr("g_GameFlow") + 8, 0)
            r.wr(addr("g_bMPEndLevel"), 0)
            r.wr(addr("g_bInMultiplayerMode"), 1)
            r.wr(addr("g_NumPlayers"), 4)
            r.wf(addr("g_viewport"), 320, 240, 640, 480, 320, 240)
            r.wr(PLAYER + 0xD44, 0x08000000)
            r.wr(weapon + 0x2EC, gun, sprite)
            r.wr(gun + 0x300, props)
            r.at("memset", lambda: r.u.mem_write(r.rr(3), bytes(r.rr(5))))
            r.at(POLY, lambda: quads.append([r.rf(r.rr(4) + 24 * i, 4) for i in range(r.rr(5))]))
            r.call("Draw__15CHeadsUpDisplayf", HUD)
            r.call("Draw__15CHeadsUpDisplayf", HUD)
            self.assertEqual(len(quads), 1)
            self.assertEqual([tuple(round(f, 2) for f in v) for v in quads[0]], [
                (0.2, 0.2, 320, 240), (0.8, 0.2, 640, 240),
                (0.8, 0.8, 640, 480), (0.2, 0.8, 320, 480),
            ])

    def test_scoreboard(self):
        for r in self.runs("hud_frag_count"):
            r.string_stubs()
            _, _, text = self.font_stubs(r)
            profile, popup, label = 0x10040000, 0x10030000, 0x10032000
            r.wr(addr("g_GameSettings"), profile)
            r.wr(addr("g_pPopUpMessageHandler"), popup)
            r.wr(popup + 0x648, FONT)
            r.wr(addr("g_NumPlayers"), 1)
            r.wr(addr("g_NumBotsCreated"), 0)
            r.wr(profile + 0x32078 + 12, 13)
            r.wr(profile + 0x32020, 20 << 16)
            r.cstring(label, "local")
            r.slot(VTABLE, 704, lambda: 0)
            r.slot(VTABLE, 696, lambda: 1)
            r.slot(VTABLE, 688, lambda: label)
            r.at(SPRITE, lambda: None)
            r.at("GetPlayer__C6CScenei", lambda: PLAYER)
            r.at("sort__H1ZP9ScoreInfo_4_STLX01X01_v", lambda: None)

            def formatted():
                fmt = r.text(r.rr(4))
                if fmt == "%s":
                    text.append(r.text(r.rr(5)))
                else:
                    text.append(fmt % tuple(r.rr(5 + i) for i in range(fmt.count("%"))))

            r.at("DrawTextF__5CFontffPCce", formatted)
            for team, expected in ((0, ["local", "  13/20"]), (1, ["  13/20", "local", "  13"])):
                text.clear()
                r.wr(addr("g_bTeamDM"), team)
                r.call("DrawFragCount__15CHeadsUpDisplaybT1", HUD, 0, 0)
                self.assertEqual(text, expected)

    def test_background_only(self):
        for r in self.runs("hud_frag_count"):
            fills = []
            r.at(SPRITE, lambda: fills.append((r.fr(3), r.fr(4), r.rd(r.rr(5)))))
            r.call("DrawFragCount__15CHeadsUpDisplaybT1", HUD, 0, 1)
            self.assertEqual(fills, [(640, 480, 0x808080FF)])

    def test_hit_scale_reload_after_compass(self):
        from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

        flag = addr("g_bInMultiplayerMode")
        vertices = addr("TempVerts")
        for r in self.runs("hud_draw_hit"):
            events, positions = [], []
            r.wr(flag, 1)
            r.wr(addr(DISPLAY + "hitMeterSprite"), FONT)
            r.wf(HUD + 0x7B0, 0, -1, 0.5, 0)
            r.wf(HUD + 0x7C8, 1, 0, 1)
            r.wf(HUD + 0x848, 0.5)
            for i in range(3):
                r.wf(addr("HitSpriteVerts") + (6 + i) * 24 + 8, 80, 368)

            def write(uc, access, address, size, value, user):
                # Ignore the initial word copies of the template's color.
                if size == 1:
                    events.append(("alpha", address - vertices, value))

            def compass():
                events.append(("compass", r.fr(1)))
                r.wf(r.rr(4), 44)
                r.wf(r.rr(5), 101)
                r.wf(HUD + 0x848, r.fr(1) * 2)

            def draw():
                events.append("draw")
                positions.extend(r.rf(r.rr(4) + i * 24 + 8, 2) for i in range(r.rr(5)))

            r.u.hook_add(UC_HOOK_MEM_READ, lambda *args: events.append("mode"), begin=flag, end=flag)
            r.u.hook_add(UC_HOOK_MEM_WRITE, write, begin=vertices, end=vertices + 71)
            r.at("GetCompassPosition__15CHeadsUpDisplayRfT1f", compass)
            r.at(POLY, draw)
            r.call("DrawHitStatus__15CHeadsUpDisplay", HUD)
            self.assertEqual(events, [
                "mode", ("alpha", 23, 127), ("compass", 0.5),
                "mode", ("alpha", 47, 127), ("compass", 1.0),
                "mode", ("alpha", 71, 127), ("compass", 2.0),
                "mode", "draw",
            ])
            # Each vertex uses the new scale returned through the HUD field.
            self.assertEqual(positions, [(52, 85), (60, 69), (76, 37)])

    def test_hit_mode_changes_between_vertices(self):
        from unicorn import UC_HOOK_MEM_READ

        flag = addr("g_bInMultiplayerMode")
        for r in self.runs("hud_draw_hit"):
            r.wr(addr(DISPLAY + "hitMeterSprite"), FONT)
            r.wr(FONT + 28, 5, 7)
            r.wf(HUD + 0x7B0, 1, 0, 0, 0)
            r.wf(HUD + 0x7C8, 1, 0, 1)
            r.wf(HUD + 0x848, 0.5)
            for i in range(3):
                r.wf(addr("HitSpriteVerts") + i * 24 + 8, 80, 368)

            # Only the middle vertex gets the compass transform. The last read
            # independently controls whether the two sprite fields are cleared.
            modes = iter((0, 1, 0, 1))
            positions = []

            def change_mode(uc, access, address, size, value, user):
                r.wr(flag, next(modes))

            def compass():
                r.wf(r.rr(4), 44)
                r.wf(r.rr(5), 101)

            def draw():
                positions.extend(r.rf(r.rr(4) + i * 24 + 8, 2) for i in range(r.rr(5)))

            r.u.hook_add(UC_HOOK_MEM_READ, change_mode, begin=flag, end=flag)
            r.at("GetCompassPosition__15CHeadsUpDisplayRfT1f", compass)
            r.at(POLY, draw)
            r.call("DrawHitStatus__15CHeadsUpDisplay", HUD)
            self.assertEqual(positions, [(80, 368), (48, 93), (80, 368)])
            self.assertEqual((r.rd(FONT + 28), r.rd(FONT + 32)), (0, 0))

    def test_hit_alpha(self):
        for r in self.runs("hud_draw_hit"):
            alpha = []
            r.wf(HUD + 0x7B0, -1, 0, 0.5, 1.5)
            r.wf(HUD + 0x7C8, 1, 0, 1)
            r.at(POLY, lambda: alpha.append([r.u.mem_read(r.rr(4) + 24 * i + 23, 1)[0]
                                             for i in range(r.rr(5))]))
            r.call("DrawHitStatus__15CHeadsUpDisplay", HUD)
            self.assertEqual(alpha, [[127] * 3, [255] * 3])

    def test_hit_coordinates_and_mode_reads(self):
        from unicorn import UC_HOOK_MEM_READ

        flag = addr("g_bInMultiplayerMode")
        cases = (
            (0, False, (0.4, 0.7, 1, 1.25)),
            (1, False, (0.4, 0.7, 1, 1.25)),
            (1, True, (-1, 0, 0.5, 1.5)),
            (0, True, (0, 1, 1, 1)),
            (1, False, (-1, 0, 0, 0)),
            # Probe noncanonical flag values. Each use tests the whole word
            # against zero, and skipped indicators must never read it.
            (2, False, (0, 0, 0, 0)),
            (2, False, (1, 0, 0, 0)),
            (0x80000000, False, (0, 0, 1, 1)),
        )
        for initial, change, levels in cases:
            results = []
            for r in self.runs("hud_draw_hit"):
                reads, calls, triangles = [], [], []
                r.wr(flag, initial)
                r.wr(addr(DISPLAY + "hitMeterSprite"), FONT)
                r.wr(FONT + 28, 5, 7)
                r.wf(addr("_7CScreen.m_sWidthScale"), 1.25)
                r.wf(addr("_7CScreen.m_sHeightScale"), 0.75)
                r.wf(HUD + 0x7B0, *levels)
                r.wf(HUD + 0x7C8, 1, 0, 1)
                r.wf(HUD + 0x848, 0.5)

                def compass():
                    calls.append((len(reads), r.fr(1)))
                    r.wf(r.rr(4), 44)
                    r.wf(r.rr(5), 101)
                    if change:
                        r.wr(flag, 0)

                def draw():
                    triangles.append((len(reads), r.rd(FONT + 28), r.rd(FONT + 32),
                                      bytes(r.u.mem_read(r.rr(4), 24 * r.rr(5)))))
                    if change:
                        r.wr(flag, 1)

                r.u.hook_add(UC_HOOK_MEM_READ,
                             lambda uc, access, address, size, value, user_data: reads.append(size),
                             begin=flag, end=flag)
                r.at("GetCompassPosition__15CHeadsUpDisplayRfT1f", compass)
                r.at(POLY, draw)
                r.call("DrawHitStatus__15CHeadsUpDisplay", HUD)
                active = sum(level > 0 for level in levels)
                self.assertEqual(len(triangles), active)
                self.assertEqual(reads, [4] * (active * 4))
                self.assertEqual([t[0] for t in triangles], list(range(4, active * 4 + 1, 4)))
                # In the switching cases, the first compass lookup switches the
                # mode off and the draw callback restores it for the next triangle.
                expected_calls = max(0, active - 1 + bool(initial)) if change else active * 3 * bool(initial)
                self.assertEqual(len(calls), expected_calls)
                expected = (0, 0) if initial and not change and active else (5, 7)
                self.assertEqual((r.rd(FONT + 28), r.rd(FONT + 32)), expected)
                results.append((triangles, calls))
            self.assertEqual(*results)

    def test_compass_without_script(self):
        for r in self.runs("compare_hud_draw_compass"):
            polys = []
            r.wf(HUD + 0x7C4, 100, 1, 0, 1)
            r.slot(VTABLE, 248, lambda: 0)
            r.at("MathFunRotateAboutY__FPfT0f", lambda: None)
            r.at(POLY, lambda: polys.append((r.rr(5), r.rr(6))))
            r.call("DrawCompass__15CHeadsUpDisplay", HUD)
            self.assertEqual(polys, [(24, 3), (24, 3)])
            self.assertEqual(r.rf(HUD + 0x7C4, 1), (0,))

    def test_radar_settings(self):
        for r in self.runs("compare_hud_draw_radar"):
            reads = []
            profile = 0x10040000
            r.wr(addr("g_GameSettings"), profile)
            r.wr(addr("g_bTeamDM"), 1)
            r.wr(addr("g_NumPlayers"), 0)
            r.wr(addr("g_NumBotsCreated"), 0)
            for slot in (704, 192, 168, 184):
                r.slot(VTABLE, slot, lambda s=slot: reads.append(s) or 1)
            r.call("DrawRadar__15CHeadsUpDisplay", HUD)
            self.assertEqual(reads, [704])
            r.wr(profile + 0x32034 + 20, 0x80000)
            r.call("DrawRadar__15CHeadsUpDisplay", HUD)
            self.assertEqual(reads[1:], [704, 192, 168, 184])

    @staticmethod
    def font_stubs(r):
        colors, scales, text = [], [], []

        def dimensions(reg, width, height):
            r.wf(r.rr(reg), width)
            r.wf(r.rr(reg + 1), height)

        def format_text():
            fmt = r.text(r.rr(4))
            args = tuple(r.rr(5 + i) for i in range(fmt.count("%")))
            result = fmt % args
            r.cstring(r.rr(3), result)
            return len(result)

        r.at("sprintf", format_text)
        r.at("floorf", lambda: r.fw(1, math.floor(r.fr(1))))
        r.at("GetColor__5CFont", lambda: r.wr(r.rr(3), 0x11223344))
        r.at("SetColor__5CFontG6CColor", lambda: colors.append(r.rd(r.rr(4))))
        r.at("GetScale__5CFontRfT1", lambda: dimensions(4, 1.25, 1.5))
        r.at("SetScale__5CFontff", lambda: scales.append((r.fr(1), r.fr(2))))
        r.at("GetJustification__5CFont", lambda: 2)
        r.at("SetJustification__5CFontUi", lambda: None)
        r.at("GetRenderedSize__5CFontPCcRfT2", lambda: dimensions(5, 30, 12))
        r.at("FONT_getrecta", lambda: dimensions(7, 30, 12))
        r.at("DrawText__5CFontffPCc", lambda: text.append((r.fr(1), r.fr(2), r.text(r.rr(4)))))
        return colors, scales, text

    def test_timer(self):
        for r in self.runs("hud_draw_timer"):
            colors, scales, text = self.font_stubs(r)
            r.at("GetCompassPosition__15CHeadsUpDisplayRfT1f", lambda: r.wf(r.rr(4), 48, 32))
            r.wr(addr("g_bInMultiplayerMode"), 1)
            r.wf(addr("_7CScreen.m_2dYScale"), 1)
            r.wf(addr("_7CScreen.m_2dYDisp"), 0)
            r.wf(HUD + 0x844, 3.25, 0.5, 1, 0.75)
            r.call("DrawTimeRemaining__15CHeadsUpDisplay", HUD)
            self.assertEqual(colors, [0xA0A0A0FF, 0x11223344])
            self.assertEqual(scales, [(0.75, 0.75), (1.25, 1.5)])
            self.assertEqual(text, [(72, 464, "03:15")])

    def test_target_fade(self):
        for r in self.runs("compare_hud_draw_target"):
            colors, scales, text = self.font_stubs(r)
            r.wr(addr("g_NumPlayers"), 4)
            r.wf(HUD + 0x7F0, 0.25)
            r.cstring(HUD + 0x7F4, "target")
            r.fw(1, 1)
            r.call("DrawTargetName__15CHeadsUpDisplayf", HUD)
            self.assertEqual(colors, [0xC0C0C07F, 0xC0C0C07F, 0x11223344])
            self.assertEqual(scales, [(0.5, 0.5), (0.5, 0.5), (1.25, 1.5)])
            self.assertEqual(text, [(320, 228, "target")])
            self.assertAlmostEqual(r.rf(HUD + 0x7F0, 1)[0], 0.25 - 0.0166833512)

    def check_ammo(self, players, coop, expected):
        for r in self.runs("hud_bullet_stats"):
            colors, scales, text = self.font_stubs(r)
            r.wf(HUD + 0x7C8, 1, 0, 1, 1)
            r.wr(addr("g_NumPlayers"), players)
            r.wr(addr("g_bCoopMultiplayer"), int(coop))
            r.wr(addr("g_bInMultiplayerMode"), int(players > 1 and not coop))
            if coop:
                r.wf(addr("g_viewport"), 10, 20, 330, 260, 320, 240)
            r.at("GetCurrentWeapon__C13CPlayerObject", lambda: 0x10030000)
            r.at("GetBulletStatsRightBottom__15CHeadsUpDisplayRfT1", lambda: r.wf(r.rr(4), 640, 480))
            r.at("GetCurrentWeaponClipAmoCount__C13CPlayerObject", lambda: 6)
            r.at("GetCurrentWeaponReserveAmoCount__C13CPlayerObject", lambda: 48)
            r.at("GetNumGrenades__C13CPlayerObject", lambda: 3)
            r.at("GetCurrentBulletSprite__C13CPlayerObject", lambda: 0)
            r.at("GetBulletSprite__C7CWeapon", lambda: 0)
            r.wr(PLAYER + 0xE78, 0x10032000)
            r.call("DrawBulletStats__15CHeadsUpDisplay", HUD)
            self.assertEqual(colors, [0xFFFFFFFF])
            scale = 0.75 if players > 2 else 1
            self.assertEqual(scales[0], (scale, scale))
            self.assertEqual(text, expected)

    def test_ammo(self):
        self.check_ammo(1, False, [(476, 400, "6"), (554, 400, "48"), (408, 400, "3")])

    def test_ammo_coop(self):
        self.check_ammo(2, True, [(227.5, 200, "6"), (287, 200, "48"), (154.5, 200, "3")])

    def test_ammo_competitive(self):
        self.check_ammo(4, False, [(570, 464, "6"), (608, 464, "48"), (502, 464, "3")])


if __name__ == "__main__":
    unittest.main()
