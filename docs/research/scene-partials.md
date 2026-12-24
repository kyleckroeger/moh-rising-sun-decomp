# Scene and collision follow-up

This batch links 44 more functions: 66,780 original code bytes, from 2,195,084 to
2,261,864 (90.763843%). The functions were already reconstructed and measured by
earlier batches. The work was finding source forms that the recorded compiler
profile turns into the original instructions. No compiler flags changed.

| Area | Functions |
| --- | --- |
| Constraints and extents | `SatisfyConstraints` (8,872 bytes), `SweepAllExtents` (4,340), both `dwi` sort instances |
| Collision tests | Triangle against box, capsule and line; box against sphere, capsule and plane; the CDB box tests; the four volume traversals; the animated volume line test |
| Compartments | `Draw`, `CullTreeNodes`, `IsVisible`, `GetLocalBoundingVolume`, `BuildSymbolLookup`, `GetVariableFromSymbolLookup` |
| Animation | `Playback`, `Sentinel` and `Choreographer` `EvalPose`, `StateIterator::Set`, `Transition::Create`, `GetRootTransform`, the pool allocator's `Alloc` |
| Particles and drawing | `UpdateBoundingBox`, mesh particle `DrawParticles`, decal `ExecuteDraw`, sphere visibility |
| Loading and objects | `DynamicLoader::Resolve`, `TARConstructor`, `GetAimTarget`, `AnimUpdate`, `GetWorldLinearVelocity`, two quaternion functions |

## What the instructions show

- **Dot products** add into one variable, a term at a time, in the compartment,
  collision and constraint code. The operand order and the registers follow from it.
- **Vector helpers** build results in a temporary and copy them out by component.
  [`CollisionVector.h`](../../include/game/CollisionVector.h) and
  [`CDBTraversal.h`](../../include/game/CDBTraversal.h) hold the shared ones.
- **Accessors after a null test.** `p ? p->Get() : 0` keeps the compiler from sharing
  constants across the test. The skeleton lookups use this form.
- **Sorting.** The insertion sort takes its value by copy and walks back without a
  boundary check. The shapes follow Frontline's CC0 `scene.cpp`.
- **Light cache.** `CCompartment::Draw` tests a flag that no path in the function
  sets. The test is in the original instructions, so the source keeps it.

## Inferred

Helper names are descriptive. `DynamicLoader::Resolve` lists relocation types 13 and
14 beside the other unhandled types: the original branch tree is balanced for two
more cases, but their values are not visible. The copy constructor of `CRtcFile` is
inferred from one copy that clears the archive pointer.

## Remaining differences

The first batch left these comparisons closer, among them `CVolCapsule::TestVisibility` (58.76%
to 96.13%),
`DynamicLoader::Initialize` (73.14% to 95.07%) and `CSoldierObject::Init` (92.00% to
99.04%). The eight lit compartment drawing functions are closer too. The original
converts light colors with quantized stores written straight into the color, which
suggests the SDK's inline assembly helper; the source does not use it.

## Second batch

Eight more functions add 27,224 bytes, to 2,289,088 (91.856284%): the box and box test
(9,940 bytes), `CParticleSystem::Render` (6,084), `CStaticMesh::Init` (5,264), the
collision database line query, `GetSquaredDistanceBetweenSegments`,
`InitDecalFromCollision`, the `InitGeomExt` model loop and
`CSoldierObject::UpdateAnimation`. At this point `CCompartment::Init` reached
99.95% similarity. The [texture lookup follow-up](level-setup.md#register-allocation-in-ccompartmentinit)
resolved the remaining differences and linked the whole function.

### `-ffast-math` by file

Three of these match only with `-ffast-math`. As with `hierobject.cpp` and
`HeadsUpDisplay.cpp`, the flag is applied to the whole file, never to one function:

| File | Linked units with the flag | Evidence |
| --- | ---: | --- |
| `Soldier_object.cpp` | 53 | `UpdateAnimation` needs it. All other units stay exact. `HandleBulletCollision` and `LipSyncFilterUpdate` had negated comparisons such as `!(side >= -0.7071f)`; with the flag, plain comparisons match. |
| `particlesystem.cpp` | 40 | `Render` needs it. All other units stay exact. |
| `line.cpp` | 6 | The segment distance needs it. The five neighboring line units stay exact. Only the segment function has a recorded file, so their membership is inferred from address and class. |

A unit that is exact with and without the flag says nothing about it, so the evidence is
weakest for the last two files.

## Checks

Every linked unit is compared byte for byte and the complete image is identical.
The isolated PowerPC tests run the linked builds of these functions with stubbed
services. No gameplay test was made.
