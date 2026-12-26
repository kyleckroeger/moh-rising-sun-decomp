# Static, attachable and jaw scene objects

These classes are scoped views over the original objects: `include/game/SceneObjects.h`
declares only the members and methods the reconstructed code reaches. Bases, table
layouts and complete allocations stay unestablished. Frontline (CodeWarrior) supplies
control flow and meanings; every offset below comes from the Rising Sun disassembly, and
member names are descriptive unless a symbol names them. See
[SceneNode.md](SceneNode.md) for the node tables and [Targeting.md](Targeting.md) for AI.

## Provenance of the fragments

| Source | Original file evidence | Functions |
|---|---|---|
| `src/scene/StaticObjectAccess.cpp`, `StaticObjectMotionFlags.cpp`, `StaticObject*.cpp` | `static_obj.cpp` in the code map | see each manifest |
| `src/scene/attachobject.cpp` | `attachobject.cpp` in the code map | the whole file |
| `src/ai/AIObject*.cpp` | `AIObject.cpp` in the code map | location, behavior, status and global-list helpers |
| `src/scene/jaw_controller_ctor.cpp`, `jaw_controller_motiontype.cpp`, `jaw_controller_update.cpp` | **none** | constructor, `SetMotionType` and [`Update`](research/animation-render-tails.md#jaw-motion) |

The jaw controller sits in a code-map group with no file name (`.text @ 800d3588`). The
`jaw_controller_*` file names are borrowed from Frontline's reconstruction, so they are
not evidence of a Rising Sun source file, and those manifests record no `original_file`.
`CJawController`, its methods and `EJawType` are named by the mangled symbols; member
names are descriptive.

## AI object helpers (commit 8ea27c6)

`GetLocation` (both overloads) and the two `GetDistance*Real` functions, the behavior
selection group from `ChooseBehavior` to `GetBehaviorCapability`, the previous and next
behavior accessors, the `As*` casts through `SetAIStatusVar`, and the global-list add and
remove all match. `CBehavior` itself is described in [Behaviors.md](Behaviors.md). `CAIObject` holds the previous, next and current
behaviors at `+0x370`, `+0x378` and `+0x37c`.

The AI object constructors and destructors are deliberately absent. Matching them would
need `CAIObject` modelled as a real base with its table pointer at `+0x72c`, and the
symbols do not establish that layout.

## Static object fields

Offsets are verified by the matching functions: motion fields from `+0x234` to `+0x290`,
the sort-list nodes at `+0x20`, four bounding-volume slots from `+0x130`, the flags word
at `+0x218` and the fade manager at `+0x2dc`. The slots hold the
local volumes for type 3 and for every other type, then the two world volumes in the same order.

[StaticObject.h](../include/game/StaticObject.h) declares `CStaticObject` with its bases, its
virtual functions in table order and typed members. `CAttachableObject`, `CHierObject`,
`CHierAnimObject`, `CTankObject` and `CThrownObject` derive from it in headers of their own, and
[SceneObjects.h](../include/game/SceneObjects.h) includes them. Call the functions through the
object; name the class (`CStaticObject::Draw(context)`) only where the original calls it directly.

The `.rodata` of `static_obj.cpp` is not continuous across the matched functions. After
`SerializeSaveData`'s literal, eleven words of 1.0 and 0.0 precede the literal of
`GetWorldLinearVelocity`, and no function in `.text` references them. They look like the
pool of a linker-stripped function, which is an inference. The units split there
rather than reconstruct a dead function.

## Animated and hierarchy objects

[AnimObject.h](../include/game/AnimObject.h) and [SoldierObject.h](../include/game/SoldierObject.h)
declare `CAnimObject` and its derived `CSoldierObject` with their bases, virtual functions in table
order and typed members. The animation members (choreographer, skeleton, mesh, aim modifiers) have
their real types in whole files that read `<map>` first. Fragments, and whole files whose string pool
shows no container header, see bytes of the same size. `CHierObject` derives from
`CAttachableObject`. Its members begin at `+0x980`; each entry of its bullet-damage table is
12 bytes. `CHierAnimObject` holds its animated object at `+0xb40`, and that object has a
second table pointer at `+0x38` whose `+0x10` slot returns the skeleton; the attach point
is named `JO_gun` in the data. `CTankObject` stores its AI doodad bytes at `+0xb40`, the AI
object at `+0xb4c`, slot mappings at `+0xb58` and three weapons at `+0xb78`. In
`objcreate.cpp` the box, sphere and animated volume allocators use the file's local pools;
each `BSGO_*` class places script data at `+0x14` and its node after it.

A soldier's eight 112-byte attach slots start at `+0xba0`. `CWorldObject` returns one embedded volume at `+0xd0` for every type.

The scene-object casts in these units pass a pointer unadjusted. That follows the scoped
views and does not assert the original class layouts or inheritance order.

## Object creation

`CreateDumpObject` builds a stack `BSGO_Dummy` (`BSGO_Basic` plus a `WeakPtr<ISceneNode, 8>` and four
proximity words) so `ForceUpdateProximityTriggerStatus` can see the new object. `BSGO_Soldier`'s scene
node is a `WeakPtr<CSoldierObject, 8>` (the table symbol is in the image), and `CreateGerman` assigns it. `BSGO_Basic`'s destructor
is implicit: the weak copy has no table store and callers reduce it to `ISubject`'s.

The shared string at `0x802a705c` is `HitPoints`. `Team` starts at `0x802a7014`.
`CreateGerman` and `CreateBasicAnimatedMech` still share a unit. Splitting
their word-aligned strings into named sections lets the other fragments use
the same literals and preserves eight-byte alignment for the double literals.

`CSoldierObject`'s attach slots compile as `(this + i * 112) + offset`, which the compiler only does when the
element's alignment differs from the access mode's, so the element is declared above word alignment. That
alignment is inferred: the real type's other members are unknown.

`objcreate.cpp` keeps its pools and queues in file statics, declared in `ObjCreate.h`. The dump
container holds a fixed array of 56-byte `DumpObject` entries linked oldest first. Its capacity comes
from a level resource, with 25 as the fallback, and `DeleteOldest` skips entries marked to keep.
`CreateObject`'s types are 1 mechanic, 2 environment-modifier mechanic, 3 enemy, 4 powerup, 7 to 9
particle systems, 10 projector and 11 animated mechanic. A delayed destruction runs once its entry is
more than one frame old. A queued German counts towards the non-visible soldier cull once it has
waited more than six frames. `CreateEnemy` compares the child script with `BOT3` to choose a bot.
`ShutdownObjectCreators` rebuilds the container in place, and the original tests the address first.
The soldier, animation, destructible and tank bindings have 24-byte weak
references to their scene nodes. `BSGO_Player` instead keeps its node at
`+0x38` inside a binding embedded in the player. Its `Destroy` cleans up the
player, destroys the script object and clears both pointers in place.
`DestroySingleQueueElement` sends message 264 before calling `Destroy`.
`DeleteSpecialThrownObject` calls `CleanUp` at table offset 840, one slot before the attachable table's,
because a thrown object's table has no `FindAttachNode`.

### Spawn queue and script bindings

These AI-assisted `objcreate.cpp` reconstructions use the existing ProDG
3.8.1 profile. The addresses and sizes below identify complete functions.

| Function | Address | Bytes | Observed behavior |
| --- | --- | ---: | --- |
| `QueueCreateGerman` | `0x80127d28` | 228 | Writes one of 15 queue entries and wraps the tail. If it reaches the head, the routine undoes that entry and decrements the spawned count. The per-frame queue count still increases. |
| `CreateCollisionVolume` | `0x80128894` | 1,852 | Builds a sphere for proximity type 0 or a box for type 2. Other types pass a null volume to `Init`. The box uses the negative of `Proximity3` for depth. |
| `CreateSpecialThrownObject` | `0x80128fd0` | 520 | Returns null on allocation failure. A successful object enters the scene with collision ID 18 even when no script is present. |
| `CreateRootHierObject` | `0x80129270` | 2,092 | Creates both bounding boxes, binds the root to itself and initializes three weapons and AI when the root is a tank. |
| `CreateDestructable` | `0x8012a278` | 2,428 | Caches three canister CRCs and excludes those models before allocation. Missing hit points default to 1. Script event 41 uses a true final flag. |
| `CreatePlayer` | `0x8012ac14` | 436 | Uses the embedded binding at player `+0x10e0`. Single-player health comes from the trigger. Multiplayer health comes from the slot selected by the player's virtual index. |

The constructor table stores identify `WeakPtr<ISceneNode, 8>` at
`BSGO_Destructable + 0x20` and `WeakPtr<CHierObject, 8>` at
`BSGO_Tank + 0xe4`. The existing accessors and destruction routines
still match with those views. `GetScriptData` returns the address at
`+0x14` in each binding. Each creator clears four proximity words when
the target does so. The collision-volume path leaves them untouched.
The player and tank interfaces used by the callers are scoped table
views. The return pointer in the root caller is read at word two for
its script. Field names, original helper boundaries and the meanings
of the other script words remain uncertain.

The project checks all copies of three shared pools, then emits each
owner's bytes once. `scene_ObjCreateGerman` owns the 12-byte `HitPoints`
pool and the 36-byte weapon-slot pool at `0x802a701c`. The collision
volume unit owns the two mechanic diagnostics at `0x802a722c` (180
bytes), also used by the destructible creator. The pointer casts at
call sites keep the compiler from copying these strings into the
fragment's default literal pool. The static CRCs and their guards
occupy 24 bytes at `0x8032cdb4`. No data contributes code credit.

`tests/test_object_creation.py` compares the original and compiled
functions in isolated PowerPC runs. Cases cover queue rollover and
overflow, missing child scripts, shape selection, tank and ordinary
roots, cached exclusions, allocation failure and both health sources.
Script, factory, geometry and scene services are stubbed. These tests
do not establish in-game behavior.

`CStaticObject::SetMovementPath` keeps its path and look traversals at `+0xd0` and `+0xa0`. In
`MakeNoise`, the object skipped by the loop is read from a stack structure that is never written in this
build, so the comparison reads uninitialized memory.

`CStaticObject::AttemptPathMotionUpdate` steers toward `pathDest` at `+0x220` using the yaw and pitch
rates at `+0x11c` and `+0x120`, limited by `+0x124` and changed by `+0x128` per update. The rotation about
the x axis is an inline with its own axis local: the axis sits directly below the inline's matrix and the
position copies in the frame.

A motion key frame is 32 bytes: a position vector, then a rotation quaternion at `+0x10`. While keys advance,
`CHierObject::BeginAnimMotionUpdate` measures the distance to the next key once per key and stores it times
60 over the key length at `+0x288`, remembering the key at `+0x28c`.

`CStaticObject::UpdatePathMotionDestAndSpeed` runs the path states: 2 and 3 steer along the traversal, 4
brakes to the final point and raises script event 53 on arrival. State 3 keeps the object level with
`pathFollowTarget`, adjusting the wanted speed by the signed gap; mission 4 stage 2 lets it reverse. States 5
and 6 stop the object, and a stopped state 6 becomes state 1.

Bullet hits on static and animated objects raise script event 40 with a 32-byte record: source, damage,
direction (0 to 3, from the bullet's facing against the object's forward and right vectors), bullet type and
the contact's feature. Animated objects also scale damage by location: four times for features 0 and 1, half
for 3 to 8 and 13 to 20. Static objects add the hit position relative to the object at `+0x18` and `+0x1c`.

## `CAnimObject` drawing and initial state

`CAnimObject::Draw` refuses an object whose animation has not been updated, then queues the
mesh's first pass in bin 5 and, if the mesh word at `+0x30` is zero, a second pass in bin 9 sorted
by the object's squared view depth clamped to 1,000,000. The depth comes from `ClipSphere`,
whose own visibility result `Draw` ignores. `+0x140` is a `WeakPtr<ISceneNode, 8>`, identified by
the table the constructor stores and by the link and subject that `Init` clears, and `+0x2d0` is
the `AO_OpcodeHandler` that `Init` hands to the choreographer.

`+0x2c4` is a `CAnimObject::StateDone`, the task `SetAnimationState` passes to the choreographer:
a table, an event and the owner, whose `Execute` sets the word at `+0x2dc` and triggers the event
on the owner's script when it is not negative. `SetMoveTarget` chooses the locomotion type from the
angle between the move direction and, with a valid AI target, the direction to that target, or
otherwise the object's yaw.

`AO_OpcodeHandler::Execute` switches on the opcode's id at `+2`, with a 32-bit parameter from the
words at `+4` and `+6` and a duration at `+8`. It raises script events, plays enemy-movement,
reload and triggered sounds, toggles head tracking and sword state, and starts controller
feedback on the owning player's port. Unknown ids format an error message into a local buffer
that nothing reads, and return 0. For the feedback case the binary tests `g_bInMultiplayerMode`
and `g_bCoopMultiplayer`, yet both paths do the same work; the two-armed source is inferred.

## `CStaticObject` drawing

`CStaticObject::Draw` selects the mesh frame, and in multiplayer a dump object first wraps its
angle at `+0x288`, doubles its scale and turns about Z. It then queues the mesh's first part in bin
4 and the second in bin 9, sorted by squared camera distance, both through `ExecuteDraw`, and restores
frame 0 and the saved model-view pointer. `ExecuteDraw` sets the fade as a global colour scale and
the light block around `CStaticMesh::DrawMesh`.

## Soldier accessors with no Frontline counterpart

`CSoldierObject`'s partition, blink, expression and upper-body accessors exist only in this
game, so the code decides their names. The `m_partitionLower` and `m_partitionUpper` symbols name
the two partitions; `Partition3` selects the lower and `Partition2` the upper. Everything else
named in those fragments is descriptive and inferred, including the upper-body angle pairs at
`+0xb70`, the two state-done records at `+0x15ac` and the attach-slot name at `+0x50`.

`SetBlink`'s literal pool starts with 0 and 86400, the values of the state 0 and state 8 arm.
State 0 is written first in the source so that the pool comes out in that order; the compiler
then merges its identical body into state 8's. `SetUpperTranslation` is only an assignment:
`CVector3::operator=` returns by value, which is the unused four-word copy on its stack.

`CStaticObject::ModifyMotionData` and `TranslateFromScript` share one unit because their literals
are neighbors: the first ends four bytes short of an eight-byte boundary after its double.

## Heads-up display updates

`CHeadsUpDisplay::Update`, `UpdateCompass`, `UpdateAmmo`, `UpdateWeaponName` and
`LetterboxTransition` share a unit because the last one's double closes a pool that starts at
`UpdateCompass`. They take the file group's `-ffast-math` profile. Member names are inferred:
the "last" counters hold the values `Update` saw on the previous frame, and any change restarts a
panel's 4.5-tick timer. `lastHealth` is the first word of the player's script data; that this word
is health is inferred. `case 1` in the letterbox switch has no body, which is what leaves the
comparison tree's left side empty.

`CPlayerObject::TargetFind`'s methods use more of the object than the player header's view
declares. An eight-entry `TargetInfo` array at `+0x30` with its count at `+0x1b0` follows a
`WeakPtr<CPlayerObject, 8>` prefix and a second weak pointer at `+0x18`, which holds the chosen
target; the source models them in the unit. The view's placement inside `CPlayerObject` and
the array's relation to that view's `+0x40` fields are not settled here.

## Hearing volume

`CHearingVolume` is a moving scene node with two spheres, which `Init` places at a given height
above an owner it then follows each update. Its table is original; field names are descriptive.
`CheckedMatrix` in `HearingVolume.h` is a project name: the original `CMatrix` default constructor
checks that the class is initialized, which the shared header writes out at each local, and a
member needs the check to run in member order. The [destructor](research/frontline-review.md) and
[`PlayBulletWhizBys`](research/frontline-mid.md) now verify. The
[bullet response](#scene-motion-and-impact-response) also matches.

## Soldier fire and equipment

Six firing and helmet methods plus `BindHeadMesh` match 3,764 bytes in
`Soldier_object.cpp` in GR8E69. The names of fields and inline helpers are
descriptive. These observations apply to the paths in these functions.

- `FireCurrentWeapon` finishes a reload and grants 20 rounds to the slot
  selected before the reload call. It uses the emitter front when no target
  is valid. A valid target supplies a modified position and method 1 also
  queries blind fire. Only a successful `FireWeapon` sets the AI alert word.
- `FireWeapon` checks the current slot before using the requested slot. A
  missing current weapon prints the original warnings and returns zero.
  The emitter path sets the flash flag and constrains the normalized aim
  with 0.9848. The other path indexes the joint matrices with the word at
  `+0x1120`, transforms that position to world space and uses 0.766 with
  the soldier's forward vector. Both paths request shoot type 3.
- `FireMMG` uses the estimated target position and the gun transform,
  composing the first node with ID `0xe6e804d5` if present. A negative
  or unordered dot product fails before firing. A successful shot through
  the separate weapon at `+0x10f4` writes the gun at `+0x10f0`, sets the
  word at `+0x10ec` and alerts the AI.
- Both `EjectHelmet` overloads require an active attachment and successful
  creation of a thrown object. The bullet overload detaches first, selects
  impact sound 1 or 2 and samples the bullet velocity. The vector overload
  changes its argument and detaches after `BeginUpdate`. A zero return can
  also mean the ejected helmet does not stop bullets. `SetHelmetOffset`
  only looks up the attachment. Both units verify their copy of `"head"`
  against the eight bytes owned by `scene_SoldierCleanUp` at `0x8029f94c`.
- `BindHeadMesh` assigns a by-value resource pointer at `+0xf78`. Its local
  view confines the inferred owning member and its destructor to that unit.

`GetAimTarget` matches all 544 bytes. `SetCurrentWeapon` matches all 444 bytes.

Multiplayer aiming copies the last seen position. Single-player aiming
rotates `(-0.15, 0, -0.15)` and scales that offset by two divided by
distance with a minimum distance of two. Switching from an empty slot only
changes the slot index. Otherwise the low bit of the property at `+0x62`
plus the side argument selects the hand. The unit verifies both
hand strings against their shared storage in `scene_SoldierWeapons`.
An explicit validity flag preserves the early return and hand selection
in the compiled code. A null state selects the null string overload of
`SetAuthoredTransitionState`. The pointer table's full extent remains unknown.

`tests/test_soldier_equipment.py` compares original and compiled PowerPC
paths for mesh references, current-weapon firing, targeting and switching
with stubbed dependencies. In-game behavior remains untested.

## Soldier script values, near misses, saves and speech

Four more `Soldier_object.cpp` functions match the GR8E69 code and data with
the existing ProDG 3.8.1 game profile. The AI-assisted reconstructions use
separate views of the script payload returned by `GetScriptData`. Offsets
in those views start at `BSGO_Soldier + 0x14`. Their names describe observed
uses, and their sizes do not establish the full soldier or script layout.

| Function | Address | Code bytes |
| --- | --- | ---: |
| `GetValue` | `0x800c13a0` | 2,184 |
| `LineAlmostCollided` | `0x800c1dd0` | 516 |
| `SerializeSaveData` | `0x800c1fd4` | 1,924 |
| `LipSyncFilterUpdate` | `0x800c2a70` | 436 |

`GetValue` recognizes 17 names. It clamps pan and pitch to ±44.5 degrees
before dividing by 45. A pending `TurnAngle` is consumed on the first
read. The two move-point angle names share a calculation. Dodge attempts
test capability 10, apply thresholds of 33, 66 or 99, then require a clear
collision test and a nearby A* mesh position. Left uses direction 6 and
right uses 2. An AI object is required on paths that reach those tests.
Unknown names dispatch through the AI table at `+0x72c` with a floating
result, consistent with the concrete `GetAIValueByName` implementations.

`LineAlmostCollided` schedules event 5 with delay 50 and passes a friendly
flag. The player counts as team 1. The check uses the same asymmetric
table as `CAIObject::ComputeStatusIsEnemy`, now shared in `EnemyTeams.h`.
For example, team 0 treats team 2 as hostile, while team 2 treats team 0
as friendly. Missing bullets and missing firers still schedule the event.

`SerializeSaveData` selects either stored pose words at `+0x1584` and
`+0x1590` or the live client at `+0x38`. The stored pose is applied to
the client only on input. The live pose is applied in both directions.
The four-byte bool serializer visits presence and visibility flags for
the weapon and `JO_prop`, then ten behavior flags. Each serialized
behavior is applied immediately. A restored three-bit team that differs
from the trigger's `Team` raises event 377. The complete eight-byte
`JO_prop` pool at `0x8029f7bc` is shared with `scene_SoldierWeapons`.
Neither that pool nor the serializer's working storage adds code credit.

`LipSyncFilterUpdate` accepts slots 0 through 31. An input callback
receives the channel byte at filter offset `+0x1a`. A nonpositive result
clears the blend and returns immediately. A positive result preserves the
requested sample count. Absolute float samples accumulate at soldier
`+0x159c` and the count at `+0x15a0`. At 2,940 samples or more the routine
uses the entire accumulated mean times `1.5 / 32768`, records maxima
and resets both accumulators.

`tests/test_soldier_state.py` compares isolated runs of the original and
compiled PowerPC functions. Script, audio, AI and serialization services
are stubbed. The checks cover the saved and live pose branches, team
changes, dodge thresholds, near misses, property fallback, callback
results and the sample threshold. They do not exercise the game runtime.

## World streaming requests

The three `ReadChunkCallback` functions, `AtomicCancelRequest`,
`CancelRequest`, `CancelRequestImmediately` and `ReleaseAll` match
2,480 bytes in GR8E69. The callbacks and cancellation methods agree on
the following runtime layout in `world_object.cpp`.

- The world holds a compartment list at `+0x50` and a request list at
  `+0x70`. Their sentinel nodes start at `+0x60` and `+0x80`. The count
  of requests is the word already used as `streaming` by the foreground
  worker. The request begins eight bytes into its node.
- `WorldRequest.h` uses the original nested name `CWorldObject::SRequest`
  and a scoped 68-byte view with a `CRtcFile` at `+0x34`. The field names
  and remaining types are inferred. The two pointers at `+0x2c` and
  `+0x30` expose only a byte count at offset four in the referenced data.
  These observations describe in-memory access. The CPT and CDB formats
  remain open.
- The active request belongs to the first node. On status 1 the callbacks
  consume the recorded operation, advance both the cursor and file position,
  and add the completed fraction to progress. A short read schedules
  another 65,536-byte read at priority 100 unless cancellation is pending.
  Reaching or passing the end closes the file even during cancellation.
  The RTC callback uses `GetFileSize` and tests both archive flags before
  using the buffer address.

| Stream | Reading | Closing |
| --- | ---: | ---: |
| CPT | 5 | 6 |
| RTC | 10 | 11 |
| CDB | 16 | 17 |

Cancellation checks operation status in states 3, 8 and 14. A completed
open in one of these states must be closed. Ordinary cancellation leaves
the request in state 19 with an operation or 20 without one. Immediate
cancellation waits for outstanding work and removes the request, including
the embedded archive. It returns a compartment to the file-local factory
at `0x803075b0` and the streaming block to the world's separate pool when
present. `ReleaseAll` removes the local collision volumes for selectors
0 and 5 before destroying the remaining compartments and returning storage.

[Acquire](../src/scene/WorldObjectAcquire.cpp) at `0x800c49b0` and
[BeginUpdate](../src/scene/WorldObjectUpdate.cpp) at `0x800c6850` now
match and link. Their 752 and 284 code bytes exclude the four bytes of
read-only data verified with each function.

`Acquire` checks four IDs, skips cancelled requests and spares the
compartment currently being loaded. It sends message 51 for a compartment
marked for release. An already pending load suppresses message 50 unless
the second flag is set. `BeginUpdate` updates the shared compartment and
the active list, then writes the low and high X and Y sort keys.

ProDG assigned the two list addresses in `Acquire` and the two extent
addresses in `BeginUpdate` to opposite registers in earlier builds. The
compiler dumps showed equal use counts and lifetimes within each pair.
Inlining the compartment event and update helpers changed the order
in which the optimizer considered those addresses. The helper names
and reference parameters are reconstruction choices.

[StartLoadingCompartment](../src/scene/WorldObjectStartLoading.cpp)
at `0x800c4f78` matches and links all 460 bytes. Taking the address of
`streaming` directly at the final append keeps the free-list load in the
original order relative to request initialization. The list still starts
at world offset `+0x70`.

[`ServiceDataStreamer`](../src/scene/WorldObjectStream.cpp) matches and
links all 2,484 code bytes. Its 40-byte read-only section at `0x802a0310`
also matches. See the [request states](#servicing-world-streaming-requests)
for the buffer selection and callback sequence.

`tests/test_world_streaming.py` runs original and compiled PowerPC paths
with deterministic callbacks. It covers read continuation, cancellation
and completion, list removal, factory and block returns, acquisition,
queue insertion and bounds. It does not simulate concurrent disc I/O
or exercise an in-game level transition.

## Parked

These still differ, with instruction differences in brackets; drafts are kept outside the
tree and a later reader should expect them to be close rather than solved.

- `CStaticObject::AnimUpdate`: one missing `fmr`, which shifts the rest; the period and its
  conversion share a register in this build.
- `CAnimObject::DetectGround` and `Yaw`: a local's address stays in a saved
  register where the original rematerializes it.
- `CHierObject::GetWorldLinearVelocity` (19): register choice.
- `CAITankObject::SetInitialStatus` and `UpdateStatus`: a 15.0 literal sits at a 4-byte
  boundary before the double. A `static const float` in a `.rodata.*` section is folded back
  into the pool, so the subsection mapping cannot place it.
- `NullDeallocateArchiveBuffer` has local binding and no caller in a matched unit.
- `CAIObject::ComputeStatusThreatValue` (18): the value and status pointer swap registers and
  the result is not kept in a saved register.
- `CAIObject::IsObjectInLineOfSight(const CVector3 &, float, bool, const CAITarget *)` (49):
  the only cause is that the target-vector address is hoisted out of the height loop. It holds
  the const overload back too: that function and `IsObjectOccluded` share the two merged
  height tables and the literals are contiguous, so it cannot land in a unit of its own.
- `CAIObject::IsObjectReachable` (44): a second temporary copy of the start vector.
- `CAIObject::FindRunAwayPoint` (25): the shared failure return sits before the search, where this
  build moves the zero result into a conditional store.

The script-motion bits in `CStaticObject` are tested through inline accessors that each return
one bit; without them `||` merges the tests into one mask. The accessor names are descriptive.

The accepted `hierobject.cpp` fragments share the `-ffast-math` profile.
`SwapOut` needs it: the zero product on the box centre's x disappears while its
square-root call stays. Applying the profile to the whole file group preserves
all accepted bytes; it is a working reconstruction profile, not proof of the
original setting. `GetAttachPointMatrix` is `void`, as its call in
`CTankObject::FireSubObject` shows through the argument schedule; `CAITargeting::SetTarget`
returns the current target, which its body loads last. `CVolBox::SetHeight` stores its argument
unchanged for the player's box, so `SwapOut` halves the height through a local helper.

## Maintained partial scene helpers

PR #59 supersedes the three partial scene helpers from PR #60 with byte-exact,
linked source: `CStaticObject::Init`, `CStaticObject::AttemptAnimMotionUpdate` and
`CTankObject::AddWeapon` (860 target bytes). Their former comparison registrations
and duplicate partial bodies are removed. The original/native differential
fixtures now exercise the accepted native units, preserving the checks for flag
bits, motion gates, bounds, weapon allocation and sentinel handling.

`pathScale` is now named `pathTurnSlowdown` in the scoped view; its offset remains
`+0x110`. The historical partial measurements remain in Git history and the
[batch notes](research/shortlist-partials.md). None is counted twice.

## Animated object factory loaders

`CAnimObjectFactory`'s loaders read tables from a `LevelFileContentsStruct_`: table 0 names the
skeleton, 1 the body mesh, 3 the head mesh, and 21 the mesh parts to hide; `LoadTextures` binds a
table of texture files to a mesh. A `CAnimObjDef` holds counted pointers to the skeleton, body and
head at `+0x48`, `+0x4c` and `+0x50`. Verified: the loaders' code. Inferred: member names and what
the table indices mean. The collision loader is described below.

## Object factory allocation

Seven functions from `AnimObjFactory.cpp` and `staticobjfactory.cpp` match
8,712 bytes. Both signed comparisons now have matched callers. The static
comparison breaks ties by variant. A failed static lookup retries with the
crate key `0x27d935a1` and variant -1, which the caller assumes exists.

`FactoryAllocation.h` follows the pool walk in `weaponfactory.cpp` and
the metadata in `GameObjectFactory.cpp`. Each successful allocation records
both a serial number and a pointer to the object's game-object view. That
view begins at `+0x38` for static objects and `+0x3c` for animated objects.
The class declarations expose the observed field and interface offsets.
Their inheritance and names for fields, object classes and subobjects are
reconstruction choices. The pool supplies the storage sizes.

- The static allocator (3,844 bytes) checks flag `8` before `1` and `4`. The
  first branch selects tank, animated hierarchy or hierarchy. The others
  select attachable or thrown objects. Table 18 selects the thrown pool.
  Only the ordinary static path destroys the oldest dump object and retries
  after an allocation failure. Motion, aim, pickup output and the word at
  `+0x2f0` follow allocation. Mesh storage follows `StaticFactoryLookup.cpp`
  and its Medal of Honor: Frontline reference.
- Animated setup (972 bytes) counts types 22, 23 and 33, constructs 96-byte
  definitions, sorts by ID and reads pool capacities from type 27. The
  default counts are 15 soldiers, five general animated objects, six weapons
  and four players. Both soldier and player sizes come from
  `g_aigAIFilterGlobalObject + 0x10`. Shutdown (592 bytes) clears body and
  head references, deletes helmets and destroys the array in reverse order.
- The animated allocator (2,420 bytes) assumes a supported class in the
  range 0 through 4. Bots use `GetBotMem`. Other classes use the four pools.
  Binding the skeleton, body and collision data precedes class-specific
  helmet setup or sphere allocation. The light definition initializer
  (784 bytes) reads its own table layout, including the radius and the
  two displaced center coordinates. The two comparators add 32 and 68 bytes.

`InitAnimObject` matches all 760 bytes. Its optional helmet replacement
loop visits type 24 resources and counts only names ending in `msh`,
ignoring case. It stops at the selected match or the end of the list.
Non-null names are assumed to contain at least three characters.
The setup unit owns the four-byte suffix. Both units emit and verify it.

[LoadCollisionData](../src/scene/AnimFactoryCollision.cpp) matches all 564
code bytes at `0x800cb284` and the 48-byte literal pool at `0x802a0e30`
with the same ProDG 3.8.1 profile. It requires the hard slot before choosing
a difficulty. Multiplayer uses the first slot directly. In single-player
mode each switch arm looks up a name, falling back to hard if that name
is missing. An uncached load uses a temporary serialization range map as
in `State.cpp`.

The initial hard-slot check reads the resource table pointer at level +8.
The single-player path reads it again at +0xc8 and, on fallback, at +0xe4.
A scoped `const volatile` reference in the difficulty helper preserves that
last reload. The qualifier models the observed reads. The historical
declaration and any concurrent access are unknown. A PowerPC memory hook
checks all three paths, including the single read for multiplayer.

`tests/test_scene_factories.py` compares isolated PowerPC state, output and
call traces with stubbed dependencies. It exercises lookup, exhaustion,
retry, object classes, setup, teardown, definition loading, mesh replacement,
difficulty selection and in-place versus cached collision data. These checks
do not exercise a running level or real storage.

## Script game object destruction

The `bsgo_*_dtor` fragments verify seven complete destructors (468 code bytes) and
seven 64-byte virtual tables. The separate interface headers let the compiler emit
each implicit destructor and table once. Giving the derived classes explicit empty
destructors would introduce extra table writes. The compiler emits a spare basic
constructor which the native linker strips. The header split is reconstruction
factoring and makes no claim about original file boundaries.

The basic and player wrappers forward to the subject destructor. The dummy first
destroys an embedded observer at +20. The destructable, animation, soldier and tank
wrappers destroy their observers at +32, +24, +228 and +228 respectively, then the
subject. These four pass zero to the subject and call the class-specific delete
operator only when the low flag bit is set. The German and root-hierarchy creation
units refer to the [shared observer instantiations](Observers.md#weak-pointer-destruction).
Their code and generated data retain their original bytes.

## Soldier bump events

The local `BumpType` helper in `Soldier_object.cpp` at `0x800be308` matches
384 code bytes and both lookup tables, 164 bytes at `0x8029fb18`.
`CSoldierObject::OnCollision` retains the original local dependency.
A result initialized to minus one followed by a loop break reproduces
the first comparison with the zero index folded into its addresses.

The groups are {2, 13}, {1, 5} and {7, 25, -1}. A pair involving the
third group returns event 191. The first two groups give 190 for an
equal group and 189 otherwise. An unknown ID returns minus one, even
when paired with the third group. [`test_scene_response.py`](../tests/test_scene_response.py)
checks all 64 pairs of the seven listed IDs and one unknown ID against
the original and the ProDG 3.8.1 output.

## Scene motion and impact response

The GR8E69 path callbacks, static motion and collision methods, hierarchy
motion reader, soldier muzzle flash and two bullet callbacks below match
the original code and their emitted data. The names of the local helpers
and fields are descriptive. See the [Frontline comparison](research/frontline-gameplay.md)
for the related game’s collision and motion code.

- The two `CAnimObject` callbacks at `0x800a2b80` consume the pending target
  even when an earlier turn suppresses movement. Both wrap the angle before
  limiting the turn to one revolution per time unit. The facing variant
  adjusts the current yaw for backwards and sideways movement.
- `CStaticObject::CalculateMovementTime` at `0x800a900c` uses signed axis
  times. A zero divisor or zero distance yields zero for that axis. The
  next nonzero axis can replace a negative time. `RotateFromScript`
  reverses both input vectors, saves the event and duration, builds a
  rotation delta and records the current position.
- `CStaticObject::OnCollision` calls the damage helper first. Path motion
  rolls back unless the other object is a bullet. Script motion compares
  the player-to-contact vector with the contact displacement through the
  previous pose. On the static, hierarchy and world paths, event 171
  precedes one event 142 for each contact with absolute normal Z below
  0.642.
- `CHierObject::ModifyMotionData` at `0x800d2b5c` takes frames after a
  16-byte header. The distance calculation uses the last frame for
  counts through eight and frame index nine above that. This preserves
  the original indexing even for a count of nine. Its constant pool
  shares the final word of the 24-byte range starting at `0x802a1620`
  with the damage lookup. `HierObjectDamage.cpp` now includes both
  methods and the intervening registration method. The five adjacent
  save and query methods still verify in `HierObjectSave.cpp`.
- `CSoldierObject::DrawMuzzleFlash` at `0x800bd4e0` composes the attach
  slot and emitter matrices on foot. The mounted path searches for
  node `0xe6e804d5` and still draws when the status query returns zero.
- `CHearingVolume::HandleBulletCollision` normally calls the owner,
  sets an exclusion pair and lets the projectile penetrate. With the
  cheat word at `+0x14` set it attempts to place a spark instead and
  still calls the owner. The static right vector and its initialization
  guard occupy 20 bytes at `0x80307670`.
- `CWorldObject::HandleBulletCollision` at `0x800c6290` checks the
  compartment volume before requesting a texture swap. A failed swap
  sends the bullet through immediately. Otherwise the reflected direction
  orients a surface effect. World and hearing callbacks switch cross
  product axes at different thresholds, 0.9999 and 0.99999 respectively.
- `CStaticObjectFactory::Init` at `0x800cdfbc` counts and populates
  112-byte definition records for resource types 24, 33, 22, 35 and 20.
  Each resource type has its own iterator reused across the two scans.
  Type 35 expands variants and sets flag 8 after storing the index and
  level. Flag 16 skips mesh setup. Seven factory pools and five cached
  objects follow.
- `CHierObject::Init` at `0x800d0578` uses the root flag to choose between
  initializing a 20-slot hierarchy and attaching a child to its parent.
  Both paths release any owned contact storage before binding the list to
  32 internal slots. They reset the minimum damage class in both records.
  All 452 code bytes and the four-byte constant match.

`scene_SoldierBeginUpdate` at `0x800bd864` matches all 1,336 code bytes.
It checks teleport and fade state, updates weapons and lip sync and
optionally expands shoulder descendants. The lip sync predicate compares
the entire animation state word with 1. Returning a byte keeps the compiler
from reusing that state word when setting the enable flag.

The shoulder path gets its joint table through the animation resource and
takes the address of the joint entries before reading the count. It caches
the two shoulder indices separately. A 32-entry array holds indices for the
shoulders and their descendants. The original does not check the array
bound. The counter starts at −1 and holds the last occupied index. The
scaling loop stops before that index and uses the current skeleton's
matrices.

`tests/test_scene_impacts.py` compares original and native PowerPC paths.
It checks event order, the signed movement selector, linked contacts,
motion indexing, hierarchy storage, resource variants, bullet branches,
mounted flash and soldier update state. Its deterministic substitutes
cover scene services, math calls, particles and script events. The soldier
fixtures check lip sync transitions and run the shoulder expansion twice
on a synthetic hierarchy. Joint lookup happens once. Both frames scale
the same six matrix components on each selected joint except the last.
These checks run without a live level.

## Soldier and mounted object drawing

The soldier queues its team marker before testing the animation pose. A stale
pose skips both attachments and shadow. A valid pose uses joint 1 to sort
the head, walks eight attachment slots and clears the mounted-gun state before
drawing the shadow. The common command and context views in
`SceneObjectDraw.h` retain the animated object's existing layout. Tank
flashes use a separate eight-entry mapping into three weapons. They rotate
around local Y and apply an extra scale for weapon CRC `0x2b31aa85`.

`DrawTeamFlag` at `0x800bcb04` matches all 1,024 code bytes and 164 bytes
of constants, including the position and texture coordinate tables. The
two guarded vectors use the original soldier unit's local storage. The
renderer reference is taken after texture selection. The cross product
uses `CVector3::Set` for each component of the right vector.

[Isolated PowerPC tests](../tests/test_respawn_and_drawing.py) check
suppression outside multiplayer, at level end and for a soldier without
a flag. Both team textures, the distance-dependent alpha and the four
vertices in triangle-strip order are checked with stubbed graphics calls.

`CSoldierObject::Init` matches all 3,452 bytes. The inline expression reset
clears the current and pending times and rates before setting expression 4.
The capsule and animated-volume paths converge on box, shadow, joint and
partition setup. The gun and prop joint strings share the complete pools
already owned by `scene_SoldierWeapons`.

`UpdateSingleAttachedObject` drops a child when its script queue identity
has changed. Mounted player pitch uses the inverse of the base matrix at
`+0x940`. `BindMesh` assigns the reference-counted mesh at `+0xc8`.
`InitMotionData` strips the path and converts newly loaded MVD frame fields
to native order. `PatchUpMVDFile` accumulates position deltas only when the
motion flag is set. Cached data bypasses both conversions. See
`tests/test_respawn_and_drawing.py` for the two-load and mesh ownership checks.

### Servicing world streaming requests

`ServiceDataStreamer` at `0x800c5510` processes the first queued request
until it has to wait or has retired that request. Each state number is read
from request offset +4.

| States | Observed transitions |
| --- | --- |
| 0–1 | Take a block from the pool or hide a compartment marked for release, remove its volumes and yield. Release the old compartment when processing resumes. |
| 2–6 | Align the CPT to 128 bytes, open it, schedule reads and wait for the close. Save the end cursor at request offset +0x20. |
| 7–11 | Try to open the optional RTC. Use the separate buffer at world offset +0x144 when present. A missing file skips the read and dearchive steps. |
| 12–18 | Initialize the compartment. Align the CDB to 16 bytes starting from the saved CPT end. Read and install collision data, append the compartment and add its primary and optional detail volumes. |
| 19–20 | Finish pending operations, close any open file and return the cancelled request's storage. |

The callback-owned states 5, 10 and 16 always yield. The original assumes
pool capacity for the new compartment and a valid primary volume during
installation. A reference-taking cursor alignment helper reproduces both
alignment sequences. Grouping the first queue read with wait flag
initialization restores the original entry order. The separate-buffer
path exits to `archiveReady` after saving the new cursor. The fallback
uses the current cursor and addresses the RTC at request + 52. This
keeps the request as the base register on that path.

[PowerPC tests](../tests/test_world_streaming.py)
exercise an empty queue, pending operations, all three callback registrations,
both buffer
choices, an absent RTC, volume insertion, slot reuse and cancellation.
The fixture supplies the close events that the callbacks would post.

### Node pair comparison

`CmpNodePairs` at `0x80289e3c` delegates to the shared node pair greater-than
comparison with swapped operands. This gives the sweep sort an ascending
unsigned address order, breaking ties on the second pointer.
[Isolated checks](../tests/test_gameplay_setup.py) include equal pairs and
addresses on opposite sides of the signed 32-bit boundary.

## Actor lifetimes

The AI-assisted [moving node](../include/game/MovingNodeConstruction.h),
[actor](../include/game/ActorConstruction.h),
[soldier](../include/game/SoldierConstruction.h),
[bot](../include/game/BotConstruction.h) and
[static object](../include/game/StaticObject.h) declarations describe the
offsets and construction order visible in GR8E69. The construction headers serve
only the constructor and destructor units; other code uses the class headers. The constructors install the
primary table, the choreographer client table at +0x38 on animated actors,
and the game object table at +0x40 on actors or +0x3c on static objects
and [bullets](Bullets.md#bullet-lifetimes). Those stores establish
subobject positions.
The empty class-specific deallocation functions model the observed
factory-owned lifetimes. The destructors release members and base objects
without freeing the enclosing storage. Inlining the scene node destructor
in the relevant units leaves the observer cleanup visible.

The [Frontline soldier constructor by kyleckroeger and contributors, CC0-1.0](https://github.com/kyleckroeger/moh-frontline-decomp/blob/9ce7833e4dab6dd788bb86b43216159d6b628b35/src/game/Soldier_object_ctor.cpp)
helped identify subobjects and suggested a default argument for matrix
construction. `CheckedMatrix` checks the matrix class guard
and allows an optional initial matrix. The default form reproduces the
initialization order across soldier attachment arrays, hierarchy fields
and the player weapon. Only the default is observed. The type and behavior
of any non-default argument are hypotheses.

- The animated base supplies the adjusted client pointer to the
  choreographer at +0x54. Its destructor releases the light manager,
  weak reference, mesh, skeleton, choreographer and observer state.
  The player weapon clears its volume and list pointers on construction
  and releases the aim overlay and crosshair before base destruction.
- The soldier binds three fast vectors to embedded buffers of 96, 16
  and 16 entries. It constructs eight attachment matrices, four volume
  spheres and three aim modifiers. The first two modifiers share the
  client at +0x1128. The third uses +0x1130. The lip sync filter records
  32, 31, the owner and three callback addresses. Destruction releases
  the mutex and dynamically allocated type 0 volumes before the owned
  vector storage, head mesh reference at +0xf78 and base state.
- A bot adds two animated volumes, eight enemy records, three graphs for
  each of four weapon records and one more response graph. Its constructor
  clears the byte at +0x1e94.
- The [static constructor](../src/scene/StaticLifetime.cpp) at
  `0x800a5e88` now matches all 524 code bytes and 20 read-only bytes.
  Passing the 0.5 turn slowdown to an inline path-default helper before
  clearing the path flag and setting the collision ID reproduces the
  address register for the maximum destruction timer. The grouping is
  inferred. The 152-byte destructor verifies separately and queries game
  state before releasing the light and traversal members.
  [PowerPC tests](../tests/test_actor_lifetimes.py) compare the constructor
  and destructor on nonzero storage with stubbed engine calls.
- An attachable object initializes twenty child slots and their matrices.
  The hierarchy adds a CSG volume, two transforms and a touching list.
  Its animated derivative constructs a completion task. The tank calls
  `CommonInit` after its doodad and volume members. A thrown object
  embeds a dummy script node and starts with an identity roll quaternion.

The two adjacent out-of-line destructors of `CAttachableObject` ([attachobject.cpp](../src/scene/attachobject.cpp))
and `CTankObject` ([TankDestructor.cpp](../src/scene/TankDestructor.cpp))
at `0x80283674` and `0x802836b0` verify 60 and 104 code bytes respectively.
They restore both the primary table and the `IGameObject` table at +0x3c.
The tank also restores the two sphere members' `IVolume` tables at +0xb90
and +0xbb0, then destroys the doodad at +0xb40 with flag 2 before calling
the hierarchy destructor with flag 0. The attachable object delegates to
the static destructor with flag 0. ProDG emits this teardown from the
member and base declarations. The [hierarchy unit](../src/scene/HierarchyLifetime.cpp)
retains the inlined attachable cleanup. Neither class declares a
destructor: both copies are weak in files that own the class tables, and the compiler makes
a declared destructor strong there.
[Isolated PowerPC tests](../tests/test_scene_cleanup.py) check table writes
on nonzero storage and stub the nested destructors to record call order,
receiver addresses and flags.

## World object allocation

The AI-assisted [world object unit](../src/scene/WorldConstructor.cpp)
covers the 2,568-byte constructor at `0x800c3d34` and the adjacent
388-byte destructor. The
[Frontline world object reference by kyleckroeger and contributors, CC0-1.0](https://github.com/kyleckroeger/moh-frontline-decomp/blob/9ce7833e4dab6dd788bb86b43216159d6b628b35/src/game/world_object_dtor.cpp)
helped identify the pool and list roles. The [lifetime view](../include/game/WorldConstruction.h)
uses the existing DWI lists. It reserves four compartment nodes and five
request nodes, and constructs the world volume with capacity eight.
Both list specializations and the block pool share the allocator label
at `0x802a018c`. The optional archive uses the separate source label at
`0x802a02cc`. Only internally allocated pool storage is observed here.
The supplied-buffer form is inferred from the ownership bit. The default
request sentinel leaves thirteen words unspecified and copies the RTC
state with no archive ownership. We have no evidence for copying an active
request through this path.

A negative visual size ends the scan. Runtime space is the largest sum of
visual and collision sizes. Loading space is the largest sum of visual
size and the greater of collision and RTC size. The world keeps at most
four blocks. It allocates a separate archive of the largest RTC size
only when that costs less than the extra loading space across all blocks.
The minimum block size is 1,210,000 except on mission 1 level 16. Each
block gains another 144 bytes. The pool links the blocks in ascending
address order by walking backward. Destruction calls `ReleaseAll`,
frees the separate archive if present, then releases member storage.

The [PowerPC lifetime tests](../tests/test_actor_lifetimes.py) compare
state and service traces on nonzero actor storage. World cases exercise
zero, one, two and five size records, both archive choices, the special
size rule and teardown with a live request. Subordinate constructors,
allocators, system services and resource callbacks are isolated stubs.
