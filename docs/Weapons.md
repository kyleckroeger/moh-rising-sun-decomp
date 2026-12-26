# Weapons

`src/weapons/` reconstructs `CWeapon` functions from the pinned GR8E69 executable.
Claude Code assisted the analysis and verification. Medal of Honor: Frontline was
used as a semantic reference for control flow only; its layouts differ.

## Verified against GR8E69

- `CWeapon` calls `CStaticObject::BeginUpdate` and `CStaticObject::Draw` directly, and
  its constructor and destructor call the `CStaticObject` ones, so `CStaticObject` is a
  base. The table pointer at `+0x3c` is the `IGameObject` one that
  `CStaticObject` inherits. The subject and observer subobjects at `+0x374`
  and `+0x388` belong to the embedded `BSGO_Dummy` in
  [WeaponConstruction.h](../include/game/WeaponConstruction.h): its `ISubject` base and
  its `WeakPtr` to a scene node.
- Offsets in `include/game/Weapon.h`: properties `+0x300`, reserve `+0x30c`, clip
  `+0x30e`, weapon class `+0x320`, position `+0x340`, flag word `+0x350`, muzzle flash
  `+0x360`, holder `+0x370`. `+0x308` is the value `RegisterWithAI` looks up in the
  level resource table.
- `Draw` skips drawing when the holder answers `AsPlayerObject`: the player draws its
  weapons through `CPlayerWeaponObject`. Frontline's reconstruction uses a different
  slot here and inferred the name `DrawsWeapon`.
- `AddAmo` starts a reload when the weapon held nothing, caps the reserve at the
  property word `+0x12`, and for weapon class 7 keeps the reserve one below that cap.
  `Shutdown` destroys the weapon script; Frontline's is empty.
