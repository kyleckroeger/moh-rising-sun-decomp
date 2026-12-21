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
the pair. Five initializers consist of an empty return, with a caller and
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

The `g_frameDel` entry at `0x8016ca78` and its constructor-table slot at
`0x80295ac4` are linked. The local initializer at `0x8016c710` remains a
comparison. Its instruction scheduling and register choices differ. It
constructs the animation, bullet and weapon factories, then the scene,
camera, primary viewport and seven multiplayer views. The primary view is
640 by 448. Each multiplayer view starts at zero size. All eight initialize
the words at +0x60 and +0x64 to zero and one respectively.

The reconstruction reuses the [camera initialization](Camera.md) from
the player and screen work. The PowerPC test compares the resulting
camera and viewport storage with the original using stubbed factory,
scene and matrix calls. The view dimensions come from this initializer
and may change during a level.

## Card tasks, sound events and save slots

Three more AI-assisted startup pairs use the same local-file convention, each
verified with its four-byte constructor-table slot.

| Original file and index | Initializer | Wrapper | Code bytes | Constructor slot |
| --- | --- | --- | ---: | --- |
| `gc_interface.cpp` 2916 | `0x8020e0ac` | `0x8020ea60` | 2,452 | `0x80295bb8` |
| `Moh3SoundEvent.cpp` 1427 | `0x80166e54` | `0x80167984` | 2,200 | `0x80295ab8` |
| `handlerSaveSlotBase.cpp` 1924 | `0x8019a82c` | `0x8019aa30` | 544 | `0x80295adc` |

The [GameCube interface](../src/startup/startup_gc_interface.cpp) follows the
existing [card profile](Memory.md). It initializes the small-data default card,
block calculator, timer, manager, find result, 23 task objects and final message.
The [startup view](../include/game/RealmcStartup.h) names task storage after the
symbols in the target. It distinguishes tasks by their card operations, IDs and
initialized tails. The field names and shared constructor shapes are inferred.
The compiler emits the table changes as each base or derived constructor runs.
Destruction reinstalls the two message tables and the calculator's base table.

The [sound initializer](../src/startup/startup_Moh3SoundEvent.cpp) constructs
the vocal manager, reserves 64 vehicle events, constructs both sound-entry
pools, sets up the script, weapon, ambience and vehicle lists and clears 32
pairs of vocal words. It shares the 28-byte allocator label with
`moh_init_script`. Its eight-byte event default pool starts at `0x802ab6f0`.
The two common inline sound-event constructors now clear the three parameter
words with a forward index. All previously exact parameter constructors and
the whiz-by initializer were rechecked. The vocal pair members' roles and the
old ambience list's element meaning are provisional.

The [save-slot initializer](../src/startup/startup_handlerSaveSlotBase.cpp)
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
