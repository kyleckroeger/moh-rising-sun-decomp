# Frontline v1.0 follow-up

> The [library follow-up](library-partials.md) has since matched most of the partial
> functions below. The measurements here record the original batch.

Codex and three subagents compared the [Frontline reconstruction at
0c72cd6](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801)
with the GR8E69 Disc 1 main executable. Thanks to kyleckroeger and the upstream
contributors for publishing their work. See [licensing](../Licensing.md) for
attribution. All addresses and byte counts below refer to Rising Sun.

The first 65 candidates cover 28,208 bytes. They include 48 previously
unregistered functions and 17 existing comparisons. We measured complete
function bodies using the project profiles. The [snapshot](../../progress/GR8E69.snapshot.json)
records per-function comparison results. Only exact code linked into the
verified image contributes to linked progress.

## Debugger support

The [debugger driver](../../src/odemuexi2/DebuggerDriver.c) follows
[Frontline's OdemuExi2 source](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/tww/OdemuExi2/DebuggerDriver.c),
originally from [The Wind Waker](https://github.com/zeldaret/tww/blob/a1854d47ce5aa9d0f21c7fb5a71aaade63659693/src/OdemuExi2/DebuggerDriver.c).
See the [notice](../../src/odemuexi2/NOTICE) and [CC0 text](../../src/odemuexi2/LICENSE.tww).
It uses the existing Dolphin OS and hardware register headers with a local
callback typedef. GC/1.2.5n reproduces the 14 retained functions starting at
`0x80262754` and their data. This is a working profile. The 2,688 bytes are
restored library code. The initialized byte, 21 BSS bytes and discarded helpers
receive no code credit. Debugger hardware was not exercised.

## EA sound, file and music routines

The three initial ProDG 3.8.1 matches adapt the following CC0
[Frontline sources](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/ea).

| Reference | GR8E69 entry | Bytes | Target evidence |
| --- | --- | ---: | --- |
| `sover.c` | `SNDtimeremaining` at `0x80221f68` | 220 | A 140-byte voice stride, signed length arithmetic and a halfword multiplier at +0x6a. The field name is inferred. |
| `sresopat.c` | `SNDBANKI_asyncresolvepatch` at `0x8021f5bc` | 128 | The 256-byte patch header carries a mode mask at +0x18. Selected entries resolve before their user-data callback. |
| `sflpf.c` | `SFILTER_modifyLPFRC` at `0x80228594` | 208 | Both coefficients apply the constant scale before the variable multiplier. The 16 constant bytes verify separately. |

The [PowerPC tests](../../tests/test_ea_audio_runtime.py) compare the original
and native bodies with controlled frame queries, patch selection, timbre
parsing and callbacks. The filter checks include a zero cutoff, a nonzero
cutoff and a zero multiplier. The remaining 31 candidates are covered by
the [stream and timbre](frontline-audio.md), [mixer and driver](frontline-mixer.md)
and [file and music](frontline-runtime.md) notes.

## Existing comparisons

Three complete bodies moved to the verified build.

| Function | Bytes | Change |
| --- | ---: | --- |
| `CCDBVolBox::TestCollision(CLine3 ...)` | 308 | Express the hit condition directly. Keeping the negated upper comparison preserves the unordered case. The four constants also verify. |
| `_userdata_client` | 236 | Spell out the zero-tag exit in the unsigned chunk switch. It has the same behavior as the default exit. This does not establish a tag meaning. |
| `SNDDRV_getmastervoice` | 48 | Select the adjusted voice index when its master halfword is −1, otherwise return the master. |

`SNDPKTPLAY_start` now retains the channel count as a byte during header
initialization. This agrees with both field widths and reduces the differences
from 19 to 9 bytes of 792. The remaining difference is register allocation
for the voice address. The retry and cleanup paths remain under comparison.

A later [scene collision pass](../SceneNode.md#scene-collision-passes)
matched all 1,160 bytes of `DetectFastCollisions` after the two-bit order
field was declared with an unsigned byte base. At the 70% milestone,
44 of the original 65 candidates were linked for 15,172 bytes. The other
21 covered 13,036 bytes in registered comparisons. The matching slow pass
was outside this candidate set.

The other 12 candidates below retained their existing source after compiler trials.
The [game follow-up](game-partials.md) later matched `CommitUpdate`,
`FindAllMGPointsInBPDFile` and `GetPeekLocation`.
The [world streaming follow-up](../SceneObjects.md#world-streaming-requests)
matched `CWorldObject::BeginUpdate`.

| Candidates | Remaining evidence |
| --- | --- |
| `CThrownBullet::CommitUpdate`, trigger proximity update | The grenade flag branches and first player-loop setup still differ in size. |
| `FindAllMGPointsInBPDFile` | The trigger traversal exchanges the next index and pointer registers. |
| `SNDI_precalcaztospkrvol`, `SNDVOICEI_free`, `PATHX_status` | Independent instruction order, tick-address formation and output initialization still differ. The exact equal-power helper stays unlinked with the shared constant pool. |
| `CCoverPoint::GetPeekLocation`, `CWorldObject::BeginUpdate`, resource lookup by value | Local vector addresses and retained argument registers still differ. |
| Light pitch, roll and yaw | The matrix initialization check and temporary axis stores are scheduled differently on all three axes. |

These checks cover isolated functions and the reconstructed image. They do
not establish gameplay, audio device behavior or an original compiler version.
