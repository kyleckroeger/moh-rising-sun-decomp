# Startup and SN runtime across three layouts

The two [original unsized regions](../CodeMap.md#boundaries-without-a-complete-function-inventory)
in GR8E69 span 12,968 bytes. The [layout tests](../../tests/test_sn_runtime_layout.py)
compare the same windows in three pinned executables. Only the DVD game image
is the reconstruction target. The layout checks alone establish no credit.
The [native assembly checks](../../tests/test_sn_assembly.py) cover the
following eight sections in the [verified build](../Progress.md#sn-runtime-assembly).

| Region | Start | End, exclusive | Instruction bytes | Embedded bytes |
| --- | --- | --- | ---: | ---: |
| `__start` | `80035300` | `80035668` | 860 | 12 |
| Copy helper before `DBcallback` | `801ad070` | `801adc04` | 2,964 | 0 |
| `cmdGo` | `801adc04` | `801ae3f4` | 2,032 | 0 |
| Vector templates before `checkexternal` | `801ae3f4` | `801aeaa4` | 1,680 | 32 |
| `snIsSNTDEV` | `801aeaa4` | `801af0d8` | 1,588 | 0 |
| `snFileserver` | `801af0e0` | `801af430` | 848 | 0 |
| `SNInitComm` | `801af430` | `801afe54` | 2,596 | 0 |
| `__cvt_fp2unsigned` and EABI branches | `801afe54` | `801afeb8` | 100 | 0 |

## Original windows

| Region | MOH3RDVD | MOH3RDC | STUBRDVD | Bytes |
| --- | --- | --- | --- | ---: |
| Entry through the word before `__init_hardware` | `80035300` | `80035300` | `80500000` | 872 |
| SN runtime through the word before `PCwriteAsyncInit` | `801ad06c` | `801a7d4c` | `8050279c` | 12,096 |
| DVD transfers within the SN runtime | `801afb4c` | `801aa82c` | `8050527c` | 776 |

All three images contain the local label `__SN_Libsn_version_58` followed
four bytes later by `__SN_Libsn_version` with value 58. This identifies a
library version marker. The original compiler settings and source boundaries
remain unknown. Aligning the runtime by its end includes the last four bytes
of an eight-byte run of zeros in the stub. The two games have four leading
zero bytes each.

In all three executables the next 16-byte boundary after a return
instruction is the monitor entry. The same pattern occurs at the file
server, with eight intervening zeros in each image. Neither interval
contains a label or overlaps a sized symbol. These observations support
16-byte alignment, though the original link script is unknown.

The DVD reconstruction uses `ALIGN(16)` with zero fill at these two
boundaries. It checks the neighboring source units, the reference bytes
and the final addresses. A [link test](../../tests/test_reconstruction.py)
overwrites both executable sections of a temporary input for original
fragments. The link still reproduces every byte of `.init` and `.text`,
including the [five non-instruction ranges](../Progress.md#executable-section-accounting).
Neither alignment interval contributes instruction bytes.

## What moves

The three startup labels and all 66 runtime labels retain their relative
positions and symbol bindings. Every label in these windows is unsized
and untyped. All differences fall into two patterns.

| Region | Identical 32-bit words | Changed relative branches | Changed address pairs |
| --- | ---: | ---: | ---: |
| Startup | 181 | 11 | 13 |
| SN runtime | 2,784 | 42 | 99 |

Each changed branch keeps its link bit and targets a shared symbol name.
Each changed address pair consists of adjacent `lis` and `ori` instructions,
except for one `lis` and `addi` in `__cvt_fp2unsigned`. That signed low
half resolves to a double equal to 2³¹ in `.rodata` in all three images.

Of the other 111 pairs, 47 resolve to common names, 10 to equal offsets
within the respective code windows and 54 to anonymous data. The data
addresses keep their offsets from one of three reference symbols.
This distinction matters when reconstructing symbolic references. The
two initialized data groups move by different amounts in the stub.

| Reference | Pairs | DC minus DVD | Stub minus DVD |
| --- | ---: | ---: | ---: |
| `__SN_Libsn_version_58` | 18 | `-0x7800` | `+0x2609b0` |
| `g_nRWasyncPhase` | 15 | `-0x7800` | `+0x2609c0` |
| `g_hHandle` | 21 | `-0xa1e0` | `+0x2c9e80` |

The symbols are reference points for the movement of data. Neither the
extent of an object nor the original relocation records follows from these
offsets.

## DVD transfers

The 776 bytes from `SNDVDRead_init` up to `__cvt_fp2unsigned` are identical
in all three layouts. The seven entry labels and the end boundary each
follow a return. In each image a scan of direct branches from outside
these 776 bytes finds 11 calls. Five go to `SNDVDReadSync_next`, two each
to `SNDVDRead_init` and `SNDVDReadAsync_next`, and one each to
`SNDVDWrite_init` and `SNDVDWriteNoDMA_next`. No direct outside branches
reach the two other write entries. Indirect calls remain possible.

[FSasync.c](../../src/sn/FSasync.c) already uses the five observed call
targets. It sends a 24-byte request through the non-DMA path before
starting block reads. All seven entries poll
`SNRead8` until the result is nonzero. They then call `SNWiggleSelect`
before each additional read until a result differs from 255. After one
more selection pulse, the paths diverge.

- Read initialization writes 2. Write initialization writes 3 followed by
  the high and low bytes of the 16-bit transfer length.
- The four DMA paths write the pointer, length and control to
  `0xcc00682c`, `0xcc006830` and `0xcc006834` in that order. Control is
  3 for reads and 7 for writes. Asynchronous transfers set bits `0x0c`
  at `0xcc006828`. Synchronous transfers call `SNSync`.
- `SNDVDWriteNoDMA_next` sends `length & 28` bytes in whole words and
  `length & 3` trailing bytes, then counts down 15 iterations before
  `SNDeselect`. A length of 32 sends no payload through this path.

An AI-assisted local C experiment used the [FSasync profile](../../config/GR8E69/FSasync.json)
and produced 836 bytes for this 776-byte window. The original entries all
save registers 28 through 31, even when the body uses none of them. The
compiler varied the saves and emitted a different delay loop. In 180
isolated Unicorn trials across three polling sequences, the experiment
reproduced the original helper-call traces, transfer register writes and
final transfer register contents. The helpers were stubbed. The experiment
stays outside the build. Signatures for the two write paths without direct
callers, timing and hardware behavior remain unverified.

Run locally with `python3 -m unittest discover -s tests -p test_sn_runtime_layout.py -v`.
The tests skip without the disc executables. No hardware or gameplay testing
is implied.

## Native entry and EXI transfers

The AI-assisted assembly reconstructions use the three local executables
and their symbol tables. Private labels, register names and macro boundaries
describe the observed control flow. No original source files or original
relocation tables were available. The assembler and linker are the project's
ProDG 3.8.1 pair. This choice does not identify the original tool release.

### Entry sequence

[The entry section](../../src/sn/startup.s) starts at the ELF entry point
and ends immediately before `__init_hardware`. It sets the initial stack
and both small-data bases before ordinary calls are possible. It also
initializes GQR and floating-point registers and uses SRR0, SRR1 and
`rfi` to enter the debugger path. These are direct reasons to reconstruct
the sequence in assembly. The private argument helper returns two values
in r3 and r4 and converts offsets to pointers in place.

All three original labels remain global, untyped and unsized. The two
calls to the shared return at offset `0x364` are written as `__init_vm`
and `__premain` respectively. Their target addresses cannot establish
which name the original used for either call. The prompt and version format
start 68 and 36 bytes before `__SN_Libsn_version` in each program. The
addresses serve as layout references only.

The 872-byte section includes 12 bytes of zeros beginning at offset
`0x228`. The `lfd` at offset `0x2dc` uses the first eight bytes.
The `psq_l` at offset `0x254` uses the last eight. These bytes are
verified as part of the section and excluded from the 860 instruction
bytes. The native object has 55 relocations.

### EXI communication

[The EXI section](../../src/sn/exi.s) extends from `SNInitComm` to just
before `__cvt_fp2unsigned` in all three images.

| Image | Start | End, exclusive |
| --- | --- | --- |
| MOH3RDVD | `0x801af430` | `0x801afe54` |
| MOH3RDC | `0x801aa110` | `0x801aab34` |
| STUBRDVD | `0x80504b60` | `0x80505584` |

All 23 entry labels and the end boundary immediately follow returns. The
14 global labels and nine local labels are unsized and untyped. All nine
locals appear together under a temporary file record in the original
symbol table. The record does not establish the original filename or
prove the extent of the unit. Each executable has 18 direct calls from
outside this window. Seven call `SNQueryData`, `SNRead` or `SNWrite`.
The other 11 reach the DVD entries described above. No observed direct
branch enters between labels. Indirect calls remain possible.

Several details support reconstruction as one assembly protocol.

- `SNInitComm` keeps the first reply in r5 across another `SNRead32`
  and both reply words in r5 and r6 across `SNDeselect`. The stream
  loops also keep the DMA length in r5 across `SNSync`. These registers
  are volatile across ordinary C calls. The private helpers deliberately
  fit the observed caller register use, including saving LR in r4.
- The same two polling loops and selection pulses recur at 17 sites.
  Both stream paths and the DVD paths use identical immediate transfer
  loops and counted delays. The read block size comes from the SNDL
  reply. The write side uses fixed 512-byte blocks.
- All seven DVD entries save and restore r28 through r31, including the
  read initializer that uses none of them. Their common frame sequence
  and polling instructions support using shared assembly macros. The
  earlier C experiment shows that the behavior can be expressed in C.
  The historical source language of each entry cannot be proven from
  these observations alone.

The callback word, pending-flag pointer and pending byte lie 16, 12 and
8 bytes before `g_nRWasyncPhase`. Read block parameters begin 32 bytes
before `g_hHandle`, the local four-byte BSS object in `FSasync.c`.
These are independent address anchors in the three programs. No storage
ownership or common source file is inferred. The native object has 221
relocations. The same object reproduces all 2,596 instruction bytes at
each layout. This verifies code generation and placement only. EXI timing,
actual debugger communication and hardware behavior remain untested.

### Monitor file server

[The file server](../../src/sn/fileserver.s) covers 848 bytes starting at
`snFileserver` and ending immediately before `SNInitComm`. Its start
addresses are `0x801af0e0` in the DVD game, `0x801a9dc0` in the DC game
and `0x80504810` in the stub. The preceding eight zero bytes stay outside
the reconstructed section. All 18 unsized label positions and bindings
are preserved. Five local labels share a temporary file record. The same
object with 83 relocations reproduces the bytes of all three layouts.

The monitor enters `snFileserver` by direct branch without updating LR.
It reads the saved context and transport callbacks through r31. The
acknowledgment path falls through into `FS_Continue`, and completed
requests resume via branches to `cmdGo`. The two adjacent labels therefore
do not establish separate function boundaries.

The 12 eight-byte PC stubs initially branch to one diagnostic path,
followed by a return instruction. `snInitFileserver` writes consecutive
command words 16 through 27 over the first instruction of each stub,
leaving the return in place. The assembly source models both the entry
stubs and this run-time behavior. The build compares the initial image.
No file server or debugger connection was exercised.

### Unsigned conversion and EABI branches

The [SN EABI unit](../../src/sn/eabi.s) starts with the 72-byte
`__cvt_fp2unsigned`. It takes a double in `f1` and returns an unsigned
word in `r3`. Below 2³¹ the signed truncation fits. In the upper half of
the range it subtracts 2³¹, truncates and restores the high bit. The
temporary doubleword at stack offset eight exposes the integer in its
low word at offset twelve. [PowerPC tests](../../tests/test_runtime_completion.py)
cover fractional inputs, both sides of the split, and the last representable
double below 2³². These checks stay within the defined C conversion domain.

| Layout | Conversion | 2³¹ double | First veneer |
| --- | --- | --- | --- |
| MOH3RDVD | `801afe54` | `802b8410` | `801afe9c` |
| MOH3RDC | `801aab34` | `802b10e8` | `801aab7c` |
| STUBRDVD | `80505584` | `8052c0c8` | `805055cc` |

The three pinned files carry a `tea151.tmp` file record immediately before
`FSasync.c`. The conversion and seven branch labels have global binding,
type NOTYPE and size zero. Their order and displacements are invariant.
The [RE4 project’s SN library analysis](https://github.com/adonis-singh/re4/blob/9b76ff003081d6ece8b838453fb8310743a972c7/src/lib/tealeaf.c)
associates the same temporary file name with the assembler object
`tealeaf.o`. Its [unit inventory](https://github.com/adonis-singh/re4/blob/9b76ff003081d6ece8b838453fb8310743a972c7/config/G4BE08/splits.txt#L300-L306)
records 344 bytes of text and an eight-byte constant pool immediately
before the async library. That matches the layout here across the conversion,
the 28-byte veneers and the 244-byte argument helper. This supports an
assembly origin for the SN unit. File markers alone cannot establish its
source spelling or how the vendor produced the assembly. The existing
verified C implementation of `__va_arg` stays separate.

The conversion was reconstructed from GR8E69. A direct ProDG C cast folds
the low part of the constant address into the load and emits 68 bytes.
The native SN object uses an adjusted high and signed low relocation for
the split address, two local branch relocations and seven library branches.
The same object reproduces all three layouts. The read-only double is
verified separately and earns no code credit.


[Seven entry veneers](../../src/sn/eabi.s) occupy 28 bytes between
the return of `__cvt_fp2unsigned` and `__va_arg`. Each entry consists
of one unconditional relative branch to a separate [libgcc](../Libgcc.md)
helper. The branches leave LR unchanged, preserving the return to the
original caller. The object uses seven REL24 relocations and reproduces
the branches in all three layouts. Only the veneers are covered here.
The two neighboring routines and the separately verified libgcc bodies
are excluded from this section.

### Monitor floating-point context and access masks

[This 1,588-byte section](../../src/sn/context.s) begins at `snIsSNTDEV`
in each image and ends with a return eight bytes before `snFileserver`.
It has only one ELF label. The short status query uses the same
anonymous context base as the monitor, 0x8860 bytes before `g_hHandle`
in each layout. This is a placement observation, with no inferred
ownership of the intervening storage.

All three executables have two direct calls to the entry at offset
`0x10`, two to `0x138` and one to `0x29c`. The first two private
entries restore and save all 32 floating-point registers, including
paired-single state when enabled. The third decodes PowerPC memory
access widths using the saved registers in r31-relative slots. It keeps
LR in r30 while using a private helper at `0x264` that returns a mask
in r12. These conventions support an assembly reconstruction. Private
labels are descriptive and do not assert sized functions or an original
translation unit. The observed instructions are preserved even where an
intermediate value appears unused. No exception handling or hardware
behavior was tested.

### Register resume and monitor output

[This section](../../src/sn/resume.s) preserves two global unsized labels
in a 2,032-byte window. The first, `cmdGo`, restores special registers,
floating-point state and all general registers before `rfi`. The second,
`proviewtty`, shares a send path with private buffered-output entries.
The send helper keeps LR in r29 and uses r31 as its implicit context.
The section also includes the private register-saving entries. It ends
after the return at `0x801ae3f0`, immediately before a distinct vector
template whose source address is used by the monitor's copy loop.
There is fallthrough into `cmdGo` from the preceding code. This boundary
is a reconstruction choice and does not imply an original file boundary.

The address eight bytes before `SN_ISI` identifies an unnamed word.
The branch at offset `0x1e4` reaches an unnamed copy helper 0x178 bytes
before `EnableMetroTRKInterrupts`. Four other calls reach the private
save and restore entries at offsets `0x138` and `0x10` from
`snIsSNTDEV`. The names anchor addresses only. All 35 native relocations
and all bytes were checked, with the same object linked for each layout.

### Monitor and command dispatch

[The monitor](../../src/sn/monitor.s) starts with an unnamed copy helper,
136 bytes before the first label, `DBcallback`. It ends with a fallthrough
into `cmdGo`. Its 2,964 instruction bytes begin at `0x801ad070`,
`0x801a7d50` and `0x805027a0` respectively in the DVD game, DC game
and stub. The zero words before the helper remain outside the section.
The entry labels have the same positions and bindings in all three
layouts. Two are local and eight are global. None has a size.

The [layout tests](../../tests/test_sn_runtime_layout.py) check the
seven SN transport callbacks and the 20 command table targets using
`SN_ISI` as an address anchor. Command 5 enters `cmdGo`. Command 12
begins one instruction before `cmdThreadList`, so it also saves LR
in r30. These relationships establish entry points without assigning a
function to every label. The callback and command tables remain external
data.

The private command convention uses r31 for the saved machine state
and LR in r30 across calls. The drive helper deliberately returns a
condition in CR0, and the vector handler can redirect execution into
the copy helper's failure path. Several commands share the send error
exit. These conventions, the unsized symbols and direct fallthrough
support a native assembly reconstruction. They do not prove the source
language of each entry or a historical file boundary.

The UART stubs and halt check in `SNDebugInit` describe operations
performed by the original program at runtime. The build verifies the
original initial state. It never applies those operations during linking.
The native object has 189 relocations and reproduces all three layouts.

### Exception vectors

[The vector section](../../src/sn/vectors.s) begins immediately after
the register-saving routines in [resume.s](../../src/sn/resume.s).
Its addresses are `0x801ae3f4`, `0x801a90d4` and `0x80503b24`.
The three global labels `checkexternal`, `ISIentry` and `DSIentry`
follow the two templates and common dispatch code. Only the private
labels in the assembly name the templates. Their extents come from
the installer at `checkexternal + 0x40`.

| Template | Section offset | Bytes copied | Instruction bytes | Zero tail |
| --- | ---: | ---: | ---: | ---: |
| Standard | `0x00` | 84 | 68 | 16 |
| Program | `0x54` | 176 | 160 | 16 |

The installer uses update loads, starting one word before each template.
Both templates end in `rfi` followed by four zero words. The build
verifies all 1,712 bytes. It excludes both zero tails, leaving 1,680
instruction bytes. No claim is made about the purpose of the zeros.

The program template branches to `NOA_ProgramExc`, a local unsized
BSS label 0x158 bytes before `g_hHandle` in each image. The installer
copies 260 bytes to that address and adjusts the branch after moving
the template. Neither the BSS copy nor any inferred object size earns
credit. The two direct storage exception entries preserve state in
special registers and rejoin the copied-vector path. Their register
conventions agree with the private save helpers in `resume.s`.
The native object has 106 relocations and matches all three layouts.
The checks do not execute the monitor or exercise exception hardware.

## Variable argument helper

The [C reconstruction](../../src/sn/va_arg.c) adapts
[PrimeDecomp's runtime helper](https://github.com/PrimeDecomp/prime/blob/693fa74f9a9a7cdbb97f09a09d30853415e40927/extern/sdk/runtime/__va_arg.c)
under its [preserved CC0 notice](../../src/dolphin/LICENSE.PrimeDecomp).
The GR8E69 version uses the SDK header's unsigned byte argument type
and handles type 4 by aligning the input pointer to 16 bytes and advancing
it by 16. The type name describes this alignment. No particular source
language type is inferred for that case.

The original global `__va_arg` at `0x801afeb8` has type NOTYPE and size
zero. The preceding `__mod2u` branch occupies four bytes. The next sized
function, `PCwriteAsyncInit`, begins at `0x801affac`. CodeWarrior GC
1.2.5n with the existing `OSFont` profile generates a single 244-byte
function that fills this interval exactly. The instruction bytes require
no relocations and recur at the same label in all three executables.
This profile establishes a reproducible build. It does not identify
the original compiler version.

[PowerPC tests](../../tests/test_runtime_c.py) check the returned
address and both register indexes and the stack pointer after each
call. They cover indirect and direct arguments, an odd register pair,
the transition to stack arguments, floating-point arguments and the
16-byte case.
