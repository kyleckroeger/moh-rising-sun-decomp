# Sound bank service, streaming and mixer filters

These AI-assisted GR8E69 reconstructions use the existing sound profiles
and the original function symbols, instructions, call sites and data
references. They extend the field views already in `sbasync.cpp`,
`sbadd.cpp`, `sdspmix_init.cpp`, `sfecho.cpp`, `SoundGlobals.h` and
`SoundStreamChannel.h`. The member names and callback types are inferred.
No external library source was imported.

| Address | Original group | Behavior | Code bytes |
| --- | --- | --- | ---: |
| `80219824` | sbasync.c | Wait for reads and downloads before releasing the slot | 280 |
| `8021993c` | sbasync.c | Resolve nonzero patch offsets against their own entries | 196 |
| `8021a424` | sbasyncp.c | Update the open, ring-buffer read and close priorities | 296 |
| `8021f9c8` | sst.c | Start a packet player and install the stream filter | 120 |
| `802236dc` | sdownmix.cpp | Populate speaker pan and gain tables for seven layouts | 460 |
| `802238a8` | sdspmix.c | Reset DSP channel mode and current mix levels | 60 |
| `80226140` | smixer.c | Stop a mixer channel before calling the release hook | 64 |
| `80226620` | smixfilt.c | Initialize and attach a filter to a channel | 136 |
| `8022798c` | sfecho.c | Process the echo delay line in four-sample groups | 452 |

All nine functions link exactly for 2,064 code bytes. The priority update
starts one read past the last issued position modulo four, selecting only
active file operations. Increasing priority visits the open operation
first. Decreasing or retaining priority visits the close operation first.

The downmix routine copies six speaker records for each of the first
five layouts and four for the remaining two. Their initialized source
tables retain their original addresses. The echo unit owns a single
four-byte floating-point bias at `0x802bfc28`. Its 1e-20 value also appears
in other filters. The preexisting echo state helpers own their own
constants beginning at `0x802bfc30`.

[Isolated PowerPC tests](../../tests/test_ea_audio_service.py) exercise
the priority ring in both directions, patch resolution, stream startup,
speaker-table extents and delay wraparound. They use synthetic state and
stubbed file, patch and playback calls. They do not exercise physical
audio hardware.
