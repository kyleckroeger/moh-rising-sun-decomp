# Collision, weapon parameters and AI filters

The later [scene and collision follow-up](scene-partials.md) matches the animated volume's line
collision test.

Codex assisted with the comparison against GR8E69 Disc 1 revision 0. The
semantic reference was the [Frontline reconstruction by kyleckroeger and
contributors](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game)
at `0c72cd69ec2edfdf286e1ebfe90cb466daaca801`. Its [licensing
notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)
describe the CC0 1.0 dedication for original reconstruction work.
The relevant files under `src/game` are `cdbobject.cpp`, `animated_volume.cpp`,
`player.cpp`, `static_obj.cpp`, `thrown_obj.cpp`, `bulletfactory.cpp`,
`weaponfactory.cpp` and `AIFilter.cpp`.

## Verified scope

All ten functions now match and link, covering 6,936 original code bytes.
See [Progress](../Progress.md) for the verification process.

| Method | Address | Original bytes | Native bytes | Result |
| --- | --- | ---: | ---: | --- |
| `CStaticObject::AttemptCollisionDamage` | `800aa5d8` | 736 | 736 | Exact |
| `CBulletFactory::LoadBulletParameters` | `80150318` | 664 | 664 | Exact |
| `CCDBObject::Init` | `80073064` | 796 | 796 | Exact |
| `CPlayerObject::OnCollision` | `800b299c` | 996 | 996 | Exact |
| `CThrownObject::Init` | `800cedf0` | 760 | 760 | Exact |
| `CAIFilterSoldierObject::SetOneTimeVars` | `800d8f90` | 592 | 592 | Exact |
| `CAIFilterSoldierObject::UpdateManualUpdateVars` | `800d91e0` | 132 | 132 | Exact |
| `CAIFilterTankObject::SetOneTimeVars` | `800d9350` | 632 | 632 | Exact |
| `CAnimatedVolume::TestCollision` with a line | `8013e570` | 992 | 992 | Exact |
| `CWeaponFactory::LoadWeaponParameters` | `8014f4bc` | 636 | 636 | Exact |

### Collision and movement

- The collision database accepts a null pointer. With no leaves it clears
  the two extents. For populated files the group count at +20 and leaf
  count at +24 drive variable-sized record walks. The signed group mark is
  the triangle count during relocation. The 60-byte box at +56 carries
  full lengths, halved before projection. The [matching initializer](cdb-setup.md)
  halves each dimension directly in the projection expressions.
- The animated line query reserves 64 capsule tests. Frontline's version
  uses 24 boxes. Rising Sun transforms the capsules lazily using the owner
  at +48. The 76-byte character entries hold signed priority and feature
  at +60 and +64 within each entry. Equal priorities compare the absolute
  candidate depth to the signed best depth. The original initializes the
  feature but leaves the contact's subvolume word untouched. After the
  sphere passes, an empty result can dispatch `LineAlmostCollided` through
  the owner. Its table entry at +788 and `AsBullet` at +452 identify the
  two receivers.
- Player collisions use 0.642 as the main walkable slope threshold.
  The climbable test uses the raw normal, while the fallback slope test
  accounts for collision order. The highest world contact chooses the
  surface sound copied to the multiplayer body. Low ceilings can reverse
  the height rate and start crouching. The static-object path dispatches event 193, checks
  tank target teams and suppresses damage to an invincible player in
  the ordinary path.
- Thrown objects read lifetime and a flag through definition slots 20 and
  18. The longest mesh basis vector supplies the radius. Each local and
  world sphere is installed for volume types 3 and 0. The embedded script
  object registers its observer with the scene node. Computing the three
  lengths before choosing the radius reproduces the original register use.

### Parameters and targeting

- Both factories open resource type 25. Slots 3 through 6 select easy,
  normal, hard and multiplayer. Unknown difficulty falls back to easy.
  The shared file starts with three counts. Record types 1, 2 and 3
  contain 108, 96 and 104 bytes after the type and index. Preserve the
  signed 16-bit cursor. Frontline's record sizes and endian conversion
  do not apply. The bullet loader converts the sprite suffix even on a
  skipped weapon. The weapon loader keeps the first property for a CRC.
  Reading the CRC through the record view matches the map lookup order.
  All three record strides, including the type and index, are multiples
  of four. The file base is assumed to have word alignment.
- Each AI filter reads six named trigger fields. The soldier keeps its
  existing script pointer, while the tank obtains it from the scene node.
  The tracking periods are 0.2, 0.66 and 0.99. The accuracy selector also
  writes the targeting word at +0xfc. The tank selects weapon 21. The
  soldier's manual update stores inverse bullet speed and uses -1 for
  a missing current weapon. The three methods add 1,356 linked bytes.
