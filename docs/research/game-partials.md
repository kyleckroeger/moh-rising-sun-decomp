# Game follow-up: player, AI, weapons, bullets, scripts and input

This batch links 38 more functions: 38,004 original code bytes, from 2,157,080 to
2,195,084 (88.084102%). The functions were already reconstructed and measured by
earlier batches. The work was finding source forms that the recorded compiler
profile turns into the original instructions. No compiler flags changed.

| Area | Functions |
| --- | --- |
| Player | `AttemptUpdate`, `AttemptUpdateFacing`, `PeekLeftRight`, `SetUsingMountedMachineGun`, `Draw`, `EjectMountedMGShell`, `OnCollision`, `LookAtTarget::UpdatePlayer` |
| AI | `GetSearchNode`, `CalculateOpenRatio`, `Respawn`, `GetDirectionVector`, `GetCapabilities`, `AddConnectedAreas`, `ComputeStatusThreatValue` |
| Weapons and bullets | `CWeapon::Init`, `UpdateMuzzleFlash`, projectile `ExecuteDraw`, thrown bullet `CommitUpdate`, explosion `TestRay` and `CheckForObstructions` |
| Scripts and triggers | `FireAllGuns`, `FireAllTurret01s`, `SetAccuracy`, `AddPlayerAmmo`, `TeleportToPlayerByNavPoint`, `RestartPlayer`, `FindAllMGPointsInBPDFile`, both proximity point tests |
| Input, files and camera | `CGcDevice::Update`, `CheckControllers`, `mapDirection`, `CalculateAzimuth`, three file repository functions, `CVolFrustum::Set` |

## Projectile source joined

[`projectile_tracer.cpp`](../../src/bullets/projectile_tracer.cpp) now holds one
contiguous run of `projectilebullet.cpp`, `0x8014d474` to `0x8014eb48`. Seven former
units are joined there because they share the constant pool at `0x802a8d90` and one
sequence of static guards. [Bullets.md](../Bullets.md#projectile-tracers) describes
the storage, including the inferred 16-byte alignment of the vertex array.

## What the instructions show

- **Flag words.** The player path flags, most player flags and the thrown bullet
  flags behave as `bool` bit-fields. With unsigned fields the compiler folds a test
  after a clear into the old word; the original keeps the masked word.
- **Squared length.** `CVector3::LengthSquared` adds into one variable. Two calls in
  the tracer share their squares but not their sums.
- **Matrix set-up.** `InitMatrix` in [`MatrixInit.h`](../../include/game/MatrixInit.h)
  stands for a constructor with a defaulted argument. The unused zero argument is
  visible in the instructions.
- **Accuracy.** Three identical switches are one inline member,
  `CAIObject::SetAccuracy`.
- **Device count.** `GetNumDevices` returns a byte.
- **Pitch recovery.** `AttemptUpdateFacing` assigns zero to the recovery a second
  time when there is no weapon. The original loads that zero in the same branch.

## Inferred

Inline helper names, `SetAccuracy`, `GetDeviceCount`, `InitMatrix` and the named
`bool` results in the trigger searches are descriptive. `CWeapon::Init` was matched
by ordering independent assignments, so another order may match as well.

## Remaining differences

- [The combat filters](frontline-gameplay.md) now link with their shared
  trigger names. The player filter constructor also links.
- `LoadWeaponParameters`, `InitProperties`, `ChooseTarget`, `CThrownObject::Init`,
  `CProjector::Attach` and `CalcMove` are closer but still differ.

## Second batch

Nineteen more functions add 19,736 bytes, to 2,308,824 (92.648248%): the object query
`GetObjInfo` (6,228 bytes), the player's `Init`, constructor, destructor and
`PlaySounds`, `CInputManager::Update`, both remaining `IsObjectInLineOfSight`
overloads, the EAGL screen constructor and fog initializer, the prompt and hint
display functions, `PlayVibrationEvent`, `Soldier_GetObjInfo`,
`SearchNonAITargetsInFieldOfView`, `GetPeekLocation`, `AIGetDistanceToTargetXY` and
`CGraph::GetValue`. The player's `BeginUpdate` rises from 91.64% to 99.92% and
`GbaThreadMain` from 79.38% to 99.11%.

- **Real classes.** The player and screen constructors use classes with bases and
  members in place of storage and helper calls. The members of `ISceneNode` appear only
  under the `SCENE_NODE_MEMBERS` macro, so other units are unaffected.
- **Joined source.** [`display_prompts.cpp`](../../src/script/display_prompts.cpp) holds
  four neighboring functions that share one constant pool.
- **Named flag.** The three prompt functions name `g_bCoopMultiplayer` through a
  reference before the text is placed. The original forms its address that early, but
  how the source did so is unknown.
- **Initial null.** `Soldier_GetObjInfo` starts its node at null and always replaces it.
  The original keeps that zero in the node's register, and Frontline's sibling function
  has the same line.
- **Order found by search.** Some runs of independent assignments in the player's
  constructor and `Init` were ordered by trying permutations. Other orders may match.
- **Filter constructor.** An early draft computed an unused aligned address.
  The [shared helper](../../include/game/AIFilterStorage.h) now supplies the
  actual placement address to the soldier and tank constructors and selects
  separate storage for the player. All three compile exactly.

## Checks

Every linked unit is compared byte for byte and the complete image is identical.
The isolated PowerPC tests run the linked builds of these functions with stubbed
services. No gameplay test was made.
