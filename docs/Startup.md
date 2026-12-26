# File initialization on GR8E69

The [startup fragments](../src/startup/) reconstruct file-local C++ initialization
from the GameCube executable. The first group covers 68 files and 136 functions
with 9,032 executable bytes. The 68 constructor-table pointers and 424 bytes of
constants are separately verified data. AI assisted the reconstruction,
compiler experiments and tests.

## File scope and entry points

The original ELF repeats the local symbol
`__static_initialization_and_destruction_0` in many file records. Each
`_GLOBAL_.I.*` wrapper passes construction mode 1 and priority 65535 to the
initializer under its own record. The suffix comes from the original unit and
can name a different function or data object in that file. Each four-byte
`.ctors` slot points at the corresponding wrapper.

[StaticInitialization.h](../include/game/StaticInitialization.h) expresses
that calling convention directly in C++. Symbol labels preserve the original
spellings. The compiler emits the call, the pointer relocation and both
functions. These are reconstructions of the compiler-generated entry points.
They do not establish the original C++ declarations or file boundaries.

A pair occupies one fragment where the functions are adjacent. For the
other 30 pairs, intervening code belongs to separate ranges. The file ending
in `Entry.cpp` then binds its initializer through a private external with the
same file name, ELF file index and address. The two manifests together own
the pair. For `device.cpp` (file index 2608) the local initializer lives
alongside the methods in the [device unit](../src/eagl/eagl_device_init.cpp).
The wrapper still calls it at `0x801db004`. Five initializers consist of an empty return, with a caller and
table entry in each case. The RCMP system and EAGL font state also retain
their observed destruction paths.

## Evidence and limits

- The [character pools](Animation.md) read each file's private size, pass
  its label and construct the allocator in its own named storage. The
  anonymous namespace suffixes come from GR8E69.
