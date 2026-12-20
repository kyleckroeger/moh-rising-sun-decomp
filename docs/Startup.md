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
