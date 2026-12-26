# Multiplayer setup, profile saves and pause controls

AI-assisted reconstruction from the pinned GR8E69 symbols, literal pools,
PowerPC instructions and native relocations. All comparisons reuse registered
ProDG 3.8.1 profiles. Member names describe observed access patterns.

## Exact fragments

The leaderboard's two drawing methods share number formatting with the earlier
helpers. A 32-byte entry begins with a name, then deaths and frags at +12 and
+16. The last two words select the side icon and supply the team-kill count.
`SetGroupShowOnly` selects the child script by hash. The co-op options screen
clears the automatic split flag before choosing a layout, then selects health
and ammunition sharing independently. Its display label is shared with Init.

The split-screen destructor queues a close message. Its next-screen method
switches to MPGameOptions.fng. Pause initialization allocates the eight-byte
unplugged-controller helper. The pause controller can be -1, and the byte
at +0x28 starts a 64-byte sequence buffer. The two repeated device reads in
`CheckCheatCodes` and the repeated BulletShield diagnostic are present in the
target. `CheckIfValidPassword` compares the game's FE identifiers directly.
`ActivateCheatNamed_All` unlocks levels 1 through 11 and flags 12 through 30.

`RestoreSerializedData` reads the saved player count but iterates the live
player count. It applies fog start, end and colour in that order, reloads
triggers and sends message 393 after closing the bit buffer. The colour
conversion keeps the original four bytes in the fog object and halves each
channel for the render context.

## Controller loops

The save-game event, save-slot acceptance, both save-profile handlers,
name entry and multiplayer options now match in the verified build. Each
counts joined ports below the controlling port to obtain a player index.
Declaring the initialized loop counter separately and resetting it in the
`for` initializer reproduces the register copy on the shared ProDG profile.
The bot child uses the same pattern for its one-based player number.
This is a source spelling that matches, with no claim about the original
declarations.

`HandlerMPGameOptions::HandleEvent` shares three complete button literals
with the global options handler. The two fragments emit the same named
read-only sections. The global handler owns the copies in the rebuilt image.
The initializer shares the event handler's four list names and five
labels owned by the properties routine. All six shared sections are
verified independently. Only their owners contribute them to the image.

[`HandlerMPGameOptions::Init`](../../src/frontend/handlerMPGameOptions.cpp)
matches all 1,360 code bytes at `0x8018bb04`. It reloads the shell flag
after updating the controller mask. This preserves the branch to the
second check at +0xf0. When resuming, the shell clears its low four bits
and combines the remaining bits with the full saved byte. Only the low
four controller bits contribute to the player count.

The name scan and the per-slot scan each start at port zero. The selected
profile's skin byte supplies both the skin index modulo 15 and the team.
The binary reads the byte again and compares it with 14 immediately after
the name copy at +0x2a8. The comparison survives without a branch that
uses its result. A two-element team tally reproduces this sequence on the
shared compiler profile. The counters are inferred and the build retains
no observable total. The single-pass scopes preserve register lifetimes
through the human assignment, bot fallback and final refresh.

`MPMenuSetup.h` gives scoped views of
20-byte strides from settings +0x3201c and +0x32140. The split screen writes
port pairs at +0x32033 and +0x32034 with the same stride. Full slot boundaries
and the meanings of both port bytes are still uncertain.

[PowerPC tests](../../tests/test_frontend_online_menus.py) cover sparse
controller masks, split-screen retry and selection, device cycling and
declining a save, a pause sequence, time and score wraparound, and the
single-player and resumed-match setup paths. The setup checks compare the
settings bytes and callback traces. UI, storage and input calls are stubbed.
Actual memory-card I/O and gameplay remain untested.

## Leaderboard event handling

`HandlerLeaderboard::HandleEvent` at `0x80198120` sets mode from the team
and friendly-fire flags. Open Leaderboard selects a team or individual
overlay and forwards the caller's input mask. Draw Leaderboard reserves
space for both human players and bots, then visits the two groups in order.
Virtual slots +688, +696 and +704 supply the name, side and player index.
The statistics come from 24-byte records at settings +`0x32078`. Frags
use the score at +12. The word at +20 of a 32-byte row counts its insertion
order, while a team total uses the same word for its member count.

The team with more frags leads. Ties favor the first side unless that side
has no members. The sorting specialization receives the leading side or
-1 for individual play. A team change consumes an extra line. The final
bar gets the Last script in both layouts.

This guarded comparison emits 2,828 bytes for a 2,824-byte target and
scores 97.34% objdiff similarity. Loop-invariant addresses, register
assignment and frame size still differ. The roster uses the project's
STLport vector and the target's named sort specialization. The event
handler and four existing drawing functions now share the established
shell list-box include profile and the original `handlerPauseOutro.cpp`
scope. All 160 bytes of the event literal pool are checked. The Show,
leader and bar strings also occur in the exact drawing unit's context.

The isolated tests use the original vector reserve and sort functions.
A second run with reserve intercepted also exercises both growth paths.
The tests compare team totals, row order, scripts, overlay routing and
allocation sizes. They substitute the actor, allocator and UI services.

## Pause movie callbacks

`PlayHistoricalMovie` and `PlayLettersMovie` at `0x8017ee44` and
`0x8017ee6c` each call `WaitScreen` three times and return. Neither calls
a playback routine here. Both 40-byte
callbacks match. Each reserves a [336-byte frame](../Build.md#stack-frames-with-unknown-locals).
The [isolated checks](../../tests/test_frontend_online_menus.py) confirm
the frame depth and backchain at all three calls and the restored stack
pointer on return. `PauseMenu.cpp`'s string pool still has the header string of the movie player
and the `.MAD` extension, so an earlier version probably played the movies here.
