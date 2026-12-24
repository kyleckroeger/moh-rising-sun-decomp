# Frontline references for the script VM, HUD and scene objects

The later [scene and collision follow-up](scene-partials.md) matches `CCompartment::IsVisible`,
`CQuaternion::SetFromMatrix`, `CStaticObject::AnimUpdate` and
`CSoldierObject::UpdateAnimation`.
Measurements below are those of the original batch.

Codex assisted this review of 41 candidates against the pinned GR8E69 image.
The [Frontline reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game)
by kyleckroeger and contributors provided source leads at revision
`0c72cd69ec2edfdf286e1ebfe90cb466daaca801`. Its [licensing notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)
cover the original reconstruction under CC0 1.0. The source comments identify
the individual files. In particular, the HUD reference is in Frontline's
`UserInterface.cpp`, and the status-variable switch is also in `AIStatus.cpp`.
The addresses, field accesses and measurements below come from Rising Sun.

Eleven functions passed native unit checks across 3,680 additional text bytes.
Ten comparison-only functions cover 3,732 target bytes. Their generated data
matches the original and their original code remains in the reconstruction.
The remaining twenty leads are unregistered in this pass.

The counts and comparison scores below describe the initial pass. Subsequent
native verification promoted `CAnimObject::Yaw`, `CPlayerObject::Yaw` and the
`CPropertyAnimLight` constructor. The [lighting notes](../LightVolumes.md)
describe the shared rotation helper and contiguous constant pool.

## Verified functions

The script interpreter uses the existing ProDG 3.9.3 thread profile. The
other units use ProDG 3.8.1 profiles. These are working build configurations.
The nearby file markers for shared compartment and screen data scope the
file-local symbols. The function names and boundaries come from the original
symbol table.


| Routine | Entry | Target bytes | GR8E69 observations |
| --- | --- | ---: | --- |
| `DisplayLandmarkStamp` | 80177878 | 476 | In co-op the split option at profile offset `+0x32074`, bit 28, shifts the origin left 10 and up 20. Sound depends on the timestamp marker even while spelling out the landmark. |
| `DisplayTimeStamp` | 80177a54 | 464 | Both stamp routines use the `Typewriter` sound alias and the inline event construction from `SoundPlaybackInit.h`. Together they own the 68-byte literal pool at `0x802aced0` and the two frame counters at `0x802c5978`. |
| `BSExecuteThread` | 800f51c4 | 452 | Saves the caller context, selects the optional scene node, dispatches on the low opcode byte and restores the context. A separate null branch for the weak game object reproduces the native dispatch sequence. |
| `CPlayerObject::SetTMLocalToWorld` | 800b3920 | 412 | Extracts pitch and yaw, builds the camera translation from player offset `+0xdb0` and applies negative X rotation unless the mounted state suppresses it. |
| `CAnimObject::DetectGround` | 800a4270 | 372 | Tests a single fiber from 100 above the object to 100 below. A separated result sets the blocked flag and clears all three velocity components. |
| `CBulletFactory::DeleteBulletGUISprites` | 80150794 | 352 | Scans 36 projectile and 12 thrown records. Earlier duplicate names clear a shared pointer before deletion. The two tables use 96- and 104-byte strides. |
| `CAITankObject::Update` | 800de4b0 | 336 | Updates targeting, then dispatches walk types 1–3 to the spline, area path and arbitrary point handlers. An AI target and incoming flag 2 enable both aim writes at tank offsets 3024 and 3040. |
| `CAIStatus::GetVarValue` | 8028399c | 228 | Uses the same dispatch as the existing `MatchStatus` source. Selectors 5, 7, 8, 9 and 10 compute distance, threat, line of sight, exponential distance and enemy status. |
| `PlayBulletWhizBys` | 800c7b34 | 216 | Reads position and forward direction from the bullet. Co-op and multiplayer use the closest player. Other modes use player zero. |
| `CScreen::SetCurrent` | 8005b96c | 188 | Reads unsigned width and signed height at offsets 12 and 16. Always updates the 640 × 448 scale factors. The return register holds the previous screen, including when unchanged. |
| `CCompartment::LoadShared` | 800709e0 | 184 | Looks for resource types 5 and 4. Missing either stops the load. The final surface initialization receives both database pointers at `+0xac` and `+0xb0`. |
| `MechanicCollisionChecker::Visit` | 800d8728 | 380 | Skips both supplied nodes and IDs −1, 16, 22 and 14. Vision checks also skip 15 and 17. A hit can shorten the nearest distance. Reusing one boolean for both skip checks and the fallback result gives the original return sequence. |

