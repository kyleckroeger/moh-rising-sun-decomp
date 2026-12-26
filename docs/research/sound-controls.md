# Sound, music and stream controls

> The [library follow-up](library-partials.md) has since matched most of the partial
> functions below. The measurements here record the original batch.

The [Frontline v1.0 follow-up](frontline-batch.md#existing-comparisons) later
matched and linked the 236-byte `_userdata_client`. The measurements below
record the initial batch. The [game helper follow-up](frontline-schedules.md#other-verified-functions) also linked the 244-byte `LoadOneShotSound`.

The [entry and codec follow-up](audio-exact.md) also matched `SoundQuickRestart`,
`PATHX_status`, `UpdateBussEntry` and `RetroFit` and retired those four comparisons.

This AI-assisted batch covers **55 functions and 7,992 original code bytes**.
It links 41 exact functions (4,876 bytes) and measures 14 partials (3,116 bytes).
The scope runs from the script-facing music controls to individual stream entries,
one-shot bank requests and volume changes on sound buses.

## Evidence

The source follows symbols, disassembly, native compiler output and data in the
pinned GR8E69 Disc 1 `MOH3RDVD.ELF` (SHA-256
`fc9aeb766e79f58d2db8e6bd205c76a385952eab7e532c2f13809d3371283073`).
Local Ghidra exports supported the analysis. No other project's source was
imported. The existing [sound research](../Sound.md) supplies the bank, schedule,
PATHX, mixer and container views. Field names, inline accessors, enum meanings
and return types ignored by callers are descriptive reconstructions.

The fragments use the existing ProDG 3.8.1 profiles for `sound_getters`,
`sound_pathx_service`, `sound_SoundEntryBank`, `sound_cSoundBuss` and `sound_ssys`.
All use `-O2 -G0 -fno-exceptions -fno-implicit-templates`. The last also uses
`-fno-strength-reduce`. These are working profiles. The historical compiler
release and original translation unit boundaries are uncertain.

## Exact source

The entries below are contiguous within each row. Configurations under
[`config/GR8E69`](../../config/GR8E69) give the individual symbols and relocations.

| Functions | First address | Bytes |
| --- | --- | ---: |
| `SoundInit` | `0x801563f8` | 288 |
| `SoundClose` | `0x80156518` | 124 |
| `SoundDisable`, `IsSoundDisabled`, `SOUND_PauseAll`, `SOUND_SfxPause`, `SOUND_StreamPause` | `0x80156648` | 192 |
| `InitLevelSoundModules`, `LoadLevelSoundModules` | `0x80156708` | 460 |
| `UnloadLevelSoundModules`, `SoundLoadBank`, `SoundSetMasterVolume`, `SoundSetVolumes` | `0x801568d4` | 380 |
| `SoundSync`, `UnLoadOneShotSound` | `0x80156aac` | 180 |
| `LoadOneShotSoundMem`, `OneShotMalloc` | `0x80156d30` | 176 |
| `music_Init`, `MUSIC_Start`, `MUSIC_Stop`, `MUSIC_Pause`, `music_Cleanup` | `0x80158d9c` | 824 |
| `MUSIC_SetLevel`, `MUSIC_SetLatency`, `MUSIC_SetVolume`, `MUSIC_SendEvent`, `MUSIC_Fade` | `0x801590d4` | 508 |
| Stream constructor, copy constructor and `Clone` | `0x8015bffc` | 252 |
| Stream `Play`, `SetSndPitch`, `UpdatePlayStatus`, `IsFinished` | `0x8015c0f8` | 480 |
| Stream `CheckFade`, `SetUnPauseVolumes`, `Stop`, destructor, `GetTypeID`, `SetNormSndVol` | `0x8015c34c` | 784 |
| `cSoundBussMan::AddBuss` | `0x8015f614` | 228 |

## Partial source

These original measurements used `DECOMP_COMPARE`. The verified image
retained original code for each then-unmatched function. Objdiff percentages below measure instruction
similarity. The byte difference column counts unequal positions and length deltas.

| Function | Address | Original bytes | Compiled bytes | Different bytes | Objdiff |
| --- | --- | ---: | ---: | ---: | ---: |
| `SoundQuickRestart` | `0x80156594` | 180 | 180 | 16 | 95.56% |
| `UpdateOneShotSoundStatus` | `0x80156b60` | 220 | 220 | 36 | 90.84% |
| `LoadOneShotSound` | `0x80156c3c` | 244 | 244 | 8 | 94.75% |
| `PATHX_status` | `0x8015883c` | 392 | 392 | 41 | 98.48% |
| `_userdata_client` | `0x801592d0` | 236 | 228 | 87 | 95.34% |
| `SoundEntryStream::SetFade` | `0x8015c2d8` | 116 | 116 | 63 | 77.52% |
| `cSoundBuss::SetSoundBuss` | `0x8015e1fc` | 448 | 444 | 285 | 94.64% |
| `cSoundBuss::UpdateBussEntry` | `0x8015e3f4` | 328 | 328 | 9 | 99.67% |
| `cSoundBuss::RetroFit` | `0x8015e53c` | 292 | 292 | 6 | 99.73% |
| `cSoundBuss::InsertSoundBus` | `0x8015e660` | 100 | 96 | 88 | 15.60% |
| `cSoundBussMan::ActivateBuss` | `0x8015f7f0` | 108 | 92 | 73 | 83.67% |
| `cSoundBussMan::ApplyInactiveBusses` | `0x8015f998` | 184 | 180 | 107 | 85.54% |
| `Snd::System::SetVoices` | `0x80220fd4` | 112 | 112 | 51 | 84.46% |
| `Snd::System::Init` | `0x8022104c` | 156 | 156 | 53 | 94.36% |

## What the code shows

### Music and level loading

- The `sound.cpp` file record at symbol index 1378 scopes private callbacks,
  diagnostics and bank state. The startup routine uses the linker symbol
  `SoundBankHeapSize` as an absolute value and passes a 0x28000-byte stream buffer.
  The file loader uses variant 1 for the level 2 UBR file while retaining the
  requested variant for the MPF file.
- `MUSIC_SetLevel` clamps to 0–127 and `MUSIC_SetLatency` to 50–5000.
  `MUSIC_SendEvent` clears queued events first, reads the handle again, and only
  records the new event after a successful call. Project and event bits combine
  into a signed 16-bit code. The level, event, latency and fade script wrappers
  now call matching functions.
- The bank branch of `PATHX_status` computes elapsed milliseconds from sample
  count, rate and a remaining time in ten-millisecond units. The stream branch
  reads the request ID from the stream status, then queries that request.
  Both paths initialize the output words to -1 before checking the track.
- Its two conversion constants and float at `0x802a9d50` occupy 20 bytes. A
  standalone object rounds that run to 24, covering the first four bytes of the
  following string. [The contiguous source](../../src/sound/ea/pathx_play.cpp)
  includes the six previously linked playback functions and the new `music_Init`.
  The initial comparison verified all 184 bytes of read-only data and seven
  exact context functions. All eight functions now match in `sound_pathx_play`.

### Streams and one-shot banks

- The `SoundEntryStream.cpp` record at index 1412 and stream virtual table at
  `0x802eaa00` support the method identities. The [240-byte view](../../include/game/SoundManager.h)
  extends the base through the stream index at +0xd8, request state, remaining
  time, file offset, next handle and an unknown final word. The default constructor
  sets the last word to -1. The copy constructor leaves it untouched.
- `Play` and the loop path in `UpdatePlayStatus` leave the critical section
  around the queue call and then re-enter it. `SetFade` selects one of two signed
  step counts at +0xc0 and +0xc2. The generated subtraction is scheduled earlier
  than in the original. `CheckFade` can clear the target to -1 before the stop
  path copies that value to the volume. That order is deliberate.
- A bank load already in progress stores a pending ID and name. The poller treats
  statuses 0 and 2 as completion and can start the pending request immediately.
  Restoring the load state before copying and clearing the pending ID
  matches the final store order. [`UpdateOneShotSoundStatus`](../../src/sound/OneShotPoll.cpp)
  now matches and links all 220 bytes at `0x80156b60`. After unloading the
  previous bank, it prepares the pending name, stream buffer and allocator
  callback before passing the pending ID to `LoadAsyncSoundBank`.
  The 256-byte name, 51,200-byte stream buffer and 471,040-byte storage area are
  sized from the original symbols. `OneShotMalloc` advances the cursor without a
  capacity check.
- The user data callback reads a standalone `SPIL` record or walks chunks tagged
  `NYSL` and `TBUS` in big-endian memory. The first two forms pass different
  halfword offsets to the existing face-state setter. Unknown tags stop the walk.
  The callback retains the observed unsigned subtraction and trusts chunk sizes.

### Buses and system options

- A 216-byte bus has eight 24-byte events. The row reader selects fields by column
  CRC, scales signed target bytes by 0.01 and calls the two existing random helpers.
  [`SetSoundBuss` and `ActivateBuss`](../../src/sound/cSoundBuss.cpp)
  now match together. Their 504 bytes of code use a single 16-byte literal
  pool at `0x802aa428`. The last word supplies the zero for the clock reset.
- The row decoder uses one float temporary for type 5 and the two percentage
  conversions. The type follows [`SoundEntry::SetSoundEntry`](../../src/sound/SoundEntry.cpp).
  A copy permits unaligned fields. No bus CRC consumes that column directly,
  so the compiler retains the type comparison and removes the unused load.
  The source-level type is inferred.
- `InsertSoundBus` is the weakest instruction match. The compiler inlines the
  fixed-size `memcpy` while the original calls it. Both sign-extend the duration
  and increment the event count. The original checks only the upper bound of
  eight. Tests use valid indices and out-of-range positive indices.
- Active buses update a step and a ready flag at +0x7c and +0x80 in `SoundEntry`.
  Retrofits apply prior targets before interpolating the current one. The
  activation comparison reads the last inactive node directly. The original
  also materializes iterator temporaries. Iterator forms and register allocation
  remain open.
- The [212-byte options record](../../include/game/SNDGlobals.h), `SNDSYSTEM`, records
  main and fast voice counts at +0x2e and +0x33 and speaker mode at +0x47.
  The two system setters still differ in argument setup and switch code.

## Verification

[The PowerPC checks](../../tests/test_sound_controls.py) run 566 paired cases
across all 55 functions. They compare return values where consumed, memory,
flags and call arguments or ordering. Services such as the mixer, filesystem,
allocation and random selection are stubbed. The inlined event copy is checked
through the entire destination bus. The suite exercises supported inputs and
selected error paths. Malformed data, zero step counts, real scheduling, actual
audio output and in-game playback remain unverified. The project-mask shift
after a failed project lookup relies on target compiler behavior.

The original-object baseline passed independently. The complete source build
verified 2,675 units and matched the 2,860,576-byte reference DOL byte for byte
(SHA-1 `6abed07aefb9be8cb2cd3c4e0fa53a1fde8db04d`). All 316 discovered tests
passed locally in disjoint groups with no skips. Comparison capture and the
public export both passed.

| Measure after this batch | Result |
| --- | ---: |
| Exact, including existing unlinked matches | 1,353,864 bytes (54.327713%) |
| Linked and verified | 1,353,328 bytes (54.306205%) |
| Weighted instruction similarity | 60.320625% |

The denominator is 2,492,032 executable bytes. The 536 exact but unlinked bytes
predate this batch. All new exact code is in the reconstructed game category.
See the [progress workflow](../Progress.md) for reproduction commands.

## Audio buffer ownership

Three definitions now account for 686,080 bytes of uninitialized storage.
The original symbol names, bindings and sizes distinguish the global stream
buffer from the two private buffers belonging to `sound.cpp` (file record
1378). The arrays describe storage in bytes. They do not establish a
particular sample format.

| Symbol | Start | Bytes | Source |
| --- | --- | ---: | --- |
| `gSndStreamBuf` | `0x803393d0` | 163,840 | [SoundStartup.cpp](../../src/sound/SoundStartup.cpp) |
| `g_OneShotStreamBuf` | `0x803613d0` | 51,200 | [OneShotLoad.cpp](../../src/sound/OneShotLoad.cpp) |
| `g_OneShotMem` | `0x8036dbd0` | 471,040 | [OneShotMemory.cpp](../../src/sound/OneShotMemory.cpp) |

The first two lengths reach the native stream calls through `sizeof`.
`OneShotMalloc` returns addresses relative to the third. Each unit must
emit a complete NOBITS section with the original object record. The
separate guarded poller still resolves the private stream buffer through
its file-scoped external mapping. A standalone link will need to reunite
these fragments or provide an equivalent private binding. No executable
credit derives from the arrays.
