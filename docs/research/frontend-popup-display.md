# Popup placement, subtitle timing and objective display

These AI-assisted reconstructions use GR8E69 PowerPC instructions, symbols and
literal references. Exact fragments and guarded comparisons share established
ProDG 3.8.1 profiles. The full storage layouts remain open.

## Exact fragments

`PopUpMessageHandler::AddPopUpMessage` at 0x80179e94 selects one of four
80-byte slots per placement. The top placement caches 59 characters and
refreshes an existing message before applying viewport time scaling. A global
message in multiplayer or co-op has its duration multiplied by the player
count. The lower placement's top coordinate changes with the co-op split bit.
The original code can shorten a caller's writable string in place.

`UpdateObjectBaseKeyColor` and `CPlayerObjectives::UpdateUI` share Display
and Hide labels. Both scripts use track zero and key -1. Hide receives the
same RGB values with zero alpha. The UI numbers only visible objectives,
selects green for bonus entries and toggles checked and clear boxes separately.
The word at +208 clears once the choreography object is found.

`AddObjective`, `ShowObjective` and `ChangeObjectivePrompt` match all 292
bytes at 0x8017bf80. Each decrements the unsigned ID and returns when the
index is at least ten. This also rejects zero by unsigned wraparound.
Sharing the check in a statement macro reproduces the argument scheduling
for both message-table lookups.

## Guarded comparisons

- `DisplaySubtitle` at 0x8017af0c measures 97.88% in objdiff. The leading
  caret bypasses the language preference check. Backslash-n, bracketed
  decimal delays and a 40-character boundary determine line breaks. The
  20-entry queue retains existing end times before scheduling new lines.
  Queue insertion, parsing and floating-point scheduling still differ.
  The input is assumed to contain well-formed markers and a positive line
  limit. No additional malformed-input policy is inferred.

[Isolated PowerPC checks](../../tests/test_frontend_online_menus.py) cover
five placements, clipping and duplicate refresh, subtitle suppression,
forced text, line delays, queue allocation and objective index bounds. The
checks stub allocation, UI services and string functions. They do not test
in-game presentation.
