# Virtual memory and fatal error handling

These AI-assisted C reconstructions add 53 complete functions and 6,812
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
now verifies alongside the reverse allocator. Assembly-level TLB operations
and exception entry code remain in original context.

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
They do not exercise hardware DMA, exception entry or game runtime behavior.
