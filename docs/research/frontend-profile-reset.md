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
