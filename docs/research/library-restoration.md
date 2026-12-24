# Virtual memory and fatal error handling

The initial AI-assisted C reconstructions added 53 complete functions and 6,812
executable bytes to the restored library category. The evidence is the local
GR8E69 executable. Matched code and data establish compatible compiler output.
Historical compiler versions, local variable names and source spelling remain
uncertain.

## Virtual memory

The original source file records identify `VM.c`, `VMPageReplacement.c`,
`VMMapping.c` and `VMBase.c`. The implementation and private declarations
in [src/dolphin/vm](../../src/dolphin/vm) were reconstructed directly from
those functions and their callers. The eight manifests use the same flags as
OSFatalScreen with CodeWarrior `GC/2.6` from the pinned compiler archive.
The generated stack frames, callback calls and register save helpers match
the target. Existing SDK headers retain their [notices](../../src/dolphin/NOTICE).

| Units | Functions | Code bytes | Evidence |
| --- | ---: | ---: | --- |
| VM | 9 | 1,060 | Arena allocation, page transfers, ARAM interrupt state and timed swap callback |
| VMPageReplacement | 7 | 812 | Policy selector, page cursor, free-page state and lock checks |
| VMMapping and VMReverseLUT | 7 | 612 | Mapping cursor, dirty bit, allocation checks and reverse table setup |
| VMBase and VMTables | 23 | 1,832 | Alignment, page-table entries, address conversion and page locks |
| VMDSI and VMISI | 2 | 188 | Temporary context and separate data and instruction fault addresses |

The page size is 4 KiB. The mapping lookup uses 13 page bits and the high
bit of each forward entry marks a saved ARAM copy. A separate page table
groups eight entries under each 10-bit group index. Its inverse translation
reconstructs the page address in the range beginning at `0x7e000000`.
The software dirty bit differs from the processor's change bit in that table.

The page replacement loop preserves the original comparison of the saved
cursor with the current cursor before incrementing it. The mapping cursor
has file-local storage here. Its original compiler suffix indicates a
function-local static. Both have the same verified name stem, binding,
address and size. Fragments refer to private storage through scoped externals.
The later [forward LUT allocator](../Dolphin.md#audio-frame-viewport-hid0-and-forward-mapping)
now verifies alongside the reverse allocator.

## Exception vectors and page tables

Eleven more functions in `VMBase.c` account for **1,496 verified code bytes** under
the same CodeWarrior GC 2.6 profile. Their names and the register storage
symbols come from GR8E69. The source split and local variable names are inferred.
AI assistance was used for the source, register analysis and tests.

| Operation | Functions | Code bytes | Evidence |
| --- | ---: | ---: | --- |
| TLB invalidation | 2 | 104 | A single page selects bits 12–17. The full loop visits all 64 indices in 4 KiB steps. |
| Segment and page-table registers | 3 | 224 | Setup saves SR7 and SDR1. The table address preserves the low half of SDR1. Restore requires `g_baseInitialized == TRUE`. |
| Vector installation | 1 | 380 | Each vector, displaced instruction and return branch is written and flushed separately. |
| Vector restoration | 1 | 144 | Restores the displaced words only when `g_baseInitialized == TRUE`. |
| DSI and ISI entry and service preparation | 4 | 644 | The fault address comes from DAR for DSI and SRR0 for ISI. The two preparation routines save the remaining registers before entering the existing C services. |

CodeWarrior generates the TLB loop, register value calculations, calls, and
vector writes from C. Inline hardware operations access registers and cache
instructions. [VMSetSDR1.c](../../src/dolphin/vm/VMSetSDR1.c) uses two
`rfi` transitions through named labels in a single frameless routine. The
first runs without translation, the second returns to the cached address.
The two labels carry no separate code credit.

The [shared exception entry](../../src/dolphin/vm/VMFault.inc) runs before
a C stack is available. Its context save adapts the repository's
[OS exception vector](../../src/dolphin/os/OSExceptionVector.c) from
[dolsdk2004](../../config/GR8E69/dolphin-source.json). The preparation
routines use the existing SDK `OS_EXCEPTION_SAVE_GPRS` macro. The address
filter, status tests, fallback and virtual handoffs follow the two original
VM handlers. The spelling of the historical assembly is unknown.

A missing translation in the half-open interval `[0x7e000000, 0x80000000)`
goes to the VM service. Otherwise the handler restores the interrupted
registers and executes the displaced instruction followed by a branch to
the next vector word. The installer writes these words into the two named
slots at the end of each handler. All four slots count within their owners.

[VMRestoreVectors.c](../../src/dolphin/vm/VMRestoreVectors.c) matches
all 144 bytes at `0x80262680` under the existing `VMDSI` profile.
The data fault path loads the saved instruction with a displacement.
The instruction fault path constructs its address before the load.
An inline one-word copy for DSI and a direct store for ISI reproduce
both sequences and the argument order at the first cache flush. The
helper boundaries are inferred. Each restored word is flushed, followed
by synchronization and instruction cache invalidation.

## Fatal errors

The [OS and DVD changes](../../config/GR8E69/dolphin-source.json) adapt
`src/os/OSFatal.c` and `src/dvd/dvdFatal.c` from doldecomp/dolsdk2004 at
`2328b4164b1a98422a2255d83ce9a5a7548990cc`. OSFatalScreen gains the
2,008-byte pair OSFatal and Halt. Relative to the reference, GR8E69 sets
arena low to `0x81200000`, waits for EXI in Halt, sizes the font buffer
by encoding, and omits the retrace callback resets. The three DVD routines
add 300 bytes. Their localized messages and language table stay external.
The units retain the existing unsigned and signed character profiles,
respectively, under `GC/1.2.5n`.

## Checks

The normal source build verifies the complete native functions and allocated
sections. [Isolated PowerPC checks](../../tests/test_vm_library.py) cover
mapping, lock handling, replacement and translation with synthetic memory.
[Exception fixtures](../../tests/test_vm_vectors.py) run both paths against
synthetic context buffers, including boundary addresses, missing-page flags,
cache operation order, displaced instructions and conditional restoration.
They model privileged operations. Hardware DMA, actual faults and gameplay
remain untested.