- The grenade-response `IsCatchable` helper reads the signed property halfword
  at `+0x62`. A nonzero value changes its side-projection bounds from (-0.1, 0.5)
  to (-0.3, 0.2). The header calls it `field_62`; its original meaning is unknown.
  See [grenade response queries](Bullets.md#grenade-response-queries).

## Inferred

Member names are descriptive. `SetAmmo`'s parameter meanings follow its stores.
`DoneReloading` reads the infinite-ammunition bit through a plain local, because the
extracted value is reused as the zero stored to the reserve.
`WeaponAIBehaviorRecord`, `WeaponAIEntry` and `TLTResource` in `WeaponAmmo.cpp` are
scoped views of the chain `RegisterWithAI` walks, and their names are not original.

## Lifetime and firing

The constructor and destructor are in [WeaponLifetime.cpp](../src/weapons/WeaponLifetime.cpp),
and `FireBullet` is in [WeaponFireBullet.cpp](../src/weapons/WeaponFireBullet.cpp).
The [initialization comparison](#equipping-and-rendering-the-player-weapon) covers `Init`.

## Player weapon objects and factory

`CPlayerWeaponObject` forwards ammunition calls to the `CWeapon` at `+0x2ec`. `IsSelectable`
answers whether weapon class 7 has rounds left, otherwise bit 29 of the flags at `+0x3f0`.
`GetBulletEmitterMatrix` finds the joint `jo_fire` through the skeleton returned by slot 2
of the subobject at `+0x38` and uses `g_pStaticObjectMuzzleFlashPlayer`.
`Init(int, int, CPlayerObject *)` creates the weapon through the factory and adds the object
to the scene. `BeginUpdate` follows the weapon's reserve ammunition in `+0x3f4` outside
multiplayer; while bit 30 of the flags is set it updates the animation and, unless the player
hides the weapon, the transforms, the weapon and the muzzle flash. `Draw` runs only for the
player's own view, honours the delay in `+0x3b0`, complains if the object at `+0x2d8` is null
and queues `DrawWeapon` in bin 11 with the matrix at `+0xd0` bound. Field names are descriptive.
`CWeaponFactory::DestroyWeapon` calls `Shutdown` and then `MarkForDestruction(1)`.
[`CWeaponFactory::Init`](research/frontline-review.md) verifies with the integer
return type of `CGameObjectFactory::Init`, consistent with the factory definition.
[`CPlayerWeaponObject::Shoot`](research/frontline-schedules.md) verifies with the
eight-byte conversion constant and four-byte default value placed separately.
The adjacent string stays with its original owner.

`CWeaponFactory::CreateWeapon` and `CreateWeaponByCRC` inline the object factory's allocator; its
warning text names it `CGameObjectFactory::AllocateGameObject`. The allocator walks a pool of
`objectSize + BUFSTART_PADSIZE + BUFEND_PADSIZE` strides for an entry whose id at `+0x08` is zero,
clears the storage and constructs the weapon in place with no null test. The entry's `+0x04` and
the first word of the view at weapon `+0x38` link entry and object. `CreateWeaponByCRC` falls back
to the first table entry for an unknown nonzero CRC and returns null for CRC zero. Field names are
descriptive.

`CWeaponFactory::LoadWeaponObjects` collects the distinct model names of the property records in a
local `map<string, CStaticMesh *>`, allocates one `CStaticMesh` per name and then walks the records
again: the first record with a name loads and initializes the next mesh through
`TLT_LoadFromRepository` and later records share it through the map. `CStaticMesh`'s default
constructor is inline here, so the header now defines it.

`CWeaponFactory::DeleteWeaponParameters` frees every record in the property map and clears the
map's pointers; the map itself stays.

## Player weapon animation and properties

The three `CPlayerWeaponObject::SetAnimationState` overloads match all
552 code bytes starting at `0x800c971c`. All three check the draw flag.
The two forwarding overloads disable the shared `m_partitionT11Hopper`
partition before calling `CAnimObject`. The selector overload lazily
initializes the alternate partition with `jo_Hop` and `jo_Strip1` through
`jo_Strip6`, sets up the state task and calls the choreographer with
0.25. It returns zero. The method declarations describe these calls only.

[`InitProperties`](../src/weapons/PlayerWeaponProperties.cpp) at
`0x800c9944` matches and links all 852 code bytes. The 88 bytes of
read-only data are verified separately. Reusing a typed sprite pointer
for both placement constructions reproduces the original pointer checks
and stores. The local variable and its scope are inferred.

The source reads three triples from entries 11 through 19, substitutes
one for zero components of the last triple, and defaults
entry 21 to one unless positive. Overlay and crosshair share a region
starting at `+0x400`. When both are present, the crosshair follows the
36-byte overlay. Multiplayer multiplies recoil yaw, pitch and the value
at `+0x394` by 0.75. Unidentified properties retain offset names.

`tests/test_soldier_equipment.py` checks partition reuse, both sprite
positions, missing localization, defaults and recoil scaling against
the pinned PowerPC routines with external calls stubbed. The complete
object allocation and behavior in the running game remain unverified.

## Equipping and rendering the player weapon

`CPlayerWeaponObject::UpdateWeaponTransforms` at `0x800c83d0` matches
GR8E69. The player transform and camera matrix precede the local weapon
offset. Above two players in multiplayer the offset loses 0.008 on X and
0.06 on Z. Pitch, roll and yaw preserve translation using the shared
basis helpers. The final scale acts on all four rows. The weapon gets
its firing position and direction from the player's embedded camera.

`CPlayerWeaponObject::CreateEjectedShell` at `0x800c8fa0` also matches.
It finds `jo_shell`, applies the inverse component scale and transforms
the position. Weapon `0x52df0b5f` overrides the shell-specific random
draws. Half the player's world velocity carries into the shell. A
separate output vector for that contribution preserves the original
temporary's lifetime.

These additional GR8E69 routines also match.

| Routine | Observed behavior |
| --- | --- |
| `CWeapon::Init` at `0x8014b498` | Caps reserve ammo before reloading, derives bullet class from the holder and projectile flag, loads optional script and character state resources and binds an observer at `+0x388`. |
| `CPlayerWeaponObject::UpdateMuzzleFlash` at `0x800c7f08` | Composes a randomized roll with the joint matrix, weapon scale and transform. Stores the result at `+0x300` and requests the configured particle or `muzzle_puff`. |

The scoped weapon declarations retain the existing offsets. The initial
weapon observer and player joint matrix array are views of storage used
by these routines. Their full owners and lifetimes remain unresolved.
`tests/test_scene_impacts.py` compares the original and native routines
with deterministic matrix, resource, skeleton, particle and random calls.
It checks the two split-screen cases, heading and camera vectors, ammo
limits, collision classes, flash suppression and particle selection,
missing joints, random overrides and inherited velocity.

### Player weapon draw callback

`CPlayerWeaponObject::DrawWeapon` brackets a temporary draw context with
the caller's end and begin operations. The camera copy uses the player's
FOV when positive. Two-player mode halves the second perspective tangent
during play. The callback can draw both available muzzle mesh parts before
checking weapon overlay, reload and letterbox state.

## Weapon firing

The AI-assisted [FireBullet reconstruction](../src/weapons/WeaponFireBullet.cpp)
at `0x8014c270` matches 3,084 code bytes and 56 read-only bytes. The
[CC0-1.0 Frontline source by kyleckroeger and contributors](https://github.com/kyleckroeger/moh-frontline-decomp/blob/9ce7833e4dab6dd788bb86b43216159d6b628b35/src/game/weapon_bullet.cpp)
helped identify the shot loop, spread and ammo timer. The loop reads the
signed halfword at property offset +0x10. The noise call uses the float
at +0x64. Both names in `Weapon.h` describe those accesses.

For each shot the weapon builds a spread rotation and rolls around the
original direction. Explicit single-precision absolute values reproduce
the axis selection. The player receives event 24. Thrown types 1 and 2
replace the rotation for a player, while a non-player sets Z to the
horizontal length times 0.577 or, on the multiplayer bot's high-angle
path, 1.428. Direction is normalized before the optional momentum step.
That step adds the holder velocity to the scaled direction, recomputes
speed and divides by it with no second zero check. The fixture covers a
nonzero resultant velocity. Exact cancellation remains untested.

The CRCs `0x2fbf9e01` and `0xc0460bce` take an effect-only return. Both
that path and factory failure advance the timer and skip the ammo and
sound tail. The ordinary path can override the collision ID with 30,
exclude the multiplayer body, and pass a detonation time to a thrown
bullet. A successful burst spends one round unless the global cheat
is set. The two tank-gun CRCs use the turret alias for weapon class 21.
The positional sound path reads the last bullet, so we assume a valid
holder and positive shot count for weapons that reach it.

[Isolated PowerPC tests](../tests/test_weapon_launch.py) compare player,
bot, moving holder, effect, allocation failure and tank cases. The matrix
stub uses the identity to isolate momentum and event dispatch. No scene,
particle or audio backend runs.

## Weapon lifetime

The GR8E69 `CWeapon` constructor at `0x8014b2f8` and destructor at
`0x8014b3f4` verify for 252 and 164 bytes. `WeaponConstruction.h` extends
the static object view through offset `0x3b0`. The prefix includes the
character state resource pointer at `+0x304` and a `BSGO_Dummy` at
`+0x374`. Field names and unknown spans are inferred from the accesses.

Construction clears both ammunition counters, CRC, properties, refire
timer and bit 24 of the flags word. It sets the shoot type to 1 and the
second shoot value to -1. During destruction the dummy releases its
observer and subject bases at offsets 904 and 884 before the character
state pointer releases its reference and the static object is destroyed.
[Isolated tests](../tests/test_gameplay_geometry.py) check ordering and
resource handling for null, last-reference and shared states.
