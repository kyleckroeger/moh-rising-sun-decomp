# Multiplayer bot setup

This AI-assisted comparison uses the GR8E69 symbols, control flow, literal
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

The native comparison preserves the entire 424-byte literal pool at
0x802b1c74. Three intervening methods (WhichFlag, IsSkinUnlocked and
ValidateSkin) are exact linked context only. The parent event handler emits
44 extra bytes, moving the following three methods. The child event
instructions agree in objdiff, but its call displacements change with its
address. Its references include earlier strings shared with the parent and
the child initializer. Keeping the combined comparison preserves the literal
addresses and avoids claiming independent linkage.

`tests/test_mp_bot_menu.py` runs original and compiled PPC in Unicorn with
UI, string, movement and localization stubs. It compares traces and state for
noncontiguous controller assignments, empty slots, team and skin changes,
undo, edit-mode navigation, blocked movement and Ready. The checks do not
exercise rendering or actual controller input.
