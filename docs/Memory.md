# sys_memory.cpp: allocation operators

Four game allocation operators are reconstructed in `src/sys_memory.cpp`:
**192 code bytes and 32 read-only data bytes**. Only code earns progress credit.
AI assistance was used for reconstruction and verification.

| C++ operation | Original symbol | Address | Code bytes |
| --- | --- | --- | ---: |
| `operator new` | `__builtin_new` | `0x801a8910` | 64 |
| `operator new[]` | `__builtin_vec_new` | `0x801a8950` | 64 |
| `operator delete` | `__builtin_delete` | `0x801a8990` | 32 |
| `operator delete[]` | `__builtin_vec_delete` | `0x801a89b0` | 32 |

The `sys_memory.cpp` file record and its local compiler marker precede the
`configfile.cpp` marker at `0x801a89d0`. These global functions fall within that
adjacent-marker interval; file association is therefore inferred. Their names,
addresses and sizes are direct symbol evidence. This is a fragment of the original
unit; the allocator implementation remains original context.

## Behavior and dependencies

Both allocation operators read the four-byte global `g_memLabel` at `0x802c7dc0`.
If it is null, they use their respective strings, `operator new` and
`operator new[]`. The original instructions establish both string addresses;
the complete compiled `.rodata` block, including alignment padding, matches
`[0x802b77e8, 0x802b7808)`. The strings are neither guessed labels nor arbitrary
copies selected elsewhere in the executable.

They call `DWI_alloc` at `0x801a8670` with the selected label, requested size and
the value **1024**. The third argument is named `flags` descriptively; its complete
semantics are not recovered, and it is not claimed to mean alignment. `DWI_alloc`
is declared with two integer parameters, consistent with its calls to the local
`allocSmall__FPCcii`. Passing the unsigned allocation size preserves the target
compiler's observed 32-bit argument bits; this does not establish portable
behavior for every size.

Both deletion operators call [`DWI_free`](../src/sys_memory.cpp) at `0x801a8894` and ignore its result.
That routine returns 1 when the small-block allocator frees the pointer and otherwise
returns the result of `MEM_free`. The wrappers add no null check, exception,
new-handler loop, or replacement failure behavior. `g_memLabel` remains externally
owned data. Its declaration as a pointer to const characters reflects its use;
the original typedef and const spelling are unknown.

The [dependency scan](Dependencies.md) finds **424 distinct unfinished caller
ranges** across these four operators. Many container instantiations use this
path. Reconstructing these small wrappers establishes a useful allocation
boundary; it does not reconstruct their callers or the underlying heap.

## Verification

ProDG 3.8.1 with `-O2 -G0` compiles ordinary C++ operator definitions to the
original SN/GCC symbol names. The manifest checks all four function ranges,
bindings, external definitions and both generated sections. All 192 code bytes
and 32 data bytes match. No code/data is discarded or patched.

The complete analysis-image comparison includes this fragment. The original
compiler release is still unconfirmed, and runtime/emulator behavior has not
been tested. Use `python3 tools/reconstruct.py` and the validation suite for
extensions; follow [Progress.md](Progress.md) before updating coverage.

## MemStack lifecycle

`src/memory/sys_memstack.cpp` independently reconstructs two further game functions
with Codex assistance: the constructor at `0x801acbe8` (**80 bytes**) and destructor
at `0x801acc38` (**76 bytes**). The complete 36-byte diagnostic pool at `0x802b83c0`
contains `source/system/sys_memstack.cpp:7`, its terminator and alignment. All
156 code bytes and 36 data bytes match under ProDG 3.8.1 with
`-O2 -G0 -fno-exceptions -fno-implicit-templates`; only code earns progress credit.
No code from another game is imported.

