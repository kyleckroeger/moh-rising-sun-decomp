# Multiplayer bot setup

This AI-assisted reconstruction uses the GR8E69 symbols, control flow, literal
references and calls in `handlerMPBots.cpp`, together with earlier local menu
trials. Field names in the player and bot views are inferred.

| Address | Method | Evidence |
| --- | --- | --- |
| 0x8018cfc4 | HandlerMPBots::Init | Saves two counts, four player records and eight slots. Iterates the four bits of the shell's controller mask and pushes MPBotArrows.fng once per human. |
| 0x8018d6a8 | HandlerMPBots::HandleEvent | Tests previous and next team requests before character requests. Undo restores the snapshot and sends a parent-close message with destination -3. |
| 0x8018e228 | HandlerMPBots::SetOptionsProperties | Recounts bots and players, translates the selected skin and team, and assigns localized PLAYER labels to connected controllers in bit order. |
| 0x8018e4d4 | HandlerMPBotChild::Init | Maps the controlling bit to its one-based player number, records ownership and selects the initial button. |
| 0x8018e648 | HandlerMPBotChild::HandleEvent | Uses the file-local guarded color and ReadyButton hash. Dispatches MoveMe outside edit mode and alternates character and team buttons during editing. Ready sends parent close to -2. |

The shared PlayerBoxes table has four columns with a twelve-byte stride.
Each row stores owner, bot flag, list index and team in four consecutive
bytes. Row two holds Ready positions. The first two rows map to settings
slot `column + 4 * row`. Saved skin -1 selects list entry 16, which human
character cycling skips. Active entries encode as `index + 15 * team - 1`.
The counts at profile +0x3201c and +0x32022 and the per-player bytes at
+0x32024 and +0x32025 precede the eight 20-byte slots at +0x32140.

The [child unit](../../src/frontend/handler_mp_bot_child.cpp) links the
372-byte initializer at `0x8018e4d4` and the 1,524-byte event handler at
`0x8018e648`. Both functions and every string section match. The label groups model adjacent literals with four-byte
alignment. Their grouping is inferred, with script `Highlight` kept separate
from the Ready button so each address is taken independently.

The [parent unit](../../src/frontend/handler_mp_bot_menu.cpp) links the
4,708 bytes from `Init` through `HandleEvent`, including the previously
linked `WhichFlag`, `IsSkinUnlocked` and `ValidateSkin`. Only
`SetOptionsProperties` remains partial. Its comparison checks the five
linked parent methods in place. The current 684-byte comparison uses a
function-scoped controller index and restarts the scan for each human
slot. It keeps a reference to the shell's localizer pointer across the
language query, so the pointer value is read after the call. This reduces
the difference from 495 to 246 bytes and raises similarity from 88.50%
to 88.65%.

The parent emits 248 bytes of the string pool at `0x802b1c74`. The child
owns the shared `Hide` and `MPBot Parent Close` labels. Both fragments
verify each complete label. The comparison adds the 12-byte player format.
The child owns the 44-byte group at `0x802b1d78`. These declarations preserve
the original addresses and assume no additional string storage.

`tests/test_mp_bot_menu.py` runs original and compiled PPC in Unicorn with
UI, string, movement and localization stubs. It compares traces and state for
noncontiguous controller assignments, empty slots, team and skin changes,
undo, edit-mode navigation, blocked movement and Ready. The checks do not
exercise rendering or actual controller input.
