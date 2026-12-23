# Startup and SN runtime across three layouts

The two [original unsized regions](../CodeMap.md#boundaries-without-a-complete-function-inventory)
in GR8E69 span 12,968 bytes. The [layout tests](../../tests/test_sn_runtime_layout.py)
compare the same windows in three pinned executables. Only the DVD game image
is the reconstruction target. The layout checks alone establish no credit.
The [native assembly checks](../../tests/test_sn_assembly.py) cover the
following six sections in the [verified build](../Progress.md#sn-runtime-assembly).

| Entry | Start | End, exclusive | Instruction bytes | Embedded bytes |
| --- | --- | --- | ---: | ---: |
| `__start` | `80035300` | `80035668` | 860 | 12 |
| `cmdGo` | `801adc04` | `801ae3f4` | 2,032 | 0 |
| `snIsSNTDEV` | `801aeaa4` | `801af0d8` | 1,588 | 0 |
| `snFileserver` | `801af0e0` | `801af430` | 848 | 0 |
| `SNInitComm` | `801af430` | `801afe54` | 2,596 | 0 |
| `__shr2u` | `801afe9c` | `801afeb8` | 28 | 0 |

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
zero bytes each. The alignment question remains open.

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

### EABI branches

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
