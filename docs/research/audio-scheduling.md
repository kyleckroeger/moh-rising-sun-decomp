# Sound scheduling, dialogue and vehicle audio

> The [library follow-up](library-partials.md) has since matched most of the partial
> functions below. The measurements here record the original batch.

This follow-up to [the music and stream controls](sound-controls.md) covers
**66 functions and 11,580 original code bytes** on GameCube GR8E69 Disc 1.
It connects the stream and bank entry implementations to the schedule that owns
them, then follows the callbacks into scripted dialogue and vehicle audio.

| Status | Functions | Original code bytes |
| --- | ---: | ---: |
| Exact and linked | 43 | 4,260 |
| Measured partial | 23 | 7,320 |

The table records this batch's original scope. The [audio follow-up](audio-exact.md)
later matched all 168 bytes of `LoadLevelBus` and retired its comparison.
`SearchForAlias` now matches all 140 bytes. Its signed 16-bit midpoint
starts at zero. Comparing the table CRC to the requested CRC in that
order reproduces the original binary search.

## Evidence and scope

Codex assisted with reconstruction, testing and documentation. The evidence is
the symbol table, disassembly, static data and local Ghidra analysis of
`MOH3RDVD.ELF` (SHA-256
`fc9aeb766e79f58d2db8e6bd205c76a385952eab7e532c2f13809d3371283073`).
No external source was imported. The work reuses the project's sound, weak
pointer, list and scene-node views. File records 1406, 1414 and 1427 identify
`soundschedule.cpp`, `SoundMan.cpp` and `Moh3SoundEvent.cpp`. Private pools and
tables are scoped to record 1427. The separate `SoundEvent` assignment operator
has a global symbol and no source-file claim.

The fragments use existing ProDG 3.8.1 profiles from `sound_soundschedule`,
`sound_Moh3SoundEvent` and `sound_SoundAliasEvent`, all with
`-O2 -G0 -fno-exceptions -fno-implicit-templates` and their existing include paths.
The compiler release, original source boundaries, field names and signatures
unused by callers are provisional. Each partial uses its profile's normal
options and guards its implementation with `DECOMP_COMPARE`.

## Exact functions

Each row lists a contiguous range. See the [unit manifests](../../config/GR8E69)
for the individual symbols, dependencies and data ownership.

| Functions | First entry | Code bytes |
| --- | --- | ---: |
| Schedule `GetAllStreams`, `GetAllBankSounds`, `RemoveSound`, `GetSoundEntries` | `0x8015a378` | 860 |
| Schedule `ActivateBuss`, `InitBuss`, `AddBuss` | `0x8015ac4c` | 156 |
| Script alias constructor | `0x8016026c` | 124 |
| Script alias `SendEvent` | `0x801605e8` | 40 |
| Script alias `EndEvent`, `NotifyScriptCallback` | `0x8016070c` | 240 |
| NPC vocal copy constructor, assignment, `DecrementObjGate`, then `ResolveBankMask` | `0x801607fc` | 408 |
| `GetVocalTypePlaying` | `0x80161068` | 120 |
| `HasVocalPlayedRecently` | `0x801610e0` | 180 |
| `StartGateCountdown` and script dialogue constructor | `0x80161710` | 180 |
| Dialogue `NotifyScriptCallback` | `0x80161ce8` | 84 |
| AI vocal `EndEvent`, `NotifyCallback` | `0x8016476c` | 100 |
| Vehicle movement event constructor from parameters | `0x80165738` | 296 |
| Vehicle copy constructor | `0x80165860` | 304 |
| Vehicle assignment, `SetEmitter`, `CheckValidInputs` | `0x80165990` | 300 |
| Vehicle `GetObjSpeed` | `0x80166554` | 72 |
| Twelve event destructors, base `UpdateEvent` and ambient `EndEvent` | `0x801676c0` | 708 |
| `SoundEvent::operator=` | `0x8028b8a8` | 88 |

