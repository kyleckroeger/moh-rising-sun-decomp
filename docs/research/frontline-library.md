# Frontline SDK and runtime follow-up

The GR8E69 Disc 1 revision 0 audit covered 99 library functions. In the original batch,
36 had exact C or C++ reconstructions covering 5,684 executable bytes.
The audit also produced three native comparisons covering 340 target bytes.
Following the cosine lead added two more comparisons covering 348 bytes.
All are in the restored-library category.

| Code | New exact functions | New executable bytes |
| --- | ---: | ---: |
| Font expansion and lookup | 4 | 1,912 |
| Graphics transforms, scissor and lights | 12 | 1,232 |
| Debug interface | 4 | 220 |
| OS context, exceptions and DI configuration | 5 | 116 |
| Memory protection | 1 | 280 |
| Reset and reboot | 5 | 1,660 |
| EABI initialization and termination | 5 | 264 |
| **Total** | **36** | **5,684** |

## Sources and profiles

The C and C++ adaptations used AI assistance and the
[Frontline v1.0 reconstruction](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801)
by kyleckroeger. The [source inventory](../../config/GR8E69/frontline-library-source.json)
identifies the pinned files and their digests, which agree with the GMFE69
snapshot. The [additional notices](../../src/dolphin/FRONTLINE_NOTICE)
preserve that project's attribution to dolsdk2001 and The Wind Waker
decompilation. The [existing SDK notice](../../src/dolphin/NOTICE)
covers the local SDK headers and Prime-derived OSFont code. No new SDK
headers were needed. The [licensing scope](../Licensing.md) applies to
the adapted code and headers.

The SDK fragments use the existing [GC 1.2.5n profiles](../Dolphin.md).
The debugger and graphics code uses the unsigned-char release profile.
OSFont retains its signed-char profile. The other OS and EABI fragments
use the same unsigned-char profile with `-opt nopeep` as the verified
OS and OSDumpContext fragments. Evidence includes consecutive branches
in the constructor loop, explicit register-base arithmetic in the reset
routines and bit clearing before shifting the reset code. These options
reproduce the compared code. The original compiler release is uncertain.

## Differences established in GR8E69

* The existing OSFont fragment ends at `0x80257020`. Four consecutive
  functions extend it to `0x80257798`, reusing the same lookup tables,
  private pointers and encoding helper. They expand I4 and IA4 sheets
  backwards, round the destination up to 32 bytes and consume a second
  Shift-JIS byte only for the lead ranges and nonzero trail recognized
  by the existing texel reader. The original six functions still match.
* The 400-byte spotlight routine computes reciprocals and multiplies by
  them. It shares a constant pool with distance attenuation. The packed
  light color uses a word copy. Both viewport setters cache six floats
  and call `__GXSetViewport`. The scissor and matrix-index paths use the
  verified GX register macros and `__GXData`.
* The debugger interface owns two four-byte small-BSS objects at
  `0x804520b8` and `0x804520bc`. Its low-level exception destination
  remains an external dependency. The OS context helpers use the SDK
  low-memory addresses. The exception getter and setter share the
  original private `OSExceptionTable` from OS.c.
* Memory protection sets up the handlers before choosing 24 or 48 MiB
  mappings. On a larger machine configured for 24 MiB it invalidates
  24 MiB beginning at `0x81800000`. The privileged mapping routines
  remain scoped dependencies. The nine words of unused stack storage
  in the Frontline source are retained. Their original purpose is unknown.
* Reset stops at the first failing callback, synchronizes SRAM and
  retries until ready. The restart path stores `bootThisDol` at
  `0x800030ec`. The final low-memory clearing includes the reboot byte
  at `0x800030e2`. The reset and reboot transfers are expected to take
  control. Behavior if those hardware paths return is unverified.
* Reboot clears the two final words below `0x81800000`. Preparation,
  optional streaming cancellation and both apploader reads each check
  the disc and a one-second deadline. The second read starts after the
  32-byte header and its reported image size. Its length rounds up to
  32 bytes. The callback owns a four-byte flag and the unit owns the
  aligned 32-byte header. The original audit left `Run` external.
  The [PrimeDecomp follow-up](../Dolphin.md#restored-sdk-assembly-functions)
  restores the 16-byte local handoff in the same unit.
* The consecutive functions at `0x8025b3f8` through `0x8025b500`
  use the constructor and destructor lists. GR8E69's `abort` calls
  `_ExitProcess` directly. Its `exit` walks the remaining destructors
  and then calls the same helper. The private `__init_cpp` has a
  `__ppc_eabi_init.cpp` file record. The grouping of adjacent global
  functions is inferred.

## Math and allocation wrappers

All five follow-up functions now match, contributing 688 code bytes.

The reference names led to different implementations in Rising Sun.
The original `sf_cos.c` marker and calls to the argument reducer and
two kernels support the [Newlib 1.8.2 source](../../config/GR8E69/newlib-source.json).
It retains Ian Lance Taylor's conversion credit and the Sun notice.
`cosf`, `sinf` and `tanf` now match, with the archive's source unchanged apart
from whitespace. The math profile first kept the reduction buffer's address in
a saved register, where the target uses stack-relative loads. Adding
[`-mstrict-align`](../Newlib.md#working-build-profile) to the library's profile
resolves the difference.
All three four-byte zero literals match at `0x80451cac`, `0x80451cb8`
and `0x80451cbc`, respectively.

Both allocation wrappers were reconstructed directly from GR8E69's
`sn_malloc.c` interval. They report an unexpected library call through
`OSPanic` using the caller's return address minus four. The target reads
the link register directly. With the shared `newlib_rand` profile,
`__builtin_return_address(0)` uses the caller's stack frame. The
[reconstructed wrappers](../../src/newlib/stdlib/sn_malloc.c) instead
read the incoming link register with one volatile `mflr` before the first
call. ProDG chooses the output register and generates the subtraction,
argument setup, call and return. The two 60-byte functions match, as does
their 252-byte diagnostic pool at `0x802bff64`. The real panic path halts.
The tests stub the panic service and verify the reported call site.

## Remaining candidates and checks

The original survey identified 52 routines with low-level assembly.
The [SDK follow-up](../Dolphin.md#restored-sdk-assembly-functions)
tracks the definitions verified against the pinned reference. Six other GX
functions needed paired-single transfers absent from the available C
bodies. Two additional candidates had storage constraints in this survey.

* `__AXOutNewFrame` accesses a 56-byte profile at `0x80426c90`, overlapping
  eight bytes of `__AXStudio` at `0x80426cc0`. The later
  [AXOut work](../Dolphin.md#ax-profile-storage) verifies this function
  with an address view over the existing storage.
* `__OSContextInit` uses a string at `0x802deaf4`. The isolated GC object
  initially moved the diagnostic four bytes because of its eight-byte
  section alignment. The [split string link](../Dolphin.md#diagnostic-strings-in-split-os-files)
  now places the unmodified literal at its original address and verifies
  both the function and the string.

[Optional PowerPC tests](../../tests/test_frontline_library.py) compare
the original and native routines on synthetic data. They cover both
sheet formats, all seven light falloff modes, four memory configurations,
reset queue retry, streaming and nonstreaming reboot, the three allocation
diagnostic arguments and caller address, and sine, cosine and tangent
dispatch both below the cutoff and after argument reduction.
External services, math kernels and hardware operations are stubbed.
Booting a game, physical disc reads and hardware behavior remain untested.
