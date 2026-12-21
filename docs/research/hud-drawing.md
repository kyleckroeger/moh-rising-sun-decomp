# Heads-up display initialization and drawing

This AI-assisted reconstruction covers ten methods in the GR8E69
`HeadsUpDisplay.cpp` symbol group at file index 1509. The
[Frontline UserInterface.cpp](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/UserInterface.cpp)
reconstruction by kyleckroeger and contributors, released under
[CC0 1.0](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md),
helped identify the HUD control flow and the responsibilities of
`Draw` and `DrawFragCount`. Rising Sun has its own two-argument scoreboard
method, player and bot records, and co-op paths. The implementations here
follow Rising Sun's symbol boundaries, memory accesses, arithmetic and calls.

## Native measurements

All ten methods use the existing `hud_hit.json` settings, ProDG 3.8.1 with
`-O2 -G0 -fno-exceptions -fno-implicit-templates -ffast-math`. The linked
units cover 2,068 exact code bytes. Their generated data also matches.
The other eight methods are guarded with `DECOMP_COMPARE`. Their objdiff
scores measure similarity only. They keep the original code in the normal build.

| CHeadsUpDisplay method | GR8E69 entry | Target bytes | Native bytes | Result | Evidence and remaining differences |
| --- | --- | ---: | ---: | --- | --- |
| Constructor | `80172440` | 184 | 184 | 77.11% | Increments the shared text count, sets the four rect components and clears the high nibble at `+0x7ac`. Register allocation, bit clearing and store order differ. |
| `Init` | `801727bc` | 1,528 | 1,528 | Exact | Resource type 27 supplies HUD overrides. Type 25 provides the font entry. Two-player and three-or-more-player layouts use separate scale factors. |
| `Draw` | `80172dc0` | 3,036 | 3,020 | 83.34% | Updates before skipping shell and level exit. Gates the first frame, world HUD, scope overlay, binoculars and letterbox. Overlay vertex setup, profile access and branch layout differ. |
| `DrawFragCount` | `8017399c` | 2,900 | 2,928 | 93.06% | The second flag stops after the background. Team and free-for-all lists use the existing score sort. Player indexing, sorting call setup and text layout arithmetic differ. |
| `DrawBulletStats` | `80174930` | 3,060 | 3,064 | 86.32% | Separate co-op and competitive placement for clip, reserve, grenades and icons. Scratch variables, scale arithmetic and the icon placement paths differ in generated code. |
| `DrawCompass` | `80175944` | 2,580 | 2,600 | 95.66% | Rotates the dial, reads script health and clips an eight-triangle meter. Fan geometry and floating-point scheduling still differ. |
| `DrawHitStatus` | `80176358` | 496 | 504 | 82.85% | Draws up to four directional triangles. Clamps opacity before conversion to a byte. Loop indexing and position arithmetic differ. |
| `DrawTimeRemaining` | `80176c94` | 540 | 540 | Exact | Uses the fractional minute to derive seconds. Positions the text relative to the compass and the bottom of the viewport, then restores the font. |
| `DrawRadar` | `80176eb0` | 1,684 | 1,684 | 98.92% | Checks a per-player settings bit and filters teammates. A settings address and floating-point loads around the angle calculation differ. |
| `DrawTargetName` | `80177ee0` | 668 | 668 | 94.03% | Fades the last half second, scales for the player count and restores justification. Register assignment and arithmetic order differ. |

## Data and layout

- `Init` owns the 116-byte pool of default sprite paths at `802ac848`
  and 848 bytes of additional strings and constants at `802ac8cc`. The
  constructor literals between them belong to its separate comparison.
  The timer owns 20 bytes of text at `802ace44`, 24 bytes of numeric
  constants at `802ace58` and a four-byte margin at `802ace70`.
- `DrawCompass` shares the end of the existing compass constant pool.
  The comparison compiles `hud_compass` as context, then measures only the
  draw method. Both earlier routines remain exact in a normal build.
- A sprite vertex occupies 24 bytes with texture coordinates at the start,
  position at `+8` and color at `+20`. The 576-byte `TempVerts` array can
  hold 24 vertices. The default letterbox path scales all 24 after copying
  the eight vertices in `LetterBoxVerts`. The ammunition icon loops read
  the first vertex's alpha again after writing it.
- The 320-byte `g_Scores` contains two groups of eight 20-byte records.
  The radar stores eight 32-byte records, including a team byte at `+16`.
  The settings read is at profile offset `0x32034 + 20 * player index`.
  The meanings of individual flags, the scope and binocular sprite names,
  and the names of the three scale fields at `+0x848` through `+0x850`
  remain inferred. The HUD headers describe only fields used here.

## Behavior checks

With Unicorn installed and both builds available, run
`python3 tests/test_hud_drawing.py`. The twelve tests run against the
original functions and the compiled units in isolation. They check initial
state and scale selection, first-frame suppression, letterbox geometry,
split-screen scope coordinates, background-only and scored lists, ammunition
text, hit opacity, a missing script, radar settings, timer formatting and
target fading. The tests stub engine calls and draw submissions. They do
not establish rendering fidelity or cover every player, bot and resource
combination.

## Shared sprite drawing

The [DrawSprite comparison](../../src/ui/hud_draw_sprite.cpp) at
`0x8028c450` copies four 24-byte vertices from one of two original local
tables. Centered mode scales the template about its origin. Top-left mode
sets the right and bottom edges. Both fill the four color channels,
optionally rotate each vertex, translate it and submit four vertices
with primitive type 5. The 24-vertex working buffer remains external.

The native function is 572 bytes with seven differing bytes, scoring
99.79021%. The red and green intermediate registers are exchanged.
[Isolated tests](../../tests/test_hud_drawing.py) check both anchor
modes, zero and nonzero angles, the call arguments, UVs, depth, channels
and the byte range written. The rotation stub performs a quarter turn
to expose the order of operations.
