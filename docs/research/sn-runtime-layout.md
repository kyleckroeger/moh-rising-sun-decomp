# Startup and SN runtime across three layouts

The two [remaining unsized regions](../CodeMap.md#boundaries-without-a-complete-function-inventory)
in GR8E69 span 12,968 bytes. The [layout tests](../../tests/test_sn_runtime_layout.py)
compare the same windows in three pinned executables. Only the DVD game image
is the reconstruction target. These checks establish no source or linking credit.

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
