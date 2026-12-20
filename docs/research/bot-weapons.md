# Bot weapon sets and script targeting

These AI-assisted fragments come from the pinned GR8E69 instruction streams,
symbols and data. The working profile matches the neighboring bot and script
units. Names for fields and inline helpers are descriptive.

## Weapons and pickups

`CBotObject::AddWeaponSet` and `ResetWeaponSet` at `0x8009e564` and
`0x8009e6b8` both look up level resource type 13 by the current weapon-set ID.
Entry 2 gives the slot count and CRCs. Entries 3 and 5 supply the availability
flags and initial ammo. The one-weapon override selects the slot in
`g_bBotStartWeapon`. Entries 1 and 4 supply the grenade CRC and ammo.
Reset caps the reserve at the signed short at property offset `+0x12`, clears
the clip and calls `DoneReloading`.

Both functions write a zero or one at bot offset `+0x1a44` with a 40-byte
stride. This identifies the field previously declared as a weapon pointer
at `CBotWeapon +0x24` as a possession flag. `HitPickup` at `0x8009ead0` also
sets this flag after finding a matching weapon for pickup type 3. The
original accepts type 2 or 3 for disposal even if no CRC matches.

## Motion and grenades

`EstimateEnemyPosition` extrapolates only if horizontal displacement is
nonzero. It scales the full displacement by a random factor from 10 to 50
and clips the segment to a path boundary. `ThrowGrenade()` uses a separate
factor of 10 when a visible enemy exists, falling back to the retreat point.

`BeginUpdate` starts the pending throw after the clock passes a nonnegative
deadline. It places the grenade one unit above the AI position, issues
the type-zero shot and services the pending weapon in that same call.
`AttemptUpdate` then derives the world volume from joint matrix 1 and the bot
matrix. The matrix order and shared temporary follow the three native calls.

## Script behavior

Both enemy-grenade built-ins add slot 3 with 999 ammo. The current weapon's
property at `+0x62` controls the second argument to `SetCurrentWeapon`. Two
distinct CRC caches and guards survive as file-local symbols in
`bsbifunc.cpp` from `0x803261f8` through `0x80326207`. The external declarations
refer to that existing storage. Each built-in computes its own CRC on first
use. The explicit-target form still falls through after adjusting the stack
on an invalid target and assumes a usable soldier in the subsequent calls.

`CanMeleeTarget` requires an AI soldier or AI player and rejects a player
with bit `0x8000` in the word at `+0xd44`. The waypoint orientation built-in
takes the horizontal projection of the waypoint's front vector onto the
object's right and front vectors, then calls `MathFunAtan2F`.

`tests/test_bot_weapons.py` checks both caches, weapon selection, reserve and
clip reset, the strict timing boundary and the follow-up reload in isolation.
External services are stubbed in these PowerPC runs.