## Partial functions

At the time of this batch, each comparison included a whole compiled body. The verified image
retains the original code for all of them. The difference count includes
unequal bytes and any length delta. Objdiff measures instruction similarity.

| Function | Entry | Original bytes | Compiled bytes | Different bytes | Objdiff |
| --- | --- | ---: | ---: | ---: | ---: |
| Schedule update | `0x8015a6d4` | 300 | 292 | 134 | 91.59% |
| CommitSNDSounds | `0x8015a800` | 624 | 600 | 363 | 90.69% |
| CleanListandCallBackObj | `0x8015aa70` | 476 | 440 | 361 | 75.86% |
| Schedule add | `0x8015ace8` | 392 | 368 | 290 | 83.01% |
| Schedule remove | `0x8015ae70` | 552 | 552 | 105 | 88.74% |
| LoadLevelBus | `0x8015c938` | 168 | 168 | 13 | 94.83% |
| SearchForAlias | `0x8015cfc0` | 140 | 140 | 7 | 97.71% |
| DoScriptCallback | `0x80160610` | 252 | 248 | 92 | 82.16% |
| AddOrReplaceVocal | `0x80161194` | 468 | 460 | 93 | 92.72% |
| RemoveVocal by handle | `0x80161368` | 220 | 224 | 149 | 88.80% |
| RemoveVocal by object | `0x80161444` | 240 | 240 | 22 | 92.75% |
| Vocal manager update | `0x80161534` | 476 | 488 | 207 | 81.69% |
| Script dialogue send | `0x80161ac4` | 548 | 548 | 71 | 88.70% |
| AI voice entry selection | `0x8016428c` | 212 | 224 | 93 | 92.60% |
| AddSoundsToScheduler | `0x80165abc` | 200 | 208 | 119 | 92.76% |
| ComputePitch | `0x80165ca4` | 256 | 256 | 46 | 88.13% |
| Vehicle send | `0x80165da4` | 200 | 192 | 110 | 86.52% |
| UpdateVehicleSound | `0x80165e6c` | 356 | 344 | 159 | 83.90% |
| Vehicle update | `0x80165fd0` | 660 | 652 | 460 | 71.39% |
| Vehicle end | `0x8016645c` | 248 | 244 | 126 | 86.10% |
| FindVehicleMvmtSound | `0x80166b24` | 108 | 96 | 74 | 78.30% |
| FindVehicleMvmtSoundBySoundHandle | `0x80166b90` | 108 | 96 | 74 | 78.30% |
| AddVehicleMvmtSound | `0x80166bfc` | 116 | 108 | 69 | 80.90% |

Two former partials now match exactly. The [shared copy helper](../../include/game/SoundEventCopy.h)
resets the emitter before the listener. The vocal lookup puts the input object
on the left of the equality test. Both changes preserve the observed behavior
and resolve the two differing bytes in each original comparison.

## What the scheduler owns

The 0x278-byte [embedded schedule](../../include/game/SoundManager.h) starts at
`g_SoundMan + 0x837c`. Two lists store bank and stream objects by value. A third
list points into those nodes. The offsets follow from the three sentinel
addresses in iteration and removal code.

| Offset | Field | Evidence |
| --- | --- | --- |
| +0x000 | Bank list | 224-byte entry, limit 150 in `Add` |
| +0x0fc | Stream list | 240-byte entry, limit 10 in `Add` |
| +0x208 | Active pointers | Event filtering and stop callbacks |
| +0x228 | Next event ID | Previously matched `AddSounds` |
| +0x22c | Bus manager | The three forwarding methods above |

[The copy and erase helpers](../../include/game/SoundQueue.h) model placement
construction and destruction before free-list reuse. These operations differ
from assigning pointer payloads. `GetAllStreams` and `GetAllBankSounds` append
to a caller's list. The filtered query clears its output even when sound is
disabled. Removing an entry returns the next iterator so a scan can continue.

