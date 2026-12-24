# Rising Sun file I/O, streams, allocation and music paths

> The [library follow-up](library-partials.md) has since matched most of the partial
> functions below. The measurements here record the original batch.

Codex assisted in adapting `filedev.cpp`, `stream.cpp`, `memalloc.cpp` and
`path.c` from [kyleckroeger and contributors’ Frontline reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea).
The pinned revision is `0c72cd69ec2edfdf286e1ebfe90cb466daaca801`.
[Frontline’s licensing notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)
describe the CC0 1.0 dedication of its original reconstruction work.

## Results for GR8E69

The seven exact functions cover 1,852 bytes. The other four cover 3,588
original bytes and compile only with `DECOMP_COMPARE`. Their percentages
measure objdiff similarity. Each row uses ProDG 3.8.1 and the established
flags of its neighboring Rising Sun units.

| Function | Entry | Original bytes | Compiled bytes | Check |
| --- | --- | ---: | ---: | --- |
| `PATH_addmapfile` | `80037624` | 520 | 520 | Exact |
| `PATH_createtrackfrombuf` | `8003785c` | 944 | 960 | Partial, 87.16% |
| `PATH_event` | `80037ea4` | 976 | 968 | Partial, 91.07% |
| `restartstream` | `8020a098` | 844 | 844 | Partial, 99.19% |
| `STREAM_get` | `8020b0d8` | 384 | 384 | Exact |
| `initfiledev` | `8020c0e8` | 120 | 120 | Exact |
| `StartNonAlignedAyncRead` | `8020c6c8` | 452 | 452 | Exact |
| `AyncDVDCallback` | `8020c88c` | 48 | 48 | Exact |
| `ReadFileThreadFunc` | `8020c8bc` | 252 | 252 | Exact |
| `readfile` | `8020c9b8` | 76 | 76 | Exact |
| `MEM_allocaligna` | `8020ceec` | 824 | 820 | Partial, 99.17% |

## Rising Sun differences and remaining work

- `filedev.cpp` uses the exported read thread stack pointer and size,
  initializes the 32-message queue, resumes the thread and calls `PCinit`.
  Host reads go through `PClseek` and `PCread`. The request fields at offsets
  60, 64, 68 and 72 are the handle, destination, offset and size. The last
  two words and the handle type use volatile loads to reproduce the observed
  ordering. The device record at offset 264 follows the existing open path.
  A zero-length disc transfer calls `QEndOp`. The transfer states agree with
  the existing `AyncDVDRead` in `filedev_read_step.cpp`. Its 32 KiB scratch
  area starts at request offset 96, with a 16 KiB limit per buffered read.
  The start routine's unit defines the shared `gCurRead` record at
  `0x803ff4c0`. Its 32,864 bytes of BSS match the original symbol and
  the layout used by both routines.
- `stream.cpp` uses the layouts in `stream_tail.cpp`. The chunk words are
  little endian. `STREAM_get` clears the high tag byte of the returned
  chunk’s size and scans for the next matching tag, handling wrap markers.
  `restartstream` calls `inbetween` during request reclamation. It now matches
  all 844 bytes. One marker pointer tracks the read header, the wrap marker
  and the relocated chunk start. The subsequent read pointer stays separate.
- [`MEM_allocaligna`](../../src/ea/memalloc_align.cpp) now matches all 824
  bytes at `0x8020ceec`. The class hooks live at offsets 92 and 96. The
  allocator saves the block links after removal from the free list and
  can allocate from either end. It clears the incoming name before using
  it for the hooks, tail size, block initialization and retry callback.
  Keeping this cleared argument separate from the hook-record pointer
  reproduces the last missing zero load on the post-allocation path.
  A [retry test](../../tests/test_frontline_runtime.py) supplies a nonempty
  name and just the post-allocation hook. It checks the null name in
  each callback and the 32-byte alignment with a four-byte offset.
- The music functions have no reliable Rising Sun source-file association.
  `path.c` identifies the Frontline reference. Rising Sun accepts PFDx
  maps with version prefix 3.2. The sample table immediately follows the
  columns. A 220-byte track precedes its 16-byte queue entries. The label
  occupies bytes 184 through 215. The format string at `0x80295c20` comes
  from the `sprintf` call in `PATH_createtrackfrombuf`. The target constructs
  packed transition words in registers and our compiler spills them.
- `PATH_event` uses the 16-entry queue at project offset 60 and the track
  table at 444. It repeats the same cell lookup while checking beats, uses
  a negative priority for restoration and treats priority 2 specially.
  Loop setup, condition registers and event copies still differ. Record
  field names throughout these units remain inferred.

## Isolated checks

With Unicorn available, run the following after preparing GR8E69.

```sh
python3 tools/reconstruct.py
python3 tools/comparisons.py
python3 -m unittest discover -s tests -p test_frontline_runtime.py
```

The seven tests exercise 37 cases against both native PPC bodies. They compare
selected memory, return values and call traces for disc scheduling, stream
wrapping, allocation and retries, map loading, track startup and event
insertion. External calls are stubbed. These checks leave hardware timing,
thread interactions and in-game audio untested.