`MemStack.h` gives the target object three words: a buffer pointer at zero,
a current pointer at `+4`, and signed capacity at `+8`. The constructor's stores,
the original `Alloc(int, int)` reads, and the twelve-byte object allocations in
the [script startup callers](Script.md#startup-allocation-and-system-state)
independently agree on this representation. Names are descriptive; no historical
inheritance or virtual methods are invented.

Construction requests exactly the supplied size from `DWI_alloc` with flag 1024
and the diagnostic above, stores the result in both pointers and records the
capacity. It does not initialize buffer contents or handle a null result.
Destruction calls array deletion on the buffer. The compiler's complete deleting
destructor also calls ordinary object deletion when its hidden delete flag
requires it; that code is included in the verified function range.

The inline labelled object-allocation operator supplies the existing DWI boundary
for the startup callers. It is not claimed to be the original spelling or a
separate recovered function. The heap implementations and all global stack
pointers remain original dependencies.

The [MemStack allocation routine](../src/memory/sys_memstack.cpp)
at `0x801acc84` advances the cursor to the next aligned address only if
the current one is misaligned. A signed difference checks capacity.
An exact fit succeeds and overflow leaves the cursor unchanged. The
32-bit address arithmetic follows the GameCube target. No validation of
negative sizes or non-power-of-two alignments is added. Computing
the end address separately for the aligned and misaligned paths matches
all 68 code bytes. The [PowerPC tests](../tests/test_base_destructors.py)
check aligned and misaligned cursors, exact fit, zero size and overflow.

The build verifies the complete image, all generated sections and
unchanged prior units separately. Integrated host
checks exercise construction, buffer deletion, null buffer results and startup
stack replacement with host-sized allocation fixtures; they do not validate
target pointer sizes, destructor flags or game runtime.

## Memory-card driver

`Realmc::GCDriver` (`gc_driver.cpp`) wraps the Dolphin card library: each card call repeats while it
returns busy, with `THREAD_yield(1)` between tries, and `ConvertCardResult` maps card results to the
library's result codes. `Realmc::MEMCARD_SECTOR_SIZE`, `mMounted` and `mIsCardPresent` are small-data
statics, so these units use `-G8 -fno-strength-reduce`. The driver holds three 228-byte file descriptors
from `+8`, the sector size at `+0x2b4`, the config at `+0x2b8`, the card's work area at `+0x2bc` and a sector
buffer at `+0x2c0`. A written file starts with a 4-byte size, a 32-byte title and comment, banner and icon
images and a trailing additive checksum over the signed bytes, which `WriteHeaderData` writes. Member
names, including those of `FileInfo` and `GcFileDescriptor`, are inferred from use; `CARDStatView` and the
`CARDSetIcon*` macros follow the SDK's `card.h`, whose headers do not build under ProDG here. The [card-task batch](research/card-tasks.md)
first measured `WriteFile`, `NGCSportsBioCreate` and `VerifyHeaderChecksum`; the [library follow-up](research/library-partials.md)
matches all three.
The [driver/localization follow-up](research/card-support.md) adds exact `FindFirst`/`FindNext`
and first measured construction, destruction and `OpenFile`, which now match.

`Realmc::GCInterface` (`gc_interface.cpp`) owns the driver and a thread, `GCMCThread`, that dispatches the
current task to its `UpdateTask*` function under `mMutex` and publishes `mTaskMsg` through `mpNewTaskMsg`. Its
state is static members named by the symbol table, also `-G8`. The small-data members are `mReadFailed` through
`mpNewTaskMsg`. The member names of `GCMessage`, `MessageTimer` and `TaskManager`, and `GCMessage::Reset`, are
inferred; the code writes `Clear`'s fields inline where the constructor calls `Clear` out of line.
The [interface lifecycle follow-up](research/card-interface-lifecycle.md) adds the constructor
(since matched) and exact `GetMessage` with its static object and cleanup callback.
The file-level static initializer remains original.

Public calls (`public.cpp`) take `mMutex`, set up a static task and hand it to its manager's
`StartTask`. Verified: the task's fields from `GcTask::Init` and each class's `Clear`, `TaskManager`'s stack, the file
descriptors' `Clear` and `Init`. Inferred: member names, and the names of the task classes without a table of their
own, such as `TaskOpen` and `TaskTransfer`. The [card-task notes](research/card-tasks.md) cover the matching
`TrcSingletonAssert`, `EndTask` and public TRC card queries.
The [driver/localization follow-up](research/card-support.md) adds exact wide `GetCardName`
wrappers and `GCMessage`, `BlockCalculator` and `DeviceDriver` base destructors,
plus the partial derived `BlockCalculatorImp` destructor.
The [interface lifecycle follow-up](research/card-interface-lifecycle.md) adds exact
`BaseInterface` destruction and its complete table; unowned derived interface tables
remain original dependencies.

## Realmc headers and files

The library has one definition of each class, in four headers:

| Header | Holds |
| --- | --- |
| [Realmc.h](../include/game/Realmc.h) | What the game sees: `CardID`, `FileInfo`, `StartGameInfo`, `Message`, `Locale`, `BlockCalculator`, `BaseInterface` and `Interface` |
| [RealmcInterfaceImp.h](../include/game/RealmcInterfaceImp.h) | `InterfaceImp`, the allocators and the system calls |
| [RealmcGCDriver.h](../include/game/RealmcGCDriver.h) | The card library, the file descriptors, `GCDriver` and `BlockCalculatorImp` |
| [RealmcGCInterface.h](../include/game/RealmcGCInterface.h) | `GCMessage`, the tasks and `GCInterface` |

The split follows the string pools: `gc_interface.cpp`, `public.cpp`, `trctasks.cpp`, `tasks.cpp` and
`gc_driver.cpp` each repeat the signatures `s` to `ssddsdd` of the inline message helpers, and the library's other
files and `MemoryCardGC.cpp` have none. The header names are ours.

The FILE symbols place `UpdateTaskTrc*` in `trctasks.cpp`, `UpdateTask*` and `Find` in `tasks.cpp`, and
`InterfaceImp` in `interfaceimp.cpp`. The functions at `0x80294f2c-0x80295954` are weak copies of in-class
functions, in link order: from `gc_interface.cpp` up to `TrcSingletonAssert`, then two from `trctasks.cpp`, five from
`gc_driver.cpp` and one from `interfaceimp.cpp`. That `Interface` stands between `BaseInterface` and `InterfaceImp`
and declares `Mount`, `Unmount` and `ClearTask` is inferred: `BaseInterface`'s table lacks those three slots.

## Realmc allocation callbacks and card tasks

The [card-task batch](research/card-tasks.md) reconstructs the eight Realmc
allocation-vector setters/dispatch wrappers exactly, together with the block
calculator and several task-completion handlers. Their private callback slots
remain original data with scoped symbol evidence. Larger card operations are
maintained as measured partial source; the topic document separates that source
from linked coverage and records the isolated PowerPC checks.

## EA memory class queries

The AI-assisted reconstruction uses the established EA memory profile and the
GR8E69 call sites in the movie heap and script initialization code.
`MEMCLASS_getfree` at `0x8020ce00` scans slots 2 through 63 and returns 64
when none are available. `MEM_largestunused` at `0x8020ce3c` selects the
default class for zero flags, masks the index to six bits, and reads the
largest free block's size at offset 4. A missing block gives zero.
`MEM_name` at `0x8020d7cc` returns a null name to the free hook.
The [isolated checks](../tests/test_ea_audio_runtime.py) exercise the slot
bounds and default and explicit class selection, with `FREE_findlargest`
stubbed. These three additions account for 60, 88 and 8 matching code bytes.

## Pool reset, clock and card startup

The [mallocinit implementation](../src/memory/MallocInit.cpp) at `0x801acddc`
uses the same profile as `SetupVM`. It samples both arena bounds, starts
the OS and devices and initializes five pools with elements of 1, 2, 4,
8 and 16 words. The free bitmap follows each allocation's element area.
All five counts are multiples of 32, so rounding for other sizes is unknown.

The 84-byte `MEM_initadr` wrapper forwards the return value of
`MEMCLASS_create`. Its inferred integer result matches the call pattern in
Frontline. Using that signature reproduces the arena argument moves even
though `mallocinit` ignores the result.

The inline helper takes a byte-size exponent and converts it to words with
a one-word minimum. This inferred convention gives the original third-pool
instruction order. All 572 code bytes, the 32-byte allocation label and the
120-byte pool array now link in the verified build.
[PowerPC fixtures](../tests/test_runtime_completion.py) check the arena call
and result, initialization order, allocations, fill lengths, bitmap positions
and reset calls with platform services stubbed.

The exact `MemPool::Reset` at `0x80291b24` fills the free bitmap with one
bits using four bytes per word, then clears the used count at +16. Its
24-byte record is shared with the DWI allocator. `SetupVM` reserves 256 KiB
of main memory and passes the upper ARAM range computed from two reads of
`ARGetBaseAddress` to the VM library. `Timestamp::Now` uses the SDK's
40-byte calendar and converts the zero-based month to a one-based value.

`CMemoryCard::Alloc` returns a reference-bearing handle to the 164-byte
GameCube instance. Its constructor initializes the 76-byte start record and
48-byte file record separately, leaves the descriptor at +156 alone,
installs the allocation callbacks, connects the device interface and supplies
the TRC text database. The constructor sets the global game code using
the same SKU cases as the disc swap. The base scan wrappers now call the
actual scan overrides in slots 11 and 12. The [card-start tests](../tests/test_save_popups.py)
exercise the promoted IssueStart unit against synthetic block counts and
adjusted interface pointers. [Runtime fixtures](../tests/test_runtime_initialization.py)
check bitmap bounds, multiplayer reset, weapon selection and TAR defaults.
