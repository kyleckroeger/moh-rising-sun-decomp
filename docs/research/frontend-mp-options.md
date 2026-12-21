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

## Comparison-only methods

| Method | Address | objdiff | Open difference |
| --- | --- | ---: | --- |
| PackageHandler::HandleSaveGameEvent | 0x8018882c | 99.66% | Joined controller loop register allocation |
| HandlerSplitScreen::Init | 0x80189918 | 95.45% | Two adjacent instructions scheduled in reverse order |
| HandlerSplitScreen::HandleEvent | 0x801899f8 | 87.12% | Loop peeling, register lifetimes and retry paths |
| HandlerMPGameOptions::Init | 0x8018bb04 | 73.83% | Human and bot loop layout, slot indexing and register allocation |
| HandlerMPGameOptions::HandleEvent | 0x8018c054 | 99.78% | Compact controller index loop |
| HandlerSaveProfile::HandleEvent | 0x8019b5c0 | 97.81% | Device iteration and joined controller loop |

The save-profile comparison extends the existing HandleTick measurement.
Both use the exact constructor, destructor and device-text helper as context.
The MP list labels and button strings are independently emitted and checked
against their original shared addresses. `MPMenuSetup.h` gives scoped views of
20-byte strides from settings +0x3201c and +0x32140. The split screen writes
port pairs at +0x32033 and +0x32034 with the same stride. Full slot boundaries
and the meanings of both port bytes are still uncertain.

[PowerPC tests](../../tests/test_frontend_online_menus.py) cover sparse
controller masks, split-screen retry and selection, device cycling and
declining a save, a pause sequence, time and score wraparound, and the
single-player and resumed-match setup paths. The setup checks compare the
settings bytes and callback traces. UI, storage and input calls are stubbed.
Actual memory-card I/O and gameplay remain untested.
