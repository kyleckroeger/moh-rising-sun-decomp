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

- `ai_filter_combat` generates the original instructions for all of its functions but
  is not linked. Its pool also serves `CAIFilterPlayerObject`'s constructor, which
  reserves one register more than the original.
- `IsObjectInLineOfSight` with three arguments and a flag matches in
  `AIObjectLineOfSight.cpp`. The other overload does not, so the file stays a
  comparison.
- `LoadWeaponParameters`, `InitProperties`, `ChooseTarget`, `CThrownObject::Init`,
  `DisplayHintText`, `DisplayPrompt`, `CProjector::Attach`, `CalcMove` and
  the player's `BeginUpdate` are closer but still differ.

## Checks

Every linked unit is compared byte for byte and the complete image is identical.
The isolated PowerPC tests run the linked builds of these functions with stubbed
services. No gameplay test was made.
