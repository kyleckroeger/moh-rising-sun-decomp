# Player objectives

`src/objectives/` reconstructs player objective state and display from the pinned
GR8E69 executable. Claude Code assisted the original analysis and verification.
See [popup and objective display](research/frontend-popup-display.md) for
later work and measured comparisons.

## Scoped view

`include/game/Objectives.h` declares ten 20-byte objective records (prompt text
pointer, prompt length byte, completed, bonus and shown words), the main and bonus
counts at `+200`/`+204`, and a word at `+208` that `Reset` sets to 1. Objective IDs
are 1-10; every accessor ignores IDs outside that range. `AddObjective` and
`ChangeObjectivePrompt` look prompts up in the `CUserMessageTable` at `+1632` of the
global `g_pPopUpMessageHandler`, declared as method-only and scoped views. Names are
descriptive.

| Manifest | Functions | Code bytes |
| --- | --- | ---: |
| `objectives_init` | constructor (calls `Reset`), `Reset` | 112 |
| `objectives_show` | `AddObjective`, `ShowObjective`, `ChangeObjectivePrompt` | 292 |
| `objectives_display` | `UpdateObjectBaseKeyColor`, `UpdateUI` | 788 |
| `objectives_status` | `SetObjectiveStatus`, `GetObjectiveStatus`, `GetNumCompletedObjectives`, `CheckIfAllMainObjectivsAreCompleted`, `GetNumBonusObjectives`, `GetNumCompletedBonusObjectives` | 252 |

- `GetNumCompletedObjectives` counts completed records that are not bonus
  objectives; `GetNumCompletedBonusObjectives` counts completed bonus records.
- `CheckIfAllMainObjectivsAreCompleted` (original spelling) compares the first count
  with the main-objective count kept by `AddObjective`.
- `AddObjective(id, message, bonus, shown, completed)` stores the prompt and its
  length from the message table and increments the bonus or main count.
  `ChangeObjectivePrompt` replaces only the prompt pointer. The original
  length and the completion, bonus and visibility flags stay unchanged.

Three [script built-ins](Script.md#objective-ambient-sound-and-value-built-ins)
now call the accepted visibility and status methods through the original shared
`g_Objectives`: `BIFunc_ShowObjective`, `BIFunc_GetObjective` and
`BIFunc_CheckMainObjectiveStatus`. Their 368 bytes are counted in `src/script/`,
separately from the methods above. The shared object's symbol has a 212-byte
extent at `0x803e81a4`; it remains external original storage.

## Message tables and subtitles

Four additional functions in `pumhandler.cpp` match across 1,912 executable
bytes. `CUserMessageTable::Load` requests the string and length files from
the system archive, unloads on a missing required file and optionally builds
an array of name CRCs. The original assumes whitespace-delimited names that
fit in a 128-byte local buffer, including whitespace after the final name.

`CreateUMStructFromFile` byte-swaps the count and each following 16-bit length,
then advances a pointer into the existing text by each length. Each eight-byte
record receives that pointer, the length and a zero at +6. Byte +7 is untouched.
The role of the cleared byte is unknown.

`StartupSubtitles` reserves 20 queue entries. `GetSubtitleIndexFromCRC` caches
the CRCs of `Plane_Bullet_Impact` and `tank_turret_move_lp` and returns -1 for
both, forwarding other lookups to the handler's second message table.
The local CRC array, initialization guard and count retain their original
storage at `0x803e802c`, `0x803e8034` and `0x802c59a4`.

`tests/test_alarms_and_messages.py` compares original and native PowerPC with
archive, allocation, hashing and byte-swap calls stubbed.

## Verification

ProDG 3.8.1 with `-O2 -G0 -fno-exceptions -fno-implicit-templates` reproduces every
accepted fragment. The isolated PowerPC checks use stubbed calls.
In-game behavior has not been tested.