The update path advances buses and computes spatial state, signals callback
bit 8 with the elapsed time at entry +0x8c, commits playback and cleans up.
The delay at +0x28 counts down while unpaused. The start and finish paths
scan entries with the same event ID and check callback bits 1 and 2 before
notifying. Iterator temporaries, branch selection and register use still differ
in the larger loops. The scheduler's complete initialization and shutdown
remain open.

## Dialogue and voice reuse

The [112-byte vocal manager](../../include/game/NPCVocal.h) contains a list
of 40-byte records, a pause word at +0x44 and a recent-play list at +0x48.
A voice starts with a 24-byte observed scene-node pointer. Assignment unlinks
the old observer and registers the new one when the object is present.
Removal by object ignores a null object. Replacement of type 3 dispatches
the old script callback before removing its scheduled sound.

A bank mask containing bit 30 keeps only that bit. Otherwise the resolver looks
for a loaded bank from 1 through 29 and intersects the mask with the resulting
bit. If no bank is found it uses bit 29. A voice lookup retries a recently
played patch up to five total selections. The retry count and the final
repetition flag are covered independently.

The scripted callback interprets the three parameters copied by
`SoundAliasEvent::SendEvent` as an object, an event number and a subtitle index.
It narrows the event number to 16 bits and skips -1. A negative subtitle index
triggers a CRC lookup at +0x9c. Multiplayer suppresses display. These meanings
are specific to this callback. The [AI vocal parameter constructor](../Sound.md#parameter-events-alias-selection-and-voice-storage)
now matches with a separate default-value pool that preserves the original alignment.

## Event tables and vehicle state

[The event declarations](../../include/game/Moh3SoundEvents.h) produce twelve
64-byte virtual tables at `0x802eaa68` through `0x802ead67`. The complete
link-once sections, named owners and resolved pointers are verified against
the original data. The 768 table bytes earn no code credit. The table-only
classes establish dispatch slots without claiming the sizes of those events.
The vehicle event embeds a scene-node emitter at +0x68. Its manager has a list
and a counter at +0xa0, consistent with the 164-byte singleton.

Vehicle event IDs and scheduler handles use different lookups. Updates change
selected fields according to the incoming mask, remove entries with expired
scene nodes, and can stop or restart a stored event. The first draft invoked
one-shot playback on the incoming object. Eight differential cases exposed the
wrong receiver. The original at `0x80166190` loads the stored list payload into
the receiver register before the call at `0x801661ac`. The maintained source
uses that stored event. The [follow-up reconstruction](../Sound.md#stream-changes-and-moving-emitters)
includes one-shot playback and the vehicle callback. Audio synthesis remains
outside the scope of these checks.

## Verification

The [PowerPC suite](../../tests/test_audio_scheduling.py) compares 830 pairs of
original and native executions across 45 units. It checks list ownership,
limits, callbacks, removal during iteration, bank selection, recent dialogue,
subtitle suppression, vehicle state changes and pitch interpolation. It also
covers all twelve deleting destructors and their deletion flags. External
services are stubbed. These tests cannot establish all timing, allocation,
reentrant callbacks or audible behavior in a running game.

The original-object baseline and the complete source rebuild each reproduced
the 2,860,576-byte reference DOL (SHA-1
`6abed07aefb9be8cb2cd3c4e0fa53a1fde8db04d`). The clean rebuild ran independent
compilations on four local workers, serialized identical source basenames and
retried a timed-out unit. The project verified all 2,696 units in order and
compared the complete image. All 328 discovered tests passed in disjoint groups
with no skips. No in-game audio test was performed.

At this revision the [snapshot](../../progress/GR8E69.snapshot.json) records
1,357,700 exact code bytes (54.481644%), including 1,357,164 linked bytes
(54.460135%). Similarity rose from 60.320625% to 60.743305%. Capture reproduced
all 211 comparison results, and the public export reported the same totals.
The 2,675 prior linked units and 187 prior comparisons were unchanged.
