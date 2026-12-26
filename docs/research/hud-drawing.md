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

All ten methods link exactly, including their generated data. They were matched as separate units
with ProDG 3.8.1; the whole file uses the [settings of merged files](../WholeFiles.md#compiler-setting)
and `-ffast-math`.

| CHeadsUpDisplay method | GR8E69 entry | Target bytes | Native bytes | Result | Evidence and remaining differences |
| --- | --- | ---: | ---: | --- | --- |
| Constructor | `80172440` | 184 | 184 | Exact | Increments the shared text count, sets the four rect components and clears the high nibble at `+0x7ac`. |
| `Init` | `801727bc` | 1,528 | 1,528 | Exact | Resource type 27 supplies HUD overrides. Type 25 provides the font entry. Two-player and three-or-more-player layouts use separate scale factors. |
| `Draw` | `80172dc0` | 3,036 | 3,036 | Exact | Updates before skipping shell and level exit. Gates the first frame, world HUD, scope overlay, binoculars and letterbox. |
| `DrawFragCount` | `8017399c` | 2,900 | 2,900 | Exact | The second flag stops after the background. Team and free-for-all lists use the existing score sort. Reusing the score pointer and count reproduces the order of the loads before the second sort. |
| `DrawBulletStats` | `80174930` | 3,060 | 3,060 | Exact | Separate co-op and competitive placement for clip, reserve, grenades and icons. |
| `DrawCompass` | `80175944` | 2,580 | 2,580 | Exact | Rotates the dial, reads script health and clips an eight-triangle meter. |
| `DrawHitStatus` | `80176358` | 496 | 496 | Exact | Draws up to four triangles, clamps their opacity and reloads multiplayer mode before submission. |
| `DrawTimeRemaining` | `80176c94` | 540 | 540 | Exact | Uses the fractional minute to derive seconds. Positions the text relative to the compass and the bottom of the viewport, then restores the font. |
| `DrawRadar` | `80176eb0` | 1,684 | 1,684 | Exact | Checks a per-player settings bit and filters teammates. |
| `DrawTargetName` | `80177ee0` | 668 | 668 | Exact | Fades the last half second, scales for the player count and restores justification. |

[`DrawHitStatus`](../../src/ui/HeadsUpDisplay.cpp) reproduces all 124
instructions and its 20-byte constant pool at `0x802acdb0`. At
`4a0bd0b4` the same three setup words appeared in a different order
at +0x30 through +0x38. The target sets up the high half of the address
of `g_bInMultiplayerMode`, clears the direction index and then sets up
the high half of the floating zero address.

A discarded comparison of the flag with its Boolean conversion gives
ProDG an early reference to the address. Compiler diagnostics show that
global common subexpression elimination places the address setup before
the index initialization. A later pass removes the branch, then the
unused load disappears. The comparison is a reconstruction choice.
There is no evidence that the original source validated the flag.
The [negative test](../../tests/test_comparisons.py) rotates those three
words in a private copy and checks that the ten differing bytes still
fail exact verification.

The generated function reads the flag once per vertex and once more
before submitting the triangle. Inactive directions cause no reads.
[Isolated tests](../../tests/test_hud_drawing.py) check nonzero values
other than one and compare the submitted vertices even when a callback
changes the mode. The flag read precedes each alpha byte store.
The compass callback receives the current scale, and the coordinate
calculation reloads it afterward.
A second test enables the compass transform for only the middle vertex
and independently enables the sprite field reset on the fourth read.

[`DrawBulletStats`](../../src/ui/HeadsUpDisplay.cpp) also reproduces
104 bytes of read-only data. In co-op mode, the reserve and grenade
counts share a vertical position 20 units above the projected baseline.
Keeping that coordinate in a separate local reproduces the register
assignment. The ordering of font snapping and icon vertex updates also
affects the generated code. The original local variables are unknown.

## Data and layout

- The file owns its string pool, its data at `802c52e8-802c5980` and its storage at `803e7a40-803e7fe8`.
  The constructor's constants follow 116 bytes of default sprite paths.
- Ten words of the data have no name and no user: a zero among the sprite pointers, two after the text
  count, `1` and `424, 448, 472, 496, 516` before the letterbox vertices, and `2` before `bReady`.
- `DrawSprite` lies among the inline functions, away from the rest of the file. It is written `inline`, after its callers.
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
`python3 tests/test_hud_drawing.py`. The tests run against the
original functions and the compiled units in isolation. They check initial
state and scale selection, first-frame suppression, letterbox geometry,
split-screen scope coordinates, background-only and scored lists, ammunition
text for solo, two-player co-op and four-player competitive layouts,
hit opacity, a missing script, radar settings, timer formatting and
target fading. The tests stub engine calls and draw submissions. They do
not establish rendering fidelity or cover every player, bot and resource
combination.

## Shared sprite drawing

The exact [DrawSprite](../../src/ui/HeadsUpDisplay.cpp) at
`0x8028c450` copies four 24-byte vertices from one of two original local
tables. Centered mode scales the template about its origin. Top-left mode
sets the right and bottom edges. Both fill the four color channels,
optionally rotate each vertex, translate it and submit four vertices
with primitive type 5. The 24-vertex working buffer remains external.

The native function is 572 bytes and now matches exactly.
[Isolated tests](../../tests/test_hud_drawing.py) check both anchor
modes, zero and nonzero angles, the call arguments, UVs, depth, channels
and the byte range written. The rotation stub performs a quarter turn
to expose the order of operations.
