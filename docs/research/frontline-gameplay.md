# Collision, weapon parameters and AI filters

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

The three exact functions cover 2,196 original code bytes. The seven partial
functions span 4,740 original bytes. Percentages below are objdiff
similarities, with linking tracked separately under [Progress](../Progress.md).

| Method | Address | Original bytes | Native bytes | Result |
| --- | --- | ---: | ---: | --- |
| `CStaticObject::AttemptCollisionDamage` | `800aa5d8` | 736 | 736 | Exact |
| `CBulletFactory::LoadBulletParameters` | `80150318` | 664 | 664 | Exact |
| `CCDBObject::Init` | `80073064` | 796 | 796 | Exact |
| `CPlayerObject::OnCollision` | `800b299c` | 996 | 996 | Partial, 99.70% |
| `CThrownObject::Init` | `800cedf0` | 760 | 772 | Partial, 94.18% |
| `CAIFilterSoldierObject::SetOneTimeVars` | `800d8f90` | 592 | 596 | Partial, 94.53% |
| `CAIFilterSoldierObject::UpdateManualUpdateVars` | `800d91e0` | 132 | 128 | Partial, 92.12% |
| `CAIFilterTankObject::SetOneTimeVars` | `800d9350` | 632 | 616 | Partial, 89.54% |
| `CAnimatedVolume::TestCollision` with a line | `8013e570` | 992 | 992 | Partial, 91.29% |
| `CWeaponFactory::LoadWeaponParameters` | `8014f4bc` | 636 | 636 | Partial, 94.46% |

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
  two receivers. Register allocation and hit selection still differ.
- Player collisions use 0.642 as the main walkable slope threshold.
  The climbable test uses the raw normal, while the fallback slope test
  accounts for collision order. The highest world contact chooses the
  surface sound copied to the multiplayer body. Low ceilings can reverse
  the height rate and start crouching. One branch and float register
  choices differ. The static-object path dispatches event 193, checks
  tank target teams and suppresses damage to an invincible player in
  the ordinary path.
- Thrown objects read lifetime and a flag through definition slots 20 and
  18. The longest mesh basis vector supplies the radius. Each local and
  world sphere is installed for volume types 3 and 0. The embedded script
  object registers its observer with the scene node. The maximum selection
  and the order of the proximity stores still differ.

### Parameters and targeting

- Both factories open resource type 25. Slots 3 through 6 select easy,
  normal, hard and multiplayer. Unknown difficulty falls back to easy.
  The shared file starts with three counts. Record types 1, 2 and 3
  contain 108, 96 and 104 bytes after the type and index. Preserve the
  signed 16-bit cursor. Frontline's record sizes and endian conversion
  do not apply. The bullet loader converts the sprite suffix even on a
  skipped weapon. The weapon loader keeps the first property for a CRC.
  Hoisting of the allocation label and register choices still differ.
- Each AI filter reads six named trigger fields. The soldier keeps its
  existing script pointer, while the tank obtains it from the scene node.
  The tracking periods are 0.2, 0.66 and 0.99. The accuracy selector also
  writes the targeting word at +0xfc. The tank selects weapon 21. The
  soldier's manual update stores inverse bullet speed and uses -1 for
  a missing current weapon. Selector stores and branches still differ.
- These AI methods share the literal pool at `0x802a22c0`. The combined
  comparison includes the four already linked `ai_AIFilterTank` methods
  and their table as byte-checked context. The player filter owns the
  shared Team, ID and HitPoints strings. Neither context earns new credit.

## Further Frontline leads

The remaining larger game functions in this review have the following
dependencies. Names identify the original Rising Sun methods. The leads
below have no new comparison registrations.

| Subsystem | Findings and next checks |
| --- | --- |
| Static collision response | `CStaticObject::OnCollision` calls the verified damage helper, then uses `FastInverse`, two `GetMatrix` sites and the [quaternion conversion](frontline-mid.md) in its transform paths. The final list walk follows +44 links and conditionally triggers script event 142. Trace the indirect transform receivers and contact ordering before adapting the response. |
| Scene broad phase | `CScene::SweepAllExtents` repeats a sweep and two sorts twice. Recover the two lists and the pair comparator before porting Frontline's shorter sweep. The scene constructor initializes storage with aligned allocations and collision assignment. |
| Static mesh and factory | `CStaticMesh::Init` loads serialized shapes and EAGL models, binds TARs and tracks shapes in a map. Frontline directly relocates mesh data. `CStaticObjectFactory::Init` calls the existing motion and mesh helpers, then sorts and allocates objects. Start there. |
| World streaming | The world constructor sizes collision, RTC and visual storage separately. `ServiceDataStreamer` uses FILESYS operation status, callbacks and completion before dearchiving and attaching collision volumes. Track ownership through `CCompartment` destruction, including animation shapes and instance models. Its draw path rebinds TARs and queues render commands. |
| Effects and visibility | `CParticleSystem::UpdateBoundingBox` queries lifetime, motion, emitter state and current ticks. `CFrustum::Set` has two groups of four square roots. `CCharacterShadow::Draw` attaches a projector, updates it and tests box visibility. `CSprite::DrawPoly` uses EAGL volatile buffers, rounded coordinates, colors and STQ attributes. The latter has eleven unfinished direct callers. |
| Soldiers and animated players | The two `Init` methods share expression, blink, bounds, shadow and pose modifier setup. The soldier constructor and destructor pair mutex creation and release. `BeginUpdate` adds fading, player and joint queries. `UpdateAI` sets a matrix position and adds an observer. Resolve the indirect calls before borrowing the short Frontline bodies. |
| Player lifecycle | The constructor and destructor pair hearing volume and HUD lifetimes with weapon map storage. `Init` calls `AddPlayerWeapon`, configures infinite ammunition and can start crouched. `Draw` follows weapon flash and muzzle puff state. Frontline's HUD-heavy draw is a poor fit. |
| Weapon rendering | `CPlayerWeaponObject::UpdateWeaponTransforms` and `CreateEjectedShell` each build three rotations about the current position. Recover this shared expression first. Shell creation uses `FindJoint` and several random ranges. Soldier draw calls `DrawMuzzleFlash` after shadow and clip checks. Tank draw uses subobject and attachment transforms. `CThrownBullet::Draw` has its own rotation and position sequence. |
| Bullet effects | `CWorldObject::HandleBulletCollision` and the hearing volume handler both build a basis. The world path adds texture swaps, surface particles, decals, sound and noise. The hearing path excludes a collision pair and orthonormalizes the result. `CWeapon::FireBullet` also sets exclusion and detonation state before sound and noise dispatch. |
| Impact | `CImpact::Visit` combines fiber collision and shoot-through checks. `DamageClosestObject` adds player invincibility, HUD directions, feedback and weapon queries. Verify event record layout across the two before sharing logic. `CStaticObject::OnCollision` now has a verified damage callee. Its remaining scale and quaternion path needs the contact-space transform. |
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