## Comparison-only functions

These native objdiff measurements describe the original comparison batch
with the popup follow-up below. See the [current snapshot](../../progress/GR8E69.snapshot.json)
for later promotions. Similarity alone earns no linked source coverage.


| Routine | Entry | Target bytes | Similarity | GR8E69 observations |
| --- | --- | ---: | ---: | --- |
| `CCompartment::IsVisible` | 80071e38 | 476 | 78.18% | Tests a packed oriented box against ten planes. No frustum means invisible. Loads, projections and loop scheduling differ. Frontline has a trivial visibility method. |
| `CQuaternion::SetFromMatrix` | 8007ce2c | 460 | 94.31% | Uses the positive trace or largest diagonal, the local `next` index table at `0x8029b124` and a final normalization. The alternate path uses different indexed addressing. |
| `CStaticObject::AnimUpdate` | 800a63d8 | 452 | 98.94% | Advances the frame at `+0x24c`, wraps unbounded playback and sends the completion event once. The compiler keeps the frame interval in a different register. |
| `CSoldierObject::UpdateAnimation` | 800bc948 | 444 | 79.83% | Promotes a pending expression, clamps two weights and advances blink and jaw state. Native code omits two comparisons with unused results after resetting the blink timer and schedules the blend loop differently. |
| `CAnimObject::Yaw` | 800a50d8 | 356 | 95.44% | Turns around Z while preserving translation. Heading wraps to ±π. The axis construction stores are reordered. |
| `PopUpMessage constructor` | 80178294 | 348 | 86.15% | Co-op takes priority over multiplayer for display time. The 3.5-second literal at `0x802acf7c` precedes the aligned scaling constants. Conversion and store order differ. |
| `PopUpMessage::Reset` | 80178418 | 344 | 87.78% | The compiler stores −1 to the message ID before the viewport ID in both routines. Reset clears 48 text bytes. Both popup routines scale X from 320 and use 3 and 89 as the unscaled vertical bounds. Scalar conversion and field stores are scheduled differently. |
| `CPlayerObject::Yaw` | 800b3b8c | 276 | 94.12% | Uses the same negative Z rotation as the animated object but accumulates yaw without wrapping. The axis construction stores are reordered. |
| `CPropertyAnimLight constructor` | 80130c54 | 196 | 72.10% | Builds the position from three floats at record offset `+0x10`. The signed halfword at `+0x2e` scales by 1/16 for the radius. Position loads and stores differ. |

### Popup scaling follow-up

The [constructor](../../src/frontend/popup_message_ctor.cpp) and
[`Reset`](../../src/frontend/popup_message_reset.cpp) now match all 348 and
344 bytes respectively. Choosing the duration first and then assigning
`onScreenTime` in a single-pass scope reproduces the order of the scale
loads in both functions. Co-op takes precedence when both flags are set.

The [scaling helpers](../../include/game/PopupScale.h) multiply the height
scale by the top margin plus 1.0 and by a double passed by reference for
the bottom edge. The two copies of 89.0 at `0x802acfa0` and `0x802acfc8`
are verified independently. The constructor also owns the separate
3.5-second float at `0x802acf7c`.

[Isolated PowerPC tests](../../tests/test_frontline_mid.py) compare the
entire 80-byte message at four screen scales and all four combinations of
co-op and multiplayer flags. They also check the two ID writes in order.

## Leads for follow-up

These observations identify which GR8E69 layouts and ownership relationships
to recover before adapting further source. No implementation from the
following groups entered this batch.


### Scene construction and lifetime


