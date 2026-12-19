# Player updates and mounted weapons in Rising Sun

Codex assisted with the GR8E69 analysis and native comparisons. The starting
point was [Frontline’s player.cpp](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/player.cpp)
by kyleckroeger and contributors, revision
`0c72cd69ec2edfdf286e1ebfe90cb466daaca801`. Its
[licensing notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)
describe the CC0 1.0 dedication of the original reconstruction work.
`AttemptUpdateFacing` is a separate Rising Sun routine with no direct
Frontline equivalent.

## Native results

All addresses and measurements refer to Disc 1, GR8E69 revision 0. Exact
means the complete source unit verified against its assigned original bytes.
The six comparison-only functions span 11,088 bytes. Percentages show
objdiff similarity. The [progress workflow](../Progress.md) accounts for
verified linking separately.

| Function | Start | Original bytes | Compiled bytes | Unit comparison |
| --- | --- | ---: | ---: | --- |
| `StartPlayerCrouched` | `800ad64c` | 388 | 388 | Exact |
| `AttemptUpdateFacing` | `800b09c8` | 1,216 | 1,204 | Partial, 93.61% |
| `UpdateHeight` | `800b0e88` | 476 | 476 | Partial, 99.90% |
| `AttemptUpdate` | `800b1064` | 1,956 | 1,908 | Partial, 85.68% |
| `SetUsingMountedMachineGun` | `800b4f3c` | 4,884 | 4,852 | Partial, 94.90% |
| `PeekLeftRight` | `800b6be4` | 808 | 808 | Partial, 89.05% |
| `PlaySounds` | `800b6f6c` | 1,748 | 1,748 | Partial, 80.58% |

## Findings

- The crouched start stores zero to the height at `+0x270`, resets the
  capsule line and refreshes the transformed copy. The subsequent height
  calculation clamps the proposed value to 0.5 through 1.1, clears the
  transition bit at either limit and raises the bottom of the capsule while
  peeking. The remaining difference in `UpdateHeight` is the order of two
  stack stores.
- The peek input is control 7 scaled by 1/127. Binoculars skip the entire
  path. A fresh peek needs bit 30 of the path flags, and ending a peek
  restores the position from `+0xde0`. The remaining differences include
  vector temporary placement and scheduling.
- The global `angVelX` and `angVelZ` stores identify the angular rates
  at `+0x27c` and `+0x280`. Facing updates use `LookAtTarget` at
  `+0x1cf0` and call the multiplayer `TargetFind` methods at `+0x1d30`.
  The latter lies beyond the old member view. The assembly passes
  `+0x1ca0` to `AimAdjust::UpdatePlayer` in `AttemptUpdate`, consistent
  with [CommitUpdate](../PlayerObject.md#per-frame-commit). These call
  sites establish receiver offsets. The full layout remains unknown.
- The mounted branch in `AttemptUpdate` uses the global camera and the
  fields at `+0x10b0` and `+0x10b4`. Both update methods share the
  rotation around the local camera position. The register choices,
  stack temporaries and pitch recovery branches still need work.
- Gun setup reads the two angle limits at `+0xe14` and `+0xe18`, saves
  the original collision ID and weapon properties at `+0xfa0` through
  `+0xfac`, and selects the property overrides from the trigger. A busy
  matching gun raises event 170. Releasing a turret raises event 23.
  Separate branches restore the position from the saved transform at
  `+0xf20` or from a moving hierarchy’s position minus the saved offset.
  The comparison verifies all 264 bytes of the string and float pool at
  `0x8029f264` and the shared literals at `0x8029edf4` and
  `0x8029eeb0`. Inlining and scheduling in the camera and property paths
  differ. The gun comparison uses the existing `ai_SetupMMG` profile to
  share the trigger entry header.
- The playback path defaults a missing surface to 40 and sends landing
  events 18, 18, 9 and 20 through `OpCodesSoundEvent`. Only horizontal
  speed drives the step timer. Multiplayer skips the step logic after
  landing, and co-op suppresses step sounds while retaining AI noise
  type 48. Event construction and temporary allocation still differ.

## Behavioral checks

With the pinned original, current builds and optional Unicorn installed,
run the following.

```sh
python3 -m unittest discover -s tests -p test_frontline_player.py
```

The seven tests compare the two PPC bodies over 40 cases. The fixtures
exercise both types of gun mount and release, trigger overrides, occupied
guns, camera and aim branches, capsule limits, peeking and sound dispatch.
They compare selected memory, call arguments and ordering, with trace
floats rounded to six decimal places. They stub external inputs and event
handlers. Live controller behavior, rendering and in-game audio remain
untested.

## Follow-up for BeginUpdate

`CPlayerObject::BeginUpdate` at `0x800ad7d0` spans 12,736 bytes, ending
immediately before `AttemptUpdateFacing`. The following offsets are relative
to that entry. This is a map for a future reconstruction. The current batch
does not register a comparison for this routine.

| Offset | Rising Sun behavior |
| --- | --- |
| `+0x0000` | Measure horizontal speed, get the profile turn multiplier, then walk the weapon map and update each light volume manager. |
| `+0x0114` | Ground probe with a fiber extending 0.05 beyond the capsule radius. Control 20 affects pitch. The control 10 path can call `SlowMOH_Start`. |
| `+0x02fc` | Advance FOV, check the reload state and scale zoom input 133 by 1/127. The mounted zoom limit uses `clamp(35 / zoomFov, 5, 35)`. |
| `+0x0560` | Retain the previous aim state. Control 15 uses thresholds 16 and 32. Restore the saved peek position when leaving aim. |
| `+0x07ec` | Check crouch control 11. Custom controller settings load 14 button IDs, including the entries at indices 0 and 3 that select alternate pitch controls. |
| `+0x0ab8` | Pitch uses control 9, 130 or 132. Yaw uses 8. Apply zoom and turn scaling before the lateral peek. |
| `+0x0e64` | Test the mount angle against the cosine of the yaw limit. The rejection path sends event 170. The success path updates the weapon draw delay and clears motion. |
| `+0x11b0` | Apply spin acceleration and yaw limits. Events 22 and 23 track changes in turret movement. Distinct trigger and hierarchy branches update the gun transform and player positions. |
| `+0x1c00` | Movement input and normalization precede the fall checks. The damage branch at `+0x2318` checks invincibility, uses virtual event 225 and can show hit directions 1, 3, 4 and 2 in order. |
| `+0x263c` | Transform motion, check the death sequence, then process shooting, activation messages and binocular cleanup. |
| `+0x2c9c` | Speed events precede the weapon update and camera vectors. The trigger at `+0x1090` uses the offset at `+0x1098` and angle at `+0x1094` to test for event 265. The tail calls `PlaySounds` before testing control 113 for `DisplayHint`. |

Two gaps prevent using the Frontline body directly. The transition between
the two mounted rotation paths needs a verified account of how the
hierarchy's virtual transform accessors and `DoBeginUpdate` affect the
next matrix read. Also, the player dispatch at `+0x2638` through the
vtable entry at `+0x22c` occurs immediately before motion is transformed.
Its side effects need to be established before reusing the movement
calculation. A future comparison should also check the literal pool
alignment. Seven single-precision values starting at `0x8029f03c` lead
directly into the aligned conversion double at `0x8029f058`, a relative
offset of 28 bytes.
