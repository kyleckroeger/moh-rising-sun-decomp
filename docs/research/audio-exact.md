# Sound entries, controls and block decoders

This AI-assisted reconstruction uses the symbols, disassembly, constants and
native ProDG output for the pinned GameCube GR8E69 Disc 1 executable.
The 16 audio functions below contribute 8,512 newly matching code bytes. Previously verified functions
retained in larger units and read-only data are excluded.

| Function | Entry | Code bytes | Earlier status |
| --- | --- | ---: | --- |
| `SoundQuickRestart` | `0x80156594` | 180 | Partial |
| `PATHX_status` | `0x8015883c` | 392 | Partial |
| `SoundEntry::SoundEntry()` | `0x8015b098` | 308 | Unmeasured |
| `SoundEntry::copyData` | `0x8015b244` | 476 | Unmeasured |
| `SoundEntry::SetSoundEntry` | `0x8015b45c` | 1,176 | Unmeasured |
| `cSoundMan::LoadLevelBus` | `0x8015c938` | 168 | Partial |
| `cSoundBuss::UpdateBussEntry` | `0x8015e3f4` | 328 | Partial |
| `cSoundBuss::RetroFit` | `0x8015e53c` | 292 | Partial |
| `SNDMIXI_initfx` | `0x8022471c` | 1,356 | Unmeasured |
| `SNDI_patchtohdrgen` | `0x80224fdc` | 520 | Unmeasured |
| `SFILTER_rsf` | `0x80228c70` | 728 | Unmeasured |
| `Snd::process_raw_block` | `0x8022a600` | 244 | Unmeasured |
| `Snd::decodexac` | `0x8022a6f4` | 336 | Unmeasured |
| `Snd::CEAXABLKDecf::Decode` | `0x8022a900` | 440 | Unmeasured |
| `Snd::readsamples` | `0x8022abfc` | 504 | Unmeasured |
| `Snd::decodemut` | `0x8022b680` | 1,064 | Unmeasured |

## Playback and row loading

The [base entry unit](../../src/sound/SoundEntry.cpp) joins eight adjacent functions
from the default constructor through `GetOpts`. The 2,504-byte range includes
544 previously matching bytes from four smaller units. The constructor's zero
has its own four-byte read-only subsection at `0x802a9fc4`. The following
32-byte native pool holds the fade sentinel, row defaults, integer conversion
constant, volume scale and option constants. Compiling the row parser alone
would change the alignment and extent of that pool. These boundaries describe
the reconstruction. File record 1409 names `SoundEntry.cpp`, and the exact
historical boundary with `SoundEntryBank.cpp` remains uncertain.

The constructor sets pitch and both limits to 4096, initializes both fade
durations to 70 and clears the eight bus CRCs and three parameters. Copying
preserves the destination's virtual table and uses `SetEmitter` to clone
an attached emitter. The column reader retains the last value of each
storage type. It accepts either order for paired pitch, volume and delay
columns. The second bound triggers a call to `MathFunRandomI64`. Volume
uses the signed low word scaled by 0.01. Delay converts the signed 64-bit
result. Nonzero fade durations override the constructor defaults. CRCs
and unidentified fields keep their observed values and offsets. The
return register contains 1 on exit. The historical return type is unknown.

The [controls](sound-controls.md) and [scheduling](audio-scheduling.md)
notes record the earlier comparisons. These functions now use their existing
ProDG 3.8.1 profiles without comparison guards. The schedule reference in the
restart path is taken before stopping sounds. The bus loader keeps the byte
offset of the first row, and the two entry updates test membership in the
eight CRC slots before computing a volume change. The order of local status
buffers in `PATHX_status` reproduces the bank and stream call frames. Its
contiguous playback unit accounts for all 184 bytes of read-only data.

## EA audio

The EA fragments use the existing ProDG profiles with `-fno-strength-reduce`.
The generic patch reader shares the inferred sample layout with
[`spat2hdr.cpp`](../../src/sound/ea/spat2hdr.cpp). Its tag loops adapt
[`stpparse.cpp`](../../src/sound/ea/stpparse.cpp), derived from the
[Frontline reconstruction by kyleckroeger and contributors](frontline-audio.md)
under CC0 1.0. Generic records start at byte eight. Tag 20 adds a payload,
extended tags provide the format and descriptor, and marker 254 ends parsing.
The channel map supplies pan values. The original assumes valid channel and
payload counts.

The effect loader and resampler adapt Frontline's
[`sfxrevc.c`](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/sfxrevc.c)
and [`sfrsf.c`](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/sfrsf.c)
with [filter declarations](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/include/game/SNDFilter.h)
from the same CC0 revision. The selected layout supplies the filter count,
the variable-size module list and the 12-byte connection records. The GR8E69
split stage uses both nibbles of the output byte when header byte 2 exceeds
10. The final scan expects a source stage to be present. The effects unit
uses the existing `-G0` mixer profile. The resampler uses the adjacent
`-G8` filter profile, including its separate zero literal at `0x802bfcd0`.
Pitch 0x10000 uses the direct path. Other pitches pass a 16.16 step to the
interpolator and keep the fractional position and four history samples.
A nonpositive upstream result clears the history.

EA-XA consumes 28 samples at a time. Compressed blocks use one header byte
and fourteen packed code pairs. A raw block starts with `0xee`, two signed
history samples and 28 signed samples, each 16 bits in target byte order.
The raw reader uses a packed view because these words can be unaligned.
The decoder expects two writable history slots immediately before the output.
A short request consumes only the requested prefix of a complete final block
and retains the remainder. The [Frontline EA-XA implementation](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/eaxadecf.cpp)
provided a cross-check after reconstruction. GR8E69 also handles raw blocks
and advances the source cursor.

MicroTalk reads 108 excitation samples per subframe. Its Huffman path uses
the original file-local index and decode tables. The other path consumes one
or two bits per symbol. Each frame comprises four subframes with optional
alternating sample positions and interpolation. A shared history view spans
the previous 324 samples and the 432 samples being generated. The four
filter calls update the reflection coefficients in quarter steps.
All table labels resolve against the original `mtdecf.cpp` record at 3292.

## Checks

[PowerPC fixtures](../../tests/test_audio_exact.py) compare the original
and isolated native units on entry construction and copying, forward and
reverse column order, generic patch defaults and overrides, raw and compressed
EA-XA input, buffered tails and both MicroTalk coding paths. The entry cases
use a deterministic random bound. Mixer cases exercise all ten module kinds, split routing, connected and
disconnected lists, unity pitch, interpolation and source failure. Filter
callbacks and the interpolator are stubbed. Control fixtures cover paused restart,
bus updates, track status and bus-table loading. These checks exercise
synthetic inputs with selected callees stubbed. Full-image verification and
in-game playback are separate checks.
