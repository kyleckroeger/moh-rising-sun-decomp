# EAGL frame setup, profiling and material commands

The later [scene and collision follow-up](scene-partials.md) matches `TARConstructor`.
Measurements below are those of the original batch.

This AI-assisted work uses the pinned GR8E69 ELF, including its symbols,
file records, data references and instruction order. The new rendering units
reuse the neighboring ProDG 3.8.1 profile with `-O2 -G0 -fno-exceptions
-fno-implicit-templates`. The file-system options reuse the EA file-system
profile with small data and strength reduction disabled. These are reproducible
build settings. They do not establish the original compiler release.

## Frame buffers and end-of-frame callbacks

`RenderContext::SetupFrameBuffers` at `0x801dbb78` reconstructs 2,040 bytes.
It copies a supplied mode or selects an SDK template for NTSC, PAL or MPAL.
Only PAL omits the 16-line adjustment in the built-in paths. VI overrides apply
after overscan adjustment. The width and height checks retain the diagnostic
strings, source line numbers and original spelling. The external buffer uses
the width rounded up to a multiple of 16 and twice the XFB height in bytes.
It grows on demand and retains excess capacity on a subsequent smaller request.
The one-time branch sets up the FIFO, both volatile buffers, clear color,
callbacks and the one-message queue. Every invocation programs the copy,
pixel format and destination, then waits for two retraces.

The mode copy establishes a 60-byte `GXRenderModeObj` at private offset
`0x40`. The `GXInit` result goes to private offset `0x88`. The function exits
with `r3 = -1`. The main literal pool starts at `0x802bc488` and contains the
aligned double conversion constant at `0x802bc778`. The first 12-byte TV label
at `0x802bc47c` and a separate allocator label at `0x802bc188` are independently
placed and verified. The first label starts four bytes off the double alignment.
The default allocation callback pair at `0x801e8528` forwards to `MEM_allocz`
and `MEM_free`. Its original function pointers at `0x802d2e08` are verified data.

The breakpoint callback either marks draws complete for the retrace callback
or clears the pending token and finishes immediately. Both callbacks share
the `ProcessEndFrame` logic. It releases the GP breakpoint, counts down black
frames, records an unsigned cycle delta and sends the completion message.
All three entry points reload the black-frame countdown before decrementing
and again before testing the result. Its volatile qualifier preserves these
accesses. The previous timestamp and frame delta are volatile as well.
They are shared across callback paths. The qualifiers preserve the load and
store sequence, without implying thread synchronization.