| Routine | Entry | Target bytes | GR8E69 observations |
| --- | --- | ---: | --- |
| `CStaticObject constructor` | 800a5e88 | 524 | Two spline traversal constructors precede the light-volume and fade managers. Recover both game-object and scene-node table writes and the weak light member. |
| `CAnimObject constructor` | 800a24f0 | 356 | The three table pointers at offsets 0, 56 and 64 cover the node, choreography client and game object. Two matrix checks surround other member construction. |
| `CAnimObject destructor` | 800a324c | 220 | Releases light volumes, weak observer state and mesh ownership before the skeleton and choreographer. Pair this with the three constructor subobjects. |
| `CPlayerWeaponObject constructor` | 800c7c1c | 192 | After base construction the client table at 56 is retained, the other two tables change and the collision ID at 292 becomes −1. |
| `CHierObject::Init` | 800d0578 | 452 | The [verified implementation](../SceneObjects.md) initializes the root collision volume or attaches a child. The contact list releases its storage only when it owns it. |
| `CHierObject constructor` | 800d0440 | 172 | The attachable base precedes an embedded CSG volume. Two matrix initialization checks and the tail past offset 2704 constrain its layout. |
| `CWorldObject destructor` | 800c473c | 388 | After releasing the world, two RTC file destructors and separate free paths precede observer cleanup. Establish both archive owners. |
| `CCompartment constructor` | 8007062c | 328 | Constructs two collision databases at offsets 64 and 112. The index at 160 starts at −1. The vector tails still need constructor evidence. |

### AI ownership


| Routine | Entry | Target bytes | GR8E69 observations |
| --- | --- | ---: | --- |
| `CAISoldierObject constructor` | 800dd398 | 476 | Builds tactics and threat evaluation before the weapon and movement behaviors. Recover owner back-pointers and the high-level behavior list entries together. |
| `CAISoldierObject destructor` | 800dd574 | 320 | The current behavior at 888 is cleared before reverse member teardown. Polemine, grenade response and coverpoint cleanup come first. |
| `CAIObject destructor` | 800d9bc0 | 212 | Clears targeting and global-list membership before area-path cleanup. The module tables at 752, 160, 560 and 432 are restored during teardown. |

### Weapons and projectiles


| Routine | Entry | Target bytes | GR8E69 observations |
| --- | --- | ---: | --- |
| `CBullet constructor` | 8014cfbc | 180 | The apparent 180-byte size match hides separate observer and game-object tables and a guarded matrix setup. Reconstruct the base before the projectile variants. |
| `CThrownBullet constructor` | 80150924 | 348 | Combines weak node references, a dummy script object, fiber storage and light volumes after the bullet base. |
| `CProjectileBullet constructor` | 8014d31c | 220 | The weak node references start at 204 and 228. Local and world fibers receive tables at 272 and 352. This path sets the word at 68 to one. |
| `CWeapon constructor` | 8014b2f8 | 252 | Builds a static-object base and embeds a dummy script object at 884 with a weak node at 904. Recover these owners before filling the numeric defaults. |
| `CThrownObject constructor` | 800cec9c | 236 | Uses the same pattern as the weapon at different offsets. The dummy object starts at 856 and the weak node at 876. |

### Rendering and restart


| Routine | Entry | Target bytes | GR8E69 observations |
| --- | --- | ---: | --- |
| `CSprite::DrawPolyNoTex` | 8005e2d4 | 476 | Checks the EAGL volatile buffer against a vertex-count reservation. Primitive 5 alternates between the two ends of a 24-byte vertex array and submits the middle vertex when needed. Confirm the draw and buffer views. |
| `CStaticMesh destructor` | 8019ee0c | 388 | The table sits at offset 24. Two virtual deletion paths and three direct deallocations make the small Frontline destructor insufficient to infer ownership. |
| `CStaticAnimMesh destructor` | 8019f780 | 240 | Releases owned elements and an array before calling the static mesh destructor. Verify vector deletion and base lifetime together. |
| `RestartGame` | 80059f34 | 372 | Builds the loading-screen name, releases memory-card state and reads the disc stub before core shutdown and module transfer. Preserve the loader and disc API contracts. |

## Behavior checks

The optional Unicorn fixture in `tests/test_frontline_mid.py` compares the
original and compiled PowerPC code in 41 cases across all ten partials and
the exact thread interpreter. Cases include all three largest-diagonal paths,
frustum rejection and boundary contact, reverse animation, shared co-op and
multiplayer settings, and nested interpreter state restoration. External
callees are stubbed. These checks do not cover a running game.
