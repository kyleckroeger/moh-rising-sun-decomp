# Player lifetime, pickups and aiming

This AI-assisted work follows the GR8E69 Disc 1 revision 0 symbols and data
references for `player.cpp`, file record 835. The earlier
[Frontline player research](frontline-player.md) credits kyleckroeger and
contributors for their [CC0 reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/player.cpp).
It helped identify the shape of initialization, the collision volumes and
weapon setup. Rising Sun's tables, property indices, control flow, constants
and object offsets come from the GameCube target.

## Native measurements

The table records the initial measurements. The player constructor now
shares [the camera initializer](../Camera.md#embedded-camera-initialization)
with the EAGL screen comparison. It compiles to 1,924 bytes with 1,643
differing bytes and remains outside the linked image.

The five exact functions below contribute 1,788 linked code bytes.
[Target detection](player-detect-targets.md) contributes another 2,296.
The six partials use `DECOMP_COMPARE` with their complete native data.
The large [frame update](player-begin-update.md) is measured separately.

| Function | GR8E69 address | Target bytes | Compiled bytes | Result |
| --- | --- | ---: | ---: | --- |
| TurnRateToTurnRateMultiplier | 800aacbc | 64 | 64 | Exact |
| CPlayerObject constructor | 800aacfc | 1,996 | 1,916 | 56.88% |
| Init | 800ab6d8 | 2,080 | 2,064 | 89.08% |
| CPlayerObject destructor | 800aca50 | 592 | 572 | 93.49% |
| Draw | 800acca0 | 1,264 | 1,268 | 83.85% |
| PlaySoundAlias | 800b240c | 324 | 324 | Exact |
| HitPickup | 800b2550 | 1,100 | 1,100 | Exact |
| EjectMountedMGShell | 800b7674 | 1,080 | 1,080 | 87.36% |
| LookAtTarget::UpdatePlayer | 800b8688 | 1,524 | 1,500 | 91.04% |
| File initializer | 800ba090 | 256 | 256 | Exact |
| Startup entry for MP_SPEED_SCALE | 800ba240 | 44 | 44 | Exact |

## Evidence and limits

- The startup entry calls the local initializer with priority 65535. The
  initializer writes all four components of the camera offsets and derives
  the movement and sound thresholds from `PHYS_RUNSPEED`. The turn response
  changes slope at 0.5. The compiler preserves the two scaling steps.
- [PlayerLifetime.h](../../include/game/PlayerLifetime.h) models the
  three collision lists, the STLport weapon map and the eight target
  records. The constructor and destructor take existing storage. Their
  linkage labels identify the original entry points, tables and subobject
  operations. The destructor passes the observed modes. The flash sprite is
  deleted, while the shared crosshair is destroyed in place. The largest
  code differences are constructor temporaries, inline base initialization,
  empty construction loops and the order of stores. Member ownership
  outside the tested paths and the complete class layout remain uncertain.
- `Init` reads resource types 33, 25 and 27. It creates three mounted
  weapons, applies explosion settings, and can start the player crouched.
  The HUD owner at player `+0x1c50` is the pointer at HUD `+0x840`.
  The muzzle string at `0x8029eeb0` is the same complete literal emitted
  by `compare_player_set_mounted`. Flag updates, register allocation and
  the setup of constructor arguments differ in the comparison.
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
  and orientation. Matrix temporaries, register choices and branches
  still differ in these three comparisons.

[The PPC tests](../../tests/test_player_lifecycle.py) compare original
and compiled memory, call sequences and numeric results under controlled
inputs. They include cold and warm construction, deletion modes, pickup
branches, single and multiplayer setup, both muzzle sides, shell allocation
failure and a moving look-at subject. External services are stubbed and
float traces round to six decimal places. These checks leave live rendering,
resource loading and full-game behavior unverified.