[Device initialization](device-and-queue.md#device-initialization) also
matches, including the four quantization register writes. The separate
debug token comparison still omits the debugger breakpoint.

## Material commands

`EAGLInternal::ProcessPCode` at `0x801e5ae8` reconstructs 1,380 bytes.
The primitive carries an optional command stream at +4 and eight-byte parameter
slots at +8. `DrawArray::SetUpGeoPrim` writes each slot's element count.
The 24 words at PCodeData +80 overlap the named byte-index fields in the
material render methods. The first eight texture flags are set when the
identifier changes. Any pending cleanup runs before the method obtains the
current volatile buffer.

| Opcode | Effect |
| --- | --- |
| 0 | End. Read an optional signed block number and update the reset and fast-list decisions. |
| 2 | Offset one slot by the unaligned word stride times the current variation. Save the first patch for the render method to undo. |
| 3 | Align the cursor, reserve changed streams, then copy and cache them in a second pass. A pair starting with 255 terminates both scans. |
| 4 | Dirty one texture and disable fast display-list reuse. |
| 5 | Reserve aligned ranges from packed halfword counts and byte strides, ending with a zero count. |
| 6 | Reserve aligned ranges from counts at +4 in referenced data, ending with a slot index of 255. |
| 7 | Load the display-list pointer and length from the two unaligned words. |
| 8 | Select eight-bit indices for one GX attribute. |

Other opcodes advance by the original `pcodestride` table. The original
caller must supply valid commands, slot indices and buffer capacity. In
particular the upload byte total is initialized once per interpreter call.
The scratch sizes array fits the 256 bytes between the first stack temporary
and saved condition state. All three reservation paths use one cursor.
Keeping the cursor shared, separating range multiplication from alignment and
checking the absent block first reproduce the target instruction selection.

## Profiler overlay and timings

`ProfilerRegion::DrawRegion` at `0x801e4524` reconstructs 1,852 bytes with
its four formatting strings and sixteen float constants. Pass 0 draws the
background and optional highlighted label backing, then accumulates the
32-sample total. Pass 1 draws either an average bar or 32 vertical lines
in ring-buffer order. Pass 2 draws a percentage and the selected label. A
40-pixel range and a 32-entry history account for the full-scale value of
1,280. The profiler itself includes the unaccounted portion. The position
passed to `AddVertex` is a three-float prefix. The overlay also stores a
fourth component of one. The new colour field at region +268 is used by
both the bar and the lines. The `Plot` helper accepts the draw context
explicitly. This keeps the vertex and renderer references live across the
history loop and matches the original instruction scheduling.

The original timing paths pause the current section, charge the elapsed
cycles to the region and resume the parent as appropriate. The per-frame
operation skips sampling on the first frame, wraps the history index after
32 samples and always clears the region counters. Startup initializes the
two named regions and the root scope. Its shutdown path releases the scope
and removes the regions in reverse order. The initializer clears both history totals
before filling the two sample arrays in parallel. The section operations,
destructor, frame processor and two-mode initializer now match the original,
including the two strings and floating zero in the initializer's literal pool.

The callbacks and profiler share [FrameCycles](../../include/game/EAGLFrameCycles.h).
The target contains eleven inline PowerPC low time-base reads across the eight
functions. For instance, the leaf operations at `0x801e4fec` and `0x801e5018`
read into r0 and r9 respectively. The ProDG 3.8.1 compiler did not recognize
the tested time-base builtins, including `__builtin_ppc_mftb` and
`__builtin_ppc_get_timebase`. One volatile `mftb` with a compiler-selected
output register models the hardware read. Unsigned C++ multiplication by
twelve converts ticks to cycles, with the product and elapsed differences
wrapping modulo 2³². There is no SDK call or manually chosen register.

## Animation and file options

The animation initializer at `0x801ecea8` allocates the default manager and
preserves an existing override. It calls the selected manager's virtual
initializer with the supplied pool size, allocates one byte for the factory,
then registers the bank callbacks. Nothing here establishes additional
factory members. Existing attribution and format limits are in
[Animation.md](../Animation.md) and [NOTICE](../../src/eagl_anim/NOTICE).

Map initialization dispatches to the five established entry points. The
type values 1, 2 and 24 have explicit tests but take the no-work exit.
The raw-state scan uses the field-count parity and key stride from
`RawStateChan`. The forward path reads a following timestamp even for
the final key, so callers need suitable backing storage. The backward
path stores the key pointer and reads the pointer's bits as a float.
The candidate retains that unusual target behavior. A positive timestamp
on a small positive pointer bit pattern distinguishes it from comparing
the key's timestamp.

[`EvalState`](../../src/eagl_anim/RawStateEval.cpp) now matches all 480 bytes
at `0x801ed9f4`. Both search loops compute the key base from the end
of the decode table. Even field counts require one additional halfword.
Reading the byte stride through an inline accessor in both loops recovers
the register copy at `0x801edb1c`. A cached integer stride led the compiler
to mask the value again. These helpers are inferred. The pointer-bit
comparison relies on the target's 32-bit representation and compiler.

The file-options getter at `0x802087e8` refreshes the stack pointer and size
from the existing small-data symbols. The 20-byte options object extends
the callback prefix used by `filesys.cpp`. When the signed request exceeds
20, the target clears the requested length and still forwards that length
to `MEM_copy`. The test stubs the copy and checks the argument without
reading past the options object. The getter and local startup entry are
exact, including their BSS and constructor-table ownership.

## Texture callback

`TARConstructor` at `0x801e01d4` saves the 88-byte serialized record before
overwriting it with the live TAR. Four-character codes at +4 and +44 feed
the shape-name format string. The first search uses the global symbol pool.
Only a miss falls back to the loader. A missing main texture triggers the
original diagnostic and the existing failed-shape lookup. The independent
wrap words at +28 and +32 control U and V. A nonzero +40 enables palette
lookup. Formats `'0'` through `'2'` supply a palette directly, while other
formats go through `SHAPE_clut`. The unused fields remain opaque.

## Comparison measurements and checks

Run `python3 tools/comparisons.py` on the pinned original to reproduce these
comparison-only results. The size and differing-byte columns are in bytes.
The latter includes any length difference. A shifted instruction stream can
produce many byte differences despite similar instruction choices.

| Function | Target | Compiled | Different | objdiff |
| --- | ---: | ---: | ---: | ---: |
| TARConstructor | 564 | 560 | 211 | 91.986% |
| InitAnimMemoryMapAux | 156 | 148 | 78 | 83.615% |
| EvalState | 480 | 476 | 226 | 83.792% |
| File-options initializer | 152 | 152 | 11 | 99.079% |

The remaining differences concern constructor branch
sharing and lookup temporaries in TAR, decision-tree shape for map dispatch,
key-address arithmetic in the evaluator and register allocation on two
small-data reads during options startup. The original code remains in the
linked image for every row.

[Isolated PowerPC tests](../../tests/test_eagl_frame_setup.py) compare the
pinned executable and local native builds. They exercise TV modes, buffer
growth and reuse, material cache hits and misses, all three overlay passes,
texture fallbacks, startup and teardown, memory-manager overrides, map
dispatch and forward and backward key scans. The timing fixtures observe
the low time base immediately after each target read and replay that sample
at the corresponding candidate instruction boundary. A deterministic case
opens at tick 0xffffffff and closes at tick 2 to check a 36-cycle increment
and verify that closing twice does not double-charge the region.
These checks use stubbed external services and do not measure real GX
rendering, cycle accuracy or frame pacing.
