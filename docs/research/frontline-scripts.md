# Frontline script adaptations for GR8E69

Codex assisted with adapting the [built-ins](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/bsbifunc.cpp)
and [script startup routines](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/bsutil.cpp)
reconstructed by kyleckroeger and contributors for Medal of Honor Frontline.
The [licensing notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)
at revision `0c72cd69ec2edfdf286e1ebfe90cb466daaca801` cover their original
reconstruction work under CC0 1.0. Addresses, sizes, calls and field accesses
below come from the pinned Rising Sun executable.

Eleven routines passed native ProDG 3.8.1 unit verification across 9,780
additional text bytes. The 416-byte ammunition handler is comparison-only.
The table omits the `BIFunc_` prefix on built-ins.

| Function | GR8E69 entry | Text bytes | Unit check |
| --- | --- | ---: | --- |
| `GetWayPointInfo` | 8010acc8 | 1,756 | Exact |
| `UpdateFragCount` | 8011c0d0 | 1,448 | Exact |
| `GetPropById` | 801105c4 | 1,144 | Exact |
| `BSUtilInitScriptingSystem` | 800f8530 | 1,136 | Exact |
| `SetMood` | 80110a3c | 1,060 | Exact |
| `GetSoundInfo` | 8010b53c | 972 | Exact |
| `AttachToWaypoint` | 8010f484 | 740 | Exact |
| `SetBlinkState` | 80110fbc | 536 | Exact |
| `HierObjectGetAimAngle` | 80115ab0 | 504 | Exact |
| `AddPlayerAmmo` | 8010c060 | 416 | Partial |
| `MechFollowPath` | 80114388 | 400 | Exact |
| `GiveEnemyGrenadeWeapon` | 80111b90 | 232 | Unregistered |
| `BSUtilPreLoadScriptCallback` | 800f8bf4 | 84 | Exact |

## Built-in arguments and storage

- `GetWayPointInfo` takes a trigger index or a script object. Selector 0
  tests the side projection against +0.7071 and then −0.7071, preserving
  both unordered branches. Selectors 1 and 2 return float bits for distance
  and angle. Selector 7 always uses the raw script argument. Selector 8
  reads `RetriggerTime` using the separate literal at `0x802a59fc`. Selector
  9 normalizes and clamps the target angle relative to cover to ±π/2 and
  retains two diagnostic prints.
- `UpdateFragCount` records a multiplayer kill with both moving scene nodes.
  The prompt paths distinguish team kills, ordinary kills and self kills.
  The attacker can be a tank. The victim prompt can include a weapon name.
  The append call uses the word at player offset 4312 and the display call
  uses the halfword at 4314. Extending `script_position_and_prompts` after
  `GetMPWeaponPrompt` lets the compiler place the empty name initializer at
  `0x802a606c` inside one contiguous 64-byte pool. A separate object would
  overlap four bytes of the previous unit's alignment padding.
- `GetPropById` skips the caller and scans boxes before falling back to
  tanks. The initial distance limit is 1,000. The original repeats the
  square root for a winning candidate. The four-byte `.rodata.id_field`
  pool is identical to the one owned by `script_soldier_attach`. The
  manifest uses `shared_from` for that whole pool.
- `SetMood` selects the facial expression, jaw motion and blink state,
  preserving the number and order of random draws. Mood 2 reads an
  expression word at soldier offset `+0x10e8`. `SetBlinkState` inlines
  the timing fields also used in `src/scene/SoldierExpression.cpp`.
- `GetSoundInfo` queries azimuth, integer distance, weapon sound type or
  scaled speed. Mission 4 level 2 adds 0.16 to both path speeds used in
  the ratio for path states above 1. The velocity fallback multiplies by
  220 and the unnamed float at `+0x90`.
- `AttachToWaypoint` preserves translation when direction 2, 3 or 4 turns
  the matrix by −π, −π/2 or +π/2 respectively. The attachment call uses
  30.0. `HierObjectGetAimAngle` selects a vector at tank offset 3024 or
  3040, adds the supplied height and returns pan or negated tilt in degrees.
  `MechFollowPath` treats a speed above 1,000 as reverse, subtracts 1,000
  and scales the remaining speed per frame. Acceleration uses the square
  of the input plus one, computed as `(accel + 1) * (accel + 1) * 0.001f`.

## Startup and reset

`BSUtilInitScriptingSystem` frees script objects and deletes the old memory
stack on reset. Resource type 27, entry 69 supplies the message registration
limit, with 4,000 as the fallback. Each memory requirement advances to the
next 16-byte boundary even for aligned sizes. The four allocator requests
use size/count pairs 68/50, 128/50, 320/100 and 600/28. A reset preserves
the class list. Normal startup registers `BSUtilPreLoadScriptCallback` for
resource type 9. This callback copies the name into a 64-byte buffer and
removes the last four characters before class lookup.

## Comparison and remaining blocker

`AddPlayerAmmo` resolves the inventory object or compares the thrown weapon
CRC. The latter path assumes a valid weapon pointer. For a previously
unselectable weapon, notification enables the weapon and may display a
prompt. With no current weapon the handler sets state 3, sends event 164
and cycles forward. Six instruction bytes differ because the native compiler
exchanges registers r27 and r28 for the stack pointer argument and amount.
The original routine remains in the reconstructed image.

`GiveEnemyGrenadeWeapon` produced matching instructions and literals in an
isolated probe. Its local CRC and initialization guard occupy four bytes each
at `0x803261f8` and `0x803261fc`. The target guard is `_.tmp_2.12273` while
the isolated compile emits `_.tmp_0.217`. The different guard index blocks
storage verification. Recover the preceding local static declarations before
registering this function.

The optional Unicorn checks in `tests/test_frontline_scripts.py` compare
original and native PowerPC execution with external calls stubbed. Seven
ammunition cases cover inventory, thrown weapons, empty slots, CRC mismatch,
notifications, prompts and weapon cycling. Eleven blink inputs check stack
adjustment, timer reset and all five interval and duration fields. These
isolated checks do not exercise a running game.
