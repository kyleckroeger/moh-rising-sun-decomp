# Player frame setup

[`CPlayerObject::BeginUpdate(float)`](../../src/player/PlayerBeginUpdate.cpp)
matches all 12,736 bytes at `0x800ad7d0` through `0x800b098f` in the shared
GR8E69 executable. The `player_begin_update` unit uses the existing player
profile with ProDG 3.8.1.

Codex adapted [Frontline’s player.cpp](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/player.cpp)
by kyleckroeger and contributors. Their [licensing notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)
describe the CC0 1.0 dedication of the original reconstruction work.
The [earlier player research](frontline-player.md#follow-up-for-beginupdate)
maps offsets from the GR8E69 entry. The notes below resolve the questions
it left open. Field names and inline helper boundaries remain inferred.

## Rising Sun behavior

- The light-volume pass walks a tree from the map header at player
  `+0xe64`. Each node carries the weapon pointer at `+0x14`. This uses
  the repository's [STLport tree declarations](../../src/stlport/tree.h)
  and a scoped entry view for the map also used in `PlayerLightVolumes.cpp`.
- The ground probe extends 0.05 beyond the capsule radius. Aiming uses two
  thresholds on input 15. A value above 32 begins aiming and one above 16
  sustains it. The alternate control layouts select pitch input 130 or 132.
- Mounted yaw accounts for the change in the gun’s inherited front vector
  after the parent hierarchy updates. The branch at `+0x16bc` uses either
  the scripted trigger transform or the hierarchy. The latter reads the
  world matrix for the look-at controller, sets a quaternion, calls
  `DoBeginUpdate(dt, false)`, then reads the world matrix again before
  positioning the player. A separate base receives yaw only. Both pitch
  axes and hierarchy recoil use the matrix at player `+0xee0`.
- Fall damage truncates **after** multiplying the distance beyond four by
  five. The 6.5-unit fall fixture sends 12 through virtual event 225.
  The virtual call at `+0x2638` uses the adjustment at `+0x228` and
  function pointer at `+0x22c` in `_vt.13CPlayerObject`, which resolves
  to `Halt__13CPlayerObject`. It runs before transforming local motion to
  world velocity. The AI dispatch at `+0x3118` uses the table pointer at
  AI object `+0x72c` and calls `PreUpdate`.
- Primary and secondary releases use events 149 and 150. The look-at
  trigger measures the angle to an offset point on the trigger's front
  axis and sends event 265 with the player's script object. The tail
  suppresses hint input 113 in multiplayer, co-op and shell levels.

## Storage and verification

The unit also contains the preceding methods `SetPlayersMountedMGPositions`
and `StartPlayerCrouched`. Their 1,076 and 388 bytes were already linked
separately and remain counted once. Their 12 literal bytes
let the seven floats starting at `0x8029f03c` lead into the aligned signed
conversion constant at `0x8029f058`. Both methods verify byte for byte.
The final hierarchy recoil distance occupies a separate four-byte section at
`0x8029f0d0` to avoid widening the double-aligned pool into the following
routine. The right-hand attachment string at `0x8029edf4` is shared with
`player_set_mounted`. Both units independently emit and verify
the complete eight bytes. The four mutable oscillation values occupy
`0x802c2614` through `0x802c2623`.

The reconstruction preserves the sequence of direct and indirect call sites.
Using the same inline speed calculation for both airborne movement paths
reproduces the order of the two constant loads at `+0x1e9c` and `+0x1ea4`.
In the look-at path, passing a local reference to `InitMatrix` and reading the
front vector from its storage moves the matrix address calculation to
`+0x2e40`, before the trigger's position call. These source forms are inferred.

The last nine differing bytes were eight instructions using the wrong
registers for the ground flag and capsule endpoint. The inferred
`PlayerGroundContact` helper initializes the flag to false. Climbing skips
the probe. A collision result of 1 clears the flag and returns early
unless the player has bit 30 set at `+0xd44`. With that bit set, or for
any other result, the flag becomes true. Keeping the reset inside this
helper lets ProDG assign the flag to r17 and the endpoint address to r18.
The input manager stays in r19. This resolves all eight instructions,
including the sound argument at `+0x311c`.

[The frame fixtures](../../tests/test_player_begin_update.py) use the
pinned original and optional Unicorn to compare complete calls with
controlled inputs and dependencies. The multiplayer air case checks the speed
cap and hint suppression. Two frames change the capsule endpoint from 1.5
to 2.75 in the movement input stub. In each case the camera has already
used the earlier height plus 0.125, while the final store at player
`+0x270` reads the new height. The sound call receives the corresponding
grounded or airborne flag. Additional cases check the sound argument
for a miss with and without bit 30, a result of 2 and a skipped probe.
They also verify the pair of pass-through calls around the probe.
The tests compare the player bytes, thrown-weapon vectors, recoil state
and call traces. Float trace arguments
round to six decimal places. The tests exercise movement, damage, weapon
handling, both mounted paths, activation and the AI and sound handoff.
They do not simulate a live hierarchy, collision scene or game loop.
