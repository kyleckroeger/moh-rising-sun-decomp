# Frontend follow-up: FEng, menus, HUD and save popups

This batch links 96 more functions: 52,224 original code bytes, from 2,104,856 to
2,157,080 (86.559081%). The functions were already reconstructed and measured by
earlier batches. The work was finding source forms that the recorded compiler
profile turns into the original instructions. No compiler flags changed.

| Area | Units |
| --- | --- |
| FEng packages, objects and scripts | `feobject_*`, `fepackage_*`, `fereader_*`, `frontend_FEScript`, `fekeytrack_*`, `fetype_create_*` |
| FEng engine, input and math | `fengine_*`, `frontend_FEButtonMap`, `feng_matrix`, `frontend_FEKeyInterpLinear` |
| List boxes and localization | `fecode_*`, `felistbox_*`, `felocale_*` |
| Menu handlers and shell | `handler_*`, `frontend_handlerBonusOptions`, `frontend_shellManagerScreens`, `frontend_shellManager`, `slider_*` |
| HUD, settings and saves | `hud_draw`, `hud_draw_compass`, `hud_draw_sprite`, `settings_*`, `savepopup_*`, `mc_generate_crc`, `mc_verify_crc` |

## Fragments joined

Some functions match only when built with their neighbors, because one literal pool
serves all of them. Each group below is a contiguous run of functions from one
original file, and now has one source. Their separate string sections are gone.

| Source | Contents | Pool |
| --- | --- | --- |
| [`frontend_shellManagerScreens`](../../src/frontend/shellManagerScreens.cpp) | `shellManager.cpp`, `0x80181ce4` to `0x80182824` | `0x802ae3ec`, 88 bytes |
| [`handler_split_event`](../../src/frontend/handlerSplitScreen.cpp) | `HandlerSplitScreen` | `0x802b1280`, 188 bytes |
| [`frontend_handlerPauseOutro`](../../src/frontend/handlerPauseOutro.cpp) | `HandlerLeaderboard` | `0x802b4dec`, 344 bytes |
| [`hud_draw`](../../src/ui/hud_draw.cpp) | `CHeadsUpDisplay`, constructor through `Draw` | `0x802ac848`, 1,028 bytes |

The last constant of `Draw` keeps its own section: the strings of the unfinished
`DrawFragCount` follow it directly, without the padding a separate object adds.

## What the instructions show

- **Function statics.** Event hashes in the handlers are real function statics.
  Their storage, guards and order match the original `.bss`.
- **Vector copies.** `FEVector2` and `FEVector3` assign through out-of-line
  operators, but many copies are expanded in place. Small inline helpers cover both.
- **Aggregate quads.** `Draw` initializes its full-screen quads as arrays; the
  compiler makes the `memset` calls itself.
- **Object flags.** `FEObject::flags` is read and written as one word. The former
  bit-field view did not produce the original accesses and is removed.
- **Sprite paths.** The five default HUD paths are emitted before the constructor's
  constants, as strings used by inline functions defined above it are.

## Inferred

Inline helper names, `FECellImageRect`, `FECellResource`, `PlayerBlock`, the named
split-screen and sharing bits and the HUD path accessors are descriptive names that
are not in the symbol table.

## Remaining differences

- [`frontend_SaveGameCore`](save-popups.md) now matches all 1,128 bytes. It takes
  a reference to the height scale next to the width load and reads the
  height after the original `sinf` call. The sine result is unused.
- [`frontend_MemoryCardPopup`](frontend-popup-list.md) now links both methods.
  The original file's local guards and event slots are resolved by their
  existing names and file index, so the earlier static can stay separate.
- `frontend_packageHandlerEvents` also links with the original file’s local guard symbols.
  [The multiplayer profile event](frontend-menu-events.md#comparison-boundaries-and-checks)
  now builds with the preceding tick and its own static hashes.

## Second batch

Thirteen more functions in ten units add 11,932 bytes, to 2,320,756 (93.127055%): the
stateless F3 and quaternion evaluators, `FnPoseAnim::EvalPose`, `ViewPort::SetShape` and
`SetPerspective`, `DrawRadar`, `DrawTargetName`, the shell's `RenderString` and
`DoCoopUnjoin`, `GetRCMPChunk` and the matrix `SerializeDelta`. [The multiplayer bot menu](frontend-mp-bots.md) now links
`Init` and `HandleEvent` while keeping the two following functions partial.

The early quaternion drafts used the same assignment on both branches of a
second direction check and were left out of this batch. The later
[quaternion matches](../Animation.md#quaternion-evaluators) distinguish a
cache hit from a key change and reproduce CR7 in all four evaluators.
The draft of `CMemoryCardPopup::Display` with four empty tests of option
strings was excluded. The [later reconstruction](save-popups.md#display-follow-up)
models an inferred label check and tests the saved conditions at each callback.

## Checks

Every linked unit passed the exact byte, data, symbol and dependency checks, and the
complete rebuilt image is identical. The behavior tests find units through one
helper, so the existing cases for these functions still run after a unit is linked.
No gameplay or hardware test was performed.

Claude assisted with the source forms, integration and documentation.