- [AIFilterCombat.cpp](../../src/ai/AIFilterCombat.cpp) includes the four
  previously linked tank methods and retains their complete class table.
  The 192-byte pool from `0x802a22c0` ends just before the player constructor's
  label at `0x802a2380`. Separate read-only sections preserve each of the
  three strings shared with the player filter, including their alignment.
  Both fragments produce and verify the same Team, ID and HitPoints bytes.
  Only the player fragment supplies those 24 bytes to the image.
  The separate scale at `0x802a2304` keeps the following double aligned.
  These section boundaries are reconstruction choices.

## Further Frontline leads

The remaining larger game functions in this review have the following
dependencies. Names identify the original Rising Sun methods. The leads
below have no new comparison registrations.

| Subsystem | Findings and next checks |
| --- | --- |
| Static collision response | [`CStaticObject::OnCollision`](../SceneObjects.md#scene-motion-and-impact-response) matches, including the two transforms, rollback and contact-dependent event 142. |
| Scene broad phase | `CScene::SweepAllExtents` repeats a sweep and two sorts twice. Recover the two lists and the pair comparator before porting Frontline's shorter sweep. The scene constructor initializes storage with aligned allocations and collision assignment. |
| Static mesh and factory | `CStaticMesh::Init` loads serialized shapes and EAGL models, binds TARs and tracks shapes in a map. Frontline directly relocates mesh data. `CStaticObjectFactory::Init` calls the existing motion and mesh helpers, then sorts and allocates objects. [The matching factory unit](../SceneObjects.md#scene-motion-and-impact-response) covers all five resource scans. |
| World streaming | The world constructor sizes collision, RTC and visual storage separately. `ServiceDataStreamer` uses FILESYS operation status, callbacks and completion before dearchiving and attaching collision volumes. Track ownership through `CCompartment` destruction, including animation shapes and instance models. Its draw path rebinds TARs and queues render commands. |
| Effects and visibility | `CParticleSystem::UpdateBoundingBox` queries lifetime, motion, emitter state and current ticks. `CFrustum::Set` has two groups of four square roots. `CCharacterShadow::Draw` attaches a projector, updates it and tests box visibility. `CSprite::DrawPoly` uses EAGL volatile buffers, rounded coordinates, colors and STQ attributes. The latter has eleven unfinished direct callers. |
| Soldiers and animated players | The two `Init` methods share expression, blink, bounds, shadow and pose modifier setup. The soldier constructor and destructor pair mutex creation and release. `BeginUpdate` adds fading, player and joint queries. `UpdateAI` sets a matrix position and adds an observer. Resolve the indirect calls before borrowing the short Frontline bodies. |
| Player lifecycle | The constructor and destructor pair hearing volume and HUD lifetimes with weapon map storage. `Init` calls `AddPlayerWeapon`, configures infinite ammunition and can start crouched. `Draw` follows weapon flash and muzzle puff state. Frontline's HUD-heavy draw is a poor fit. |
| Weapon rendering | `CPlayerWeaponObject::UpdateWeaponTransforms` and `CreateEjectedShell` each build three rotations about the current position. The [player weapon units](../Weapons.md#equipping-and-rendering-the-player-weapon) and soldier muzzle flash share the basis rotation helpers. Shell creation uses `FindJoint` and several random ranges. Soldier draw calls `DrawMuzzleFlash` after shadow and clip checks. Tank draw uses subobject and attachment transforms. `CThrownBullet::Draw` has its own rotation and position sequence. |
| Bullet effects | `CWorldObject::HandleBulletCollision` and the hearing volume handler both match and share the reflected-direction math. The world path adds texture swaps, surface particles, decals, sound and noise. The hearing path excludes a collision pair and orthonormalizes the result. `CWeapon::FireBullet` also sets exclusion and detonation state before sound and noise dispatch. |
| Impact | [Both impact methods](../Bullets.md#melee-impact-selection-and-damage) match. Selection uses fiber collision and shoot-through checks. The damage method writes a 32-byte event record and chooses its sound using the attacker’s weapon. |
| Input | `CDeviceManager::Update` snapshots four port states, tracks the last good port, resets actuators and updates PAD using VSync timing. `CInputManager::Update` then has device readiness, event tables and turn-rate scaling to recover. |
| Startup and restart | `mallocinit` sets up VM, OS, DVD, VI, PAD and memory pools. `main` initializes loading screens and Lua. `LoadLevelSettings` ties save points to compartment selection and EAGL fog settings. `Gameloop_Restart` restores save data, reacquires compartments and restarts bots and multiplayer. Trace service ownership before porting Frontline's startup order. |

## Local checks

With the original, the current builds and optional Unicorn, run

```sh
python3 -m unittest discover -s tests -p test_frontline_gameplay.py
```

Six tests compare the eight partial functions in 38 cases. They check
selected memory and call traces, with external services stubbed and float
traces rounded to six places. The fixtures cover synthetic records, capsule
hit ordering, slope and ceiling responses, thrown object bounds and AI
configuration. They do not exercise a running level, hardware or asset
lifetime management.
