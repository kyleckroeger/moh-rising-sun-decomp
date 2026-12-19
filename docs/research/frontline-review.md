# Frontline v1.0 candidate review

The [Frontline reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801)
by kyleckroeger and contributors helped us identify existing game and library
code in the US GameCube release of Rising Sun. Thank you for sharing this work.
See [licensing and upstream notices](../Licensing.md). Codex and parallel
agents reviewed the GR8E69 Disc 1 revision 0 symbols, call sites, layouts and
compiled results against the [starting revision](https://github.com/lifewillbeokay/moh-rising-sun/tree/9f69dc5a7175c62733ef0d4e3642607a2c1bef20).

## What the review covered

The 365 distinct target functions span 218,588 original code bytes. The
starting list contained 314 unregistered functions and 51 existing partials.
It includes three player leads identified outside the signature scan.
The table groups targets by their starting queue. Each target appears once.
“Linked” includes promotions. “Partial” includes both new and retained
comparisons. “Deferred” means we have left the target unregistered.

| Starting group | Reviewed | Linked | Partial | Deferred |
| --- | ---: | ---: | ---: | ---: |
| [Initial samples](frontline-batch.md) | 17 | 17 | 0 | 0 |
| [EA audio and runtime](frontline-batch.md) | 31 | 23 | 8 | 0 |
| [Near matches](frontline-batch.md) | 17 | 3 | 14 | 0 |
| [Player](frontline-player.md) | 8 | 1 | 6 | 1 |
| [Script helpers](frontline-scripts.md) | 13 | 11 | 1 | 1 |
| [Larger gameplay functions](frontline-gameplay.md) | 49 | 2 | 7 | 40 |
| [HUD, VM, scene objects](frontline-mid.md) and [schedule update](frontline-schedules.md) | 42 | 12 | 10 | 20 |
| [Other game helpers](frontline-schedules.md), including the [soldier filter](frontline-gameplay.md) | 55 | 33 | 3 | 19 |
| [SDK and runtime libraries](frontline-library.md) | 99 | 36 | 3 | 60 |
| [Other existing comparisons](frontline-retune.md) | 34 | 4 | 30 | 0 |
| **Total** | **365** | **142** | **82** | **141** |

The 142 linked targets comprise 135 new functions and seven promotions.
They contribute 38,796 executable bytes. Seven additional functions in the
[same schedule interval](frontline-schedules.md) add 460 bytes outside
the list. The combined gain is **149 functions and 39,256 linked bytes**.

Of the 82 partials, 38 are new comparisons covering 27,028 target bytes.
Six existing comparisons improved. These are packet playback, box/box
contact, triangle/sphere contact and the three camera rotations. The other
38 retain their earlier implementations. See the [current progress
snapshot](../../progress/GR8E69.snapshot.json) for measurements. Similarity
and verified linked bytes follow the separate [progress rules](../Progress.md).

## Screen, controller and weapon factory

- The private symbols under `Screen.cpp` identify the previous screen,
  wait frame and swap flag. [Flip and Wait](../../src/game/screen_swap.cpp)
  request a swap and wait while its value is exactly one. The wait path
  reads the frame counter twice. It converts the unsigned difference from
  the first read to float for the fader and saves the second read as the
  next baseline. The [destructor](../../src/game/screen_dtor.cpp) restores
  the previous screen when releasing the active screen. Otherwise it
  clears a matching previous pointer.
- The [device manager constructor](../../src/game/device_init.cpp) initializes
  four 2,284-byte records, clearing the final four fields and setting each
  port to −1. The two four-entry state arrays and the last good port are
  file-local to `devicemgr.cpp`. The field types follow the loads and stores.
  Their full meanings are unknown.
- [Weapon factory initialization](../../src/weapons/WeaponFactoryInit.cpp)
  loads parameters, GUI sprites and objects in that order. The pool call uses
  size 976, capacity 150 and threshold 0. The original
  [factory implementation](../../src/scene/GameObjectFactory.cpp) returns
  an integer. Using that signature reproduces the argument scheduling even
  though the caller discards the result. The factory sets its initialized
  flag before allocating the NPC and player muzzle flashes.
- The [camera destructor](../../src/camera/camera_dtor.cpp) conditionally
  destroys the script at +0x2b0 and clears the field before destroying its
  ten frustum planes. This extends the supported [camera view](../Camera.md)
  by one word.

## Destructor evidence

The native SN compilation distinguishes a standalone body from an implicit
destructor emitted alongside its virtual table. These fragments use the
existing ProDG 3.8.1 profiles. Their source boundaries are project choices.

- `MechanicCollisionChecker` destroys the fiber at +16 before restoring the
  visitor table. The checker and the three existing line checks now share
  one declaration. Its four-byte stop flag and constructor parameter use
  the same Boolean type. The compiler emits a separate unused constructor
  with no corresponding symbol in the original. The normal unused-code
  stripping rule excludes it. The destructor and table verify together.
- `CInstancedAnimLight` delegates directly to `CPropertyAnimLight`.
  An explicit destructor emitted an extra table store. The implicit
  definition reproduces all 32 code bytes and the 728-byte table.
- `CCollisionVolume`, `CHearingVolume` and `CAnimLightManager` inline
  the scene-node teardown before calling the observer destructor.
  The hearing volume also restores the two sphere base tables.
  `CImpact` restores the volume and visitor bases. The particle system
  calls the interface destructor before its conditional class delete.
- The card releases both text databases in load order and restores its
  resource base. The [destructible interface](../Observers.md) keeps its
  inline body for existing callers while providing the standalone copy.

## Remaining leads

The largest remaining opportunities are in the [player update](frontline-player.md),
[factory, collision and level code](frontline-gameplay.md) and [script and
scene handlers](frontline-mid.md). The script grenade handler still needs
the preceding local statics to account for its compiler-generated guard.
The [library review](frontline-library.md) separates low-level assembly,
paired-single transfers and two unresolved storage cases.

The other 19 small game leads have the following dependencies.

| Targets | Evidence to resolve next |
| --- | --- |
| `CStaticObject`, `CHierObject`, `CWeapon` and `CThrownObject` destructors | Recover the secondary table at +60 and the exact base teardown. The static object destroys two spline traversals, an observer and a light manager. The hierarchy also frees storage and releases a CSG volume. |
| `CBullet`, `CThrownBullet` and `CProjectileBullet` destructors | Resolve the base at +60 before modeling the two 80-byte fibers and observer ownership. The thrown path also calls the light volume manager and subject destructors. |
| `CAttachableObject` and `CTankObject` constructors and destructors | The attachable object constructs its static base and runs two matrix initialization paths. The tank uses a hierarchy base, a doodad at +2880 and two additional table stores. Confirm the multiple base layout before sharing the allocation views. |
| `CAnimatedPlayer` constructor and destructor, `CPlayerWeaponObject` destructor | The primary table and the tables at +56 and +64 must all agree. Weapon teardown frees the aim overlay and crosshair before entering the animation base. |
| AI tank and AI player constructors and destructors | Both constructors enter `CAIObject` with a script object and install a table at +1836. Resolve the filter pointer and distinct class-delete paths before extending the current interface views. |
| `CCompartment::DrawShadows` | The target has a 12-byte empty frame. The ordinary empty body emits four bytes. No evidence identifies a missing local variable. |

For the older collision comparisons, the [box contact follow-up](collision-batch.md)
retains the explicit 15-axis dispatch. The triangle/capsule experiment
reduced similarity, so the previous source remains. The callers of
`BoxSegmentSqrDistance` and the separate box/triangle and triangle/box
paths still need independent contact ordering. Equivalent call counts
alone cannot establish those choices.

The [helper tests](../../tests/test_frontline_helpers.py) compare frame
wraparound, two counter reads, slot boundaries, weapon allocation order
and camera cleanup against the original PowerPC code. The other linked
notes describe their own isolated cases. These checks use synthetic data
and controlled callbacks. Gameplay, real retrace timing and physical devices
remain untested.
