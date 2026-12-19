# Frontline audio adaptations for GR8E69

Codex assisted with adapting the [Frontline EA reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea)
and [bank declarations](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/include/game/SNDBank.h)
by kyleckroeger and contributors. The reference revision is
`0c72cd69ec2edfdf286e1ebfe90cb466daaca801`. Its [licensing notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)
cover original reconstruction work under CC0 1.0. The function boundaries,
field offsets, constants and measurements below come from GR8E69.

| Function | Reference in `src/ea/` | GR8E69 entry | Original bytes | Unit check |
| --- | --- | --- | ---: | --- |
| `SNDSTRMI_calcdatarate` | sst.c | 8021fa40 | 120 | Exact |
| `SNDSTRMI_parsedata` | sst.c | 8021fed0 | 280 | Partial, 84.07% |
| `SNDSTRMI_create` | sst.c | 80220304 | 592 | Exact |
| `SNDSTRM_purge` | sst.c | 8022075c | 312 | Exact |
| `SNDBANKI_playtimbre` | stagpat.c | 802218d4 | 1,080 | Exact |
| `SNDI_parsetimbre` | stpparse.c | 80222044 | 1,692 | Exact |
| `iSNDcalcvol` | slib.c | 802251e4 | 380 | Exact |
| `iSNDrandom` | srandom.c | 80226c9c | 264 | Exact |
| `SFILTER_remove` | sfilter.c | 80227ed4 | 124 | Partial, 95.65% |
| `calcFIRCoeffs` | sfir.c | 80228018 | 936 | Partial, 86.43% |

The seven exact functions account for 4,440 code bytes. Their data checks
include the 8-byte default envelope at `0x802d54c0` and 32 bytes of volume
constants at `0x802bfa98`. The three percentages are objdiff similarities
for comparison-only sources. The [verification process](../Progress.md)
checks the complete linked image separately.

## Porting the bank and stream records

- The timbre parser accepts ordinary tags 0 through 42 and extended tags
  128 through 173. Six-channel playback adds five loop offsets after tag
  26, two stretch blocks at tags 164 and 165, and extra coefficient and
  loop-context pointers. For stereo output with a two-channel patch, the
  per-channel adjustment is cleared before adding the speaker map.
- `SoundTimbre.h` describes the bank player's view of the 256-byte patch
  slot. The last observed field is the stream pointer at offset 248.
  `SoundPacket.h` names only the fields used to choose a render mode.
  Both translation-unit views retain `SNDIPATCHHEADER` for native symbol
  names. Keep them in separate translation units until the views are unified.
- In the 140-byte shared voice view, `patchIndex` at offset 16 receives the
  second argument to `SNDBANKI_playtimbre`. Offsets 101 and 102 receive
  the lengths of the two modulation tables. These names are inferred.
  The fields called `keyscale` and `key` in `iSNDcalcvol` correspond to
  the first table and its phase. The random generator uses an unsigned
  carry chain and increments the seed after the additions.
- `SNDSTRMI_create` carves a 312-byte stream and 40-byte request nodes
  out of caller memory. It installs the service for the first stream and
  sets the greedy level to one third of buffer capacity for owned streams.
  The stream view keeps critical state accesses volatile to preserve the
  observed order. Rate types 22 and 23 use distinct paths, respectively
  scaling by 102/256 and returning eight times the channel count.

## Remaining comparison differences

- `SNDSTRMI_parsedata` produces 240 bytes. The original tests request byte
  37 for both the frame count and the offset table. Both paths load native
  words on GameCube. ProDG merges the equivalent paths in this source.
  The original purpose of the flag remains uncertain.
- `SFILTER_remove` produces 120 bytes. Register allocation and the first
  link load differ. The head case only changes the head pointer. A later
  removal also updates the next stage's back link when present.
- `calcFIRCoeffs` produces 940 bytes. All 48 bytes of constants at
  `0x802bfc48` match. Outstanding differences include the switch exits,
  midpoint address calculations and register choices. Types 2, 3 and 4
  cover low-pass, high-pass and band-pass filters.

Run `python3 tools/reconstruct.py` and `python3 tools/comparisons.py` with
the pinned original. With optional Unicorn installed, run
`python3 -m unittest discover -s tests -p test_frontline_audio.py -v` to
compare isolated PowerPC executions. The checks do not exercise audio hardware.