- The [script built-ins](Script.md#scheduled-checks-and-gameplay-messages)
  construct eleven schedulers followed by one popup. The save popup hashes
  twenty label strings in order. The input, game and shell constructors
  remain separate calls.
- The [STLport profile](STLport.md) supplies the map, vector and list
  constructors. [StartupStorage](../include/game/StartupStorage.h) models
  placement in an existing, non-null slot. The declarations follow the
  container uses and emitted instantiations. The loader and skeleton
  string keys use an empty comparator for initialization. No comparison
  runs here, so initialization alone cannot establish ordering behavior.
- Frontend list construction installs the FEMinList table. The EAGL
  verbosity controls reproduce the three observed word stores. Their
  field names are provisional. The texture generator uses the same
  defaults as the [TAR reset path](Rendering.md).
- External storage stays in its original location. Byte arrays describe
  the widths of named symbols where a call only needs the address.
  Constructor and destructor declarations in those fragments describe
  the calls, including the destruction mode when present. They do not
  imply recovered class layouts or source-level return types.

[Tests](../tests/test_static_initialization.py) check file pairing, table
pointers, the priority and mode guards, allocator arguments, schedule order,
empty tree sentinels and hash destinations. The optional PowerPC fixtures
stub allocation, hashing and external constructors. They do not boot the game
or establish runtime behavior beyond the tested paths.

## Operation registry and other startup paths

Seven more pairs add 2,384 executable bytes. The operation registry at
`0x8008d24c` installs 16 restoration tables. Each registration clears a
temporary of the observed size, installs the type's virtual table via the
same empty `NoInit` constructor used by the
[operation fragments](Animation.md#restoring-serialized-operations), calls
the virtual class-name method and registers the result. The temporary
storage only serves this lookup. No persistent object is inferred from it.

The search pool constructs 1,228 nodes at a stride of 64 bytes before
linking them. The private BSS symbol at `0x80309c10` spans exactly 78,592
bytes. The unit owns aligned storage and constructs each node in place,
so no second constructor loop runs. The loader creates five symbol pools and destroys their
three owners in reverse order in teardown mode. The other four pairs
initialize the font reference vector, mesh particle list and quaternion,
bot cover point and viewport defaults. The bot unit uses the observed
variadic call convention for clearing the cover point.

The PowerPC tests check all 16 virtual class names, sizes and registration
targets. They also check the address of every node constructor call and
the final pool link. Memory clearing, registration and pool callbacks are
stubbed in those fixtures.

## Input, camera, fade and particle setup

Six more file-local pairs account for 940 executable bytes, six constructor
pointers and 44 bytes of constants. The functions use the existing ProDG
3.8.1 startup profile. AI assisted reconstruction and testing.

* The input initializer fills eight direction pairs clockwise from up and five
  pass offsets. The diagonal is the stored float nearest 0.70711. The offsets
  use 640 horizontally and 480 vertically.
* The camera starts at (0, 0, 0, 1). The world-to-camera matrix takes slot
  zero after the conditional matrix class initialization.
* The three fade colors have alpha 255 and equal RGB channels of 0, 255 and
  128. The signed byte view reproduces the stores. The original member
  declarations are unknown.
* The particle manager constructor receives the file's one-byte singleton
  address. The particle definition map then allocates a 24-byte sentinel
  using the [STLport profile](STLport.md). The map key and value types agree
  with the unsigned-key particle definition tree instantiations.
* The only work in the guarded bodies in `bsutil.cpp` and `MallocInit.cpp`
  is a counted loop of four and five iterations respectively. Neither loop
  calls anything or touches memory. The source of the empty loops is unknown.

The [startup tests](../tests/test_static_initialization.py) check the stored
vectors, offsets, colors, matrix guard, constructor order and tree links.
Allocation, manager construction and matrix services are stubbed.

## Procedural particle startup

The `particlesystem.cpp` file record identifies the initializer at 0x8006415c
and the wrapper at 0x800643d8. Its constructor slot is at 0x802959c0.
The routine constructs the textured draw helper, clears the five pool fields,
constructs four dynamic models and sets seven fourth components in the
272-byte initialization record. It also clears two 16-bit values and checks
matrix initialization. The grouping of the seven vectors remains inferred.

The four 32-byte records at `_15CParticleSystem.m_PVerts` have the same
position and texture coordinates used by [the renderer](research/particle-drawing.md).
The four calls to `memset` use the variadic calling convention seen in
the cover point initializer. A local declaration binds the same symbol
without changing the C library header. The paired PowerPC test checks
the skipped priority and teardown paths, constructor order, clearing
and all four texture-coordinate pairs.

## Main loop camera and viewports

The [main loop unit](../src/game/mainloop.cpp) reproduces the
872-byte initializer at `0x8016c710`, its 44-byte entry at `0x8016ca78`
and the constructor-table slot at `0x80295ac4`. The entry was already
linked separately. Only the initializer adds code coverage.

The global declarations construct the animation, bullet and weapon
factories, then the scene, camera, primary viewport and seven multiplayer
views. File-scope array initialization preserves the original order of
the final viewport stores. The primary view starts at 640 by 448 and
the multiplayer views start at zero size. All eight set the words at
+0x60 and +0x64 to zero and one respectively.

The unit owns the four-byte `g_frameDel` initial value of 1.0 and 2,448
bytes of zero-initialized storage starting at `0x803e6bb0`. The factory
declarations describe only the constructor calls and measured sizes.
Placement construction in the original scene and [camera](Camera.md)
slots avoids adding destructor registration. The camera constructor view
covers only part of its 704-byte allocation. These are inferred source
choices. The symbol sizes and initialization order come from GR8E69.

The [PowerPC test](../tests/test_static_initialization.py) checks all
eight global symbols, the priority guards and the constructor-table
entry. It compares the resulting camera and viewport storage with the
original using stubbed factory, scene and matrix calls. View dimensions
may change during a level.

## Card tasks, sound events and save slots

Three more AI-assisted startup pairs use the same local-file convention, each
verified with its four-byte constructor-table slot.

| Original file and index | Initializer | Wrapper | Code bytes | Constructor slot |
| --- | --- | --- | ---: | --- |
| `gc_interface.cpp` 2916 | `0x8020e0ac` | `0x8020ea60` | 2,452 | `0x80295bb8` |
| `Moh3SoundEvent.cpp` 1427 | `0x80166e54` | `0x80167984` | 2,200 | `0x80295ab8` |
| `handlerSaveSlotBase.cpp` 1924 | `0x8019a82c` | `0x8019aa30` | 544 | `0x80295adc` |

The [GameCube interface](../src/memorycard/gc_interface.cpp) follows the
existing [card profile](Memory.md). It initializes the small-data default card,
block calculator, timer, manager, find result, 23 task objects and final message.
The [library header](../include/game/RealmcGCInterface.h) names task storage after the
symbols in the target. It distinguishes tasks by their card operations, IDs and
initialized tails. The field names and shared constructor shapes are inferred.
The compiler emits the table changes as each base or derived constructor runs.
Destruction reinstalls the two message tables and the calculator's base table.

The [sound initializer](../src/sound/Moh3SoundEvent.cpp) constructs
the vocal manager, reserves 64 vehicle events, constructs both sound-entry
pools, sets up the script, weapon, ambience and vehicle lists and clears 32
pairs of vocal words. Its eight-byte event default pool starts at `0x802ab6f0`; the
default constructors that the linker dropped left ten more such pairs after it.
The two common inline sound-event constructors now clear the three parameter
words with a forward index. All previously exact parameter constructors and
the whiz-by initializer were rechecked. The vocal pair members' roles and the
old ambience list's element meaning are provisional.

The [save-slot initializer](../src/frontend/handlerSaveSlotBase.cpp)
hashes 18 labels from the 156-byte pool at `0x802b52f8`. Five individual
hashes are stored for each slot family. Each index array contains just
the first four, excluding `Slot4` and `DMSlot4`. The remaining eight labels
cover slot metadata, button input and package push.

[Isolated checks](../tests/test_static_initialization.py) exercise the new
priority guards, manager/task links, list sentinels, vehicle pool allocation
and slot hash indices.
The tests stub event copies, external constructors and allocation.

## Sound, popup queue and memory-card records

The sound initializer at `0x801593bc` constructs the manager and ambient
event, writes white, yellow and green subtitle colors at alpha 128 and
zeros the ambient source position. The popup handler at `0x8017be08`
constructs the subtitle queue. The memory-card initializer at `0x801a6de0`
clears the icon count and both image pointers. Registration wrappers and
their `.ctors` words are checked separately where other code intervenes.

## Search node free list

The out-of-line `CAreaSearchNodePoolInit::Init` at `0x80283af8` links each
node to its predecessor and clears the path pointer and open flag. The
last node becomes the head. An empty pool clears the head. The startup
fragment, reset path and separate initializer share one declaration.
[PowerPC tests](../tests/test_runtime_fragments.py) check the entire
free list, including the full 1,228-node pool.

## Scene, character and collision startup

The twelve pairs below reproduce 3,024 bytes of GR8E69 code and twelve
constructor-table words. Each initializer is scoped to its own ELF file
record. The six pairs with intervening code have separate entry units.
The fragments use the existing ProDG 3.8.1 profile with
`-O2 -G0 -fno-exceptions -fno-implicit-templates`. AI assisted the source,
compiler experiments and tests.

| File record | Initializer | Entry | Initialization work |
| --- | --- | --- | --- |
| compartment.cpp 517 | `0x80072c08` | `0x80072de0` | Global compartment, three node registrations, light cache and projector array |
| State.cpp 592 | `0x800856e4` | `0x80085754` | Character state map |
| BotMan.cpp 670 | `0x8009235c` | `0x80092400` | Bot manager and seven soldier script objects |
| Soldier_object.cpp 875 | `0x800c2de8` | `0x800c31c0` | Three skeleton partitions, textured draw helper and 32 lip-sync links |
| world_object.cpp 896 | `0x800c6b30` | `0x800c6c3c` | Four compartment slots and their free list |
| alarm.cpp 964 | `0x800d8434` | `0x800d84a4` | Alarm list sentinel |
| GrenadeResponseBehavior.cpp 1079 | `0x800f101c` | `0x800f1108` | Active grenade and responding AI list sentinels |
| objcreate.cpp 1242 | `0x8012b940` | `0x8012ba34` | Two empty iterations, dump container and player script |
| draw_context.cpp 1271 | `0x8012f480` | `0x8012f590` | Global colors, model-view matrix binding and draw objects |
| light.cpp 1286 | `0x80131670` | `0x8013172c` | Animated light manager and object light defaults |
| projector.cpp 1298 | `0x80133464` | `0x80133564` | Matrix class guard, empty projector pool and definition map |
| collision.cpp 1307 | `0x801368d0` | `0x801369e0` | 300 contacts and their free list |

The six named BSS objects owned by these fragments are `g_GlobalCpt`
(304 bytes), `eagl_draw_tex` (220), `g_cmpStorage` (1,216),
`g_AnimLightManager` (108), `g_ProjectorSystemsDefs` (16) and
`g_aClsnContacts` (14,400). Their addresses and extents are checked
against the original symbols. The shared allocation label at `0x802a018c`
belongs to `world_object.cpp`. The 36-byte model-view lookup string
pool at `0x802a7838` belongs to `draw_context`. Both consumers
recompile and verify their full pools using the respective owner's profile.

[StartupPool](../include/game/StartupPool.h) captures the common 20-byte
header and reverse link construction. A previous owned allocation is freed
before the supplied buffer is installed. The first word of each constructed
slot becomes its free link. The observed compartment stride is 304; the last
word of the class is not used by any known code. Each 48-byte contact starts with two
vectors whose fourth components are set to one. The two startup paths use
their own fixed buffers. The fallback allocation branch remains in the
code and is untested here.

The compartment registers the 72-byte partition node and two 80-byte
derivatives through the same temporary-object lookup as the operation
registry. The empty vector constructor in [`CLightCache`](../src/geometry/compartment.cpp)
reproduces the observed 16-iteration loop before each block reset. Four
544-byte slots follow the standalone block. The final stores give
`g_Scale` three 256s and a fourth component of one, then bind 32
four-byte slots in `g_ProjectorMem`. They presumably held projectors: the file's first
global was `CCompartment::ms_pProjector`.
The separate light initializer zeros three directions and the RGB
channels of all four colors, leaving alpha untouched.

The state map's `StringCompare` name comes from the tree instantiations.
Its empty comparator view models the sentinel setup only. No ordering
operation runs here. The weak link arrays are constructed as groups so
each observer link points back to its owner without an allocation header.
The two empty iterations in `objcreate.cpp` come from its array of two
allocators, whose constructor is empty.
The active grenade's three argument words have no defined default in this
path.

[PowerPC checks](../tests/test_scene_startup.py) exercise the constructor
table, mode and priority guards, registration order, all pool links,
previous ownership, list and tree sentinels, observer links, color stores
and the matrix lookup. They run the original and source-built functions
with stubbed allocations, engine constructors and registration services.

## Shipping cheat reset

The [main initializer](../src/game/Moh3.cpp) calls
[`CShippingCheats::Reset`](../src/game/Moh3.cpp) on
`g_cheats` after constructing the static screen. The standalone body at
`0x80278dbc` clears thirteen words and a float at +0x10 using the existing
[`CheatsView`](../include/game/GameSettings.h). That accounts for all 56
bytes of the named storage. Flag purposes remain inferred. The 72-byte
function and its four-byte floating zero at `0x802993ec` verify separately.
The [entry point](../config/GR8E69/Moh3.json) places its multiplayer
time scale at `0x802993e8` in a separate four-byte section. The aligned
constant pool ends before the scale, avoiding overlap with the reset's
floating zero.
An [isolated PowerPC test](../tests/test_scene_cleanup.py) starts with
nonzero storage and checks that both neighboring words survive.
