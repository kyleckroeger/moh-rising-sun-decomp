# Popup placement, subtitle timing and objective display

These AI-assisted reconstructions use GR8E69 PowerPC instructions, symbols and
literal references. They use the established ProDG 3.8.1 profiles. The full storage layouts remain open.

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

## Subtitle queue

[DisplaySubtitle](../../src/ui/pum_messages.cpp) at `0x8017af0c` matches
all 2,524 bytes. The leading caret bypasses the language preference
check. Backslash-n, bracketed decimal delays and a 40-character boundary
determine line breaks. The 20-entry queue retains existing end times before
scheduling new lines. The code assumes well-formed markers and a positive
line limit.

Passing the end sentinel explicitly to the insertion helper keeps its
address outside the parser loop and restores the 408-byte frame. The trim
loop checks for an empty span before reading the previous character.

The next three functions in `pumhandler.cpp` are the constructor, destructor
and `Load` method of `CUserMessageTable`. Compiling them with the parser
reproduces the contiguous 152-byte constant pool at `0x802ad360` with an
ordinary `10.0f` multiplier. This restores the floating-point register
allocation. The parser and the three table functions now link as a
single 3,160-byte unit. The startup unit still owns the 28-byte allocator
literal at `0x802acfe4`. Both copies are checked.

The numeric parser checks a flag that stays false and exits on a
non-numeric character. The single-pass `do` block around `strchr`
changes how ProDG allocates the marker address and flag to r26 and r24.
It performs one lookup per test. The block structure is inferred.

[Isolated PowerPC checks](../../tests/test_frontend_online_menus.py) cover
five placements, clipping and duplicate refresh, subtitle suppression,
forced text, line delays, queue allocation and objective index bounds.
Fourteen further cases check timing, color and queue links across repeated
calls, including adjacent delays, repeated line breaks, the 40-character
boundary and the 20-entry limit. The checks stub allocation, UI services
and string functions. They do not test in-game presentation.
