# Player lifetime, pickups and aiming

This AI-assisted work follows the GR8E69 Disc 1 revision 0 symbols and data
references for `player.cpp`, file record 835. The earlier
[Frontline player research](frontline-player.md) credits kyleckroeger and
contributors for their [CC0 reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/player.cpp).
It helped identify the shape of initialization, the collision volumes and
weapon setup. Rising Sun's tables, property indices, control flow, constants
and object offsets come from the GameCube target.

## Native measurements

All eleven functions below match and contribute 10,324 linked code bytes.
[Target detection](player-detect-targets.md) contributes another 2,296.
The large [frame update](player-begin-update.md) is measured separately.

| Function | GR8E69 address | Target bytes | Compiled bytes | Result |
| --- | --- | ---: | ---: | --- |
| TurnRateToTurnRateMultiplier | 800aacbc | 64 | 64 | Exact |
| CPlayerObject constructor | 800aacfc | 1,996 | 1,996 | Exact |
| Init | 800ab6d8 | 2,080 | 2,080 | Exact |
| CPlayerObject destructor | 800aca50 | 592 | 592 | Exact |
| Draw | 800acca0 | 1,264 | 1,264 | Exact |
| PlaySoundAlias | 800b240c | 324 | 324 | Exact |
| HitPickup | 800b2550 | 1,100 | 1,100 | Exact |
| EjectMountedMGShell | 800b7674 | 1,080 | 1,080 | Exact |
| LookAtTarget::UpdatePlayer | 800b8688 | 1,524 | 1,524 | Exact |
| File initializer | 800ba090 | 256 | 256 | Exact |
| Startup entry for MP_SPEED_SCALE | 800ba240 | 44 | 44 | Exact |

## Evidence and limits

- The startup entry calls the local initializer with priority 65535. The
  initializer writes all four components of the camera offsets and derives
  the movement and sound thresholds from `PHYS_RUNSPEED`. The turn response
  changes slope at 0.5. The compiler preserves the two scaling steps.
- [PlayerConstruction.h](../../include/game/PlayerConstruction.h) models the
  bases, the three collision lists, the STLport weapon map and the eight
  target records as real members, so the compiler emits the table stores
  and member construction itself. The flash sprite is deleted, while the
  shared crosshair is destroyed in place. The order of eight independent
  assignments in the constructor, and of several in `Init`, was found by
  search. Another order may compile to the same code. Gap members and the
  complete class layout remain uncertain.
- `Init` reads resource types 33, 25 and 27. It creates three mounted
  weapons, applies explosion settings, and can start the player crouched.
  The HUD owner at player `+0x1c50` is the pointer at HUD `+0x840`.
  The muzzle string at `0x8029eeb0` is the same complete literal emitted
  by `player_set_mounted`.
- `HitPickup` distinguishes weapon, grenade, message and health pickups.
  Acquiring an unselectable weapon may cycle the active weapon before
  deciding whether ammunition can be added. Health pickups at maximum
  health leave the dump object in place. The zero lower bound occupies
  its own four-byte section at `0x8029f160` so the aligned conversion
  double does not extend the pool into `OnCollision`.
- The aim controller at `+0x1ca0` and the look-at controller at `+0x1cf0`
  precede the target finder at `+0x1d30`. Look-at uses the target in
  camera space, normalizes twice and limits the fraction of remaining
  rotation per update. `Draw` caches the owning view's projection and
  selects the mounted muzzle transform using the shot-side bits.
  Shell ejection draws six random values before computing the velocity
  and orientation.

[The PPC tests](../../tests/test_player_lifecycle.py) compare original
and compiled memory, call sequences and numeric results under controlled
inputs. They include cold and warm construction, deletion modes, pickup
branches, single and multiplayer setup, both muzzle sides, shell allocation
failure and a moving look-at subject. External services are stubbed and
float traces round to six decimal places. These checks leave live rendering,
resource loading and full-game behavior unverified.
