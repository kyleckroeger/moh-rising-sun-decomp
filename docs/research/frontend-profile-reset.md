# Profile and time-scale transitions

AI-assisted GR8E69 reconstruction using executable symbols and existing
settings, script and menu declarations. These functions match the native game
profile with their original data.

- `CGameSettings::PerformSavePointResponse` at `0x80171020` handles soft saves
  immediately. A paused menu leaves a regular request pending. The keyboard
  callback can change the active profile, so the code reloads the name flag
  before pushing the save screen.
- `CGameSettings::SetSkuType` at `0x80171174` recognizes eight case-insensitive
  codes in the `game` section. Unknown codes log a diagnostic and choose zero.
  The movie settings fragment owns the shared eight-byte section name at
  `0x802ac0fc`.
- `CGameSettings::Set_currentDifficulty` at `0x8017152c` writes the primary
  profile's solo difficulty or both selected profiles' cooperative difficulty.
- `SlowMOH_Start`, `SlowMOH_Stop` and `SlowMOH_Update` at `0x80171d38`,
  `0x80171e48` and `0x80171eb8` manage the local script owner and remaining
  time. Replacing or expiring an owner sends event 115. Both linear edges
  use the ramp-out duration as the divisor. The original permits a zero
  ramp-out and contains no guard on the rising edge. The timer consumes
  the original delta before the caller's delta is scaled.

[PowerPC tests](../../tests/test_movie_shell.py) check save deferral, soft
saves, a newly named player, SKU fallback, both difficulty paths and a
slow-motion cycle with different ramp durations. The script event, clamp
and menu services use test doubles.

## Core multiplayer resets and settings

The exact reset at `0x8016cd10` writes four player records starting at
`+0x32024`. The trailing word of each record overlaps the following slot's
leading bytes in the previous view. The last reaches `+0x32070`. Default
names run from Player 1 through Player 4, with health 100. A separate reset
clears eight 24-byte deathmatch statistics records and two team totals.
The weapon setter changes only the first matching slot of the requested
player. The unlock cheat calls `UnlockLevel` with levels 1 through 11 and
its second argument false. The [PPC tests](../../tests/test_runtime_initialization.py)
check the statistics boundaries and the first-match behavior.

## Player profile reset

The [player reset](../../src/shell/profile_total_reset.cpp) at `0x801719f8`
clears all 14 cheat words, initializes profile options and calls the reset
methods for 20 saves and 11 pairs of solo and cooperative statistics.
It clears 16 favorite names and copies `DEFAULT` into the 17-byte online
name. The 22 level records end at offset `0xc598`. The language bit is set
only for SKU 1 with a nonzero language, including the sentinel -1.

The movie settings fragment still owns the entire original literal range.
Its 652-byte pool is now split into 484 bytes preceding the name, the
eight-byte name at `0x802ac2e8` and 160 bytes of following strings with
four-byte alignment. The shared declaration lets the comparison reproduce
the complete name independently and place the four floats at `0x802ac458`.
The existing 3,076-byte code section and all of its data remain identical.

The comparison builds to 708 bytes, with 93 differing bytes and 93.45198%
objdiff similarity. Register allocation and the order of stores still
differ. The [PowerPC fixture](../../tests/test_movie_shell.py) compares
the full record, including untouched bytes, for both sound modes and
four SKU/language cases. It stubs the reset methods and name copy and
checks their arguments. This function earns no exact credit.
