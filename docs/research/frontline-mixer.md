# Frontline sound driver and mixer comparisons

> The [library follow-up](library-partials.md) has since matched most of the partial
> functions below. The measurements here record the original batch.

These AI-assisted reconstructions target Rising Sun GR8E69 Disc 1, revision 0.
Nine functions reproduce 3,884 executable bytes. The driver startup routine
remains a separate comparison.

The [audio follow-up](audio-exact.md) later matched the 1,356-byte
`SNDMIXI_initfx` and the 728-byte `SFILTER_rsf` using Frontline's filter work.

## Sources

The starting points were kyleckroeger's [Frontline v1.0 reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801)
and its [licensing notes](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md).
The five reference files were checked against the pinned GMFE69 snapshot.
The project's original contributions are dedicated under [CC0 1.0](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/LICENSE).

* Adapted [snddrv.c](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/snddrv.c),
  [ssysinit.c](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/ssysinit.c)
  and [smixer.c](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/smixer.c)
  to the target's record layouts, constants, call paths and filter tables.
* Used [sfxrevc.c](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/sfxrevc.c)
  and [sexithndl.c](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea/sexithndl.c)
  for context. Rising Sun's effect layout selection and call to
  `Snd::System::Restore` were recovered from GR8E69.

## Target evidence

| Function | GR8E69 address | Target bytes | Result |
| --- | --- | ---: | --- |
| `SNDDRV_callbackdropvoice` | `0x8021b1bc` | 216 | Exact |
| `SNDDRV_fillbufwithpackets` | `0x8021bbb0` | 548 | Exact |
| `SNDDRV_thread` | `0x8021bdd4` | 308 | Exact |
| `SNDPLATFORM_init` | `0x8021c210` | 776 | Partial, 772 compiled bytes |
| `SNDSYSI_init` | `0x8022143c` | 440 | Exact |
| `MIX_initreverb` | `0x80224c68` | 460 | Exact |
| `SNDMIXI_volramp` | `0x80225968` | 496 | Exact |
| `MIX_playinit` | `0x80225e9c` | 532 | Exact |
| `MIX_audioslice` | `0x802262cc` | 852 | Exact |
| `SNDREAL_exithandler` | `0x802276c8` | 32 | Exact |

The ProDG 3.8.1 options match the verified neighboring
`sound_snddrv_cb`, `sound_ssys_restore` and `sound_smixer_create` units.
GR8E69 accesses these globals with high/low address pairs. The target uses
indexed arrays without strength reduction, consistent with the existing
`-G0` and `-fno-strength-reduce` profiles. Names for individual fields
and callback types are inferred.

* Startup allocates 140-byte logical voices and 12-byte bank slots. The
  physical driver initializes 48 records with a 64-byte stride. AX drops
  resolve the master through the signed halfword at offset 40. A dropped
  voice and its siblings use different release reasons.
* The packet loop fills one 1,536-byte DMA half across up to six channels.
  The packet size is converted from samples to bytes. The counters at
  offset 9,656 record consumed samples. The thread mixes 160 frames each
  time the mixer is enabled and advances variable timers on alternating
  callbacks. Its floating-point constants start at `0x802bf7e0` and its
  private tick accumulator at `0x802d5494`.
* `sndmix` contains two 6-by-3 unpacker tables at offsets 20 and 92.
  Formats 7, 10, 4, 22, 16 and 23 select rows in that order. Callers must
  supply a supported format. Each 96-byte voice carries six dry levels
  plus one effect send, with separate current and target gains. A dirty
  voice can consume 16 samples before the remaining slice is mixed.
  The ramp and slice use separate zero literals at `0x802bfb38` and
  `0x802bfb44`.
* The reverb header contains six filter counts and six connection counts.
  If the requested layout is empty, the search checks it again and walks
  down to a populated layout. The game assumes such a layout exists.
  Module sizes come from `filtermodsizetable`, and each connection uses
  12 bytes.

## Remaining comparison and checks

`SNDPLATFORM_init` uses the `sound_snddrv_cb.json` profile. Its four rate
constants start at `0x802bf7ec`. The private ARAM initialization flag
is at `0x802d5498`. The compiler chooses different registers when limiting
packet players to the first voice index and schedules the six voice resets
in a different order. The linked text is one instruction shorter than
the target. This function stays under `DECOMP_COMPARE` and receives no
exact credit.

[The isolated PowerPC tests](../../tests/test_frontline_mixer.py) compare
the original and compiled startup routines across four option sets and
two consecutive calls per set. They compare the driver and sound globals,
the return value and calls to stubbed platform services. Four reverb
cases check the header read sequence and the module and connection
addresses, including fallback from three and six outputs. These checks
require Unicorn and local build products. Hardware playback and in-game
behavior remain untested.
