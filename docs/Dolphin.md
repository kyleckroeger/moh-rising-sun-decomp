# Dolphin SDK matching evidence

The accepted SDK contribution is **184,248 code bytes in 855 functions across 143 source units and fragments**. Current combined coverage is recorded in the [verified snapshot](../progress/GR8E69.snapshot.json) and [live progress map](https://decomp.dev/lifewillbeokay/moh-rising-sun). SDK code is reported as `restored_library`, separately from reconstructed game code. The coverage includes runtime libraries, not just gameplay logic.

The 22 additional [network-library fragments](Network.md), totaling 50,660 code
bytes, are tracked separately from the 143 SDK and runtime units below.

## Source and attribution

Sources and headers derive from [doldecomp/dolsdk2004](https://github.com/doldecomp/dolsdk2004/tree/2328b4164b1a98422a2255d83ce9a5a7548990cc), commit `2328b4164b1a98422a2255d83ce9a5a7548990cc`. That project reconstructs 2004 SDK libraries. The game's embedded release identifiers instead include April 17 and April 22, 2003 build dates and compiler marker `0x2301`. It is therefore a reference, not proof that the game used the 2004 release.

The older `__GXSetVAT` loop comes from [dolsdk2001/GXAttr.c](https://github.com/doldecomp/dolsdk2001/blob/eb1234c45e6df75757c652c835507ca89674f9a8/src/gx/GXAttr.c), with its `gx` reference renamed to `__GXData`. The pinned file SHA-256 is `24198fc8241505c87aaff62eb33542f90fc03e67db62cf58dab8b3a7a48ac180`.

The seven GBA units, OSFont, GXFrameBuf, dvdqueue, OSInterrupt, OSAlarm, the older ClearArena implementation and the reboot handoff additionally derive from [PrimeDecomp/prime](https://github.com/PrimeDecomp/prime/tree/693fa74f9a9a7cdbb97f09a09d30853415e40927). Its unmodified CC0 notice is preserved as `LICENSE.PrimeDecomp`. The target's DWARF independently establishes the GBA structures and recovered field names.

See [NOTICE](../src/dolphin/NOTICE) and [file provenance](../config/GR8E69/dolphin-source.json). Existing source comments are retained. No upstream license grant has been invented. Adaptation and verification used AI assistance; original source spelling and the exact compiler release remain unproven.

The [Frontline library follow-up](research/frontline-library.md) adds 14
units and extends OSFont. See the [additional notices](../src/dolphin/FRONTLINE_NOTICE)
and [source mappings](../config/GR8E69/frontline-library-source.json) for these
adaptations, including EABI initialization and termination.

The [fatal-error and virtual memory work](research/library-restoration.md)
extends OSFatalScreen, adds dvdFatal and reconstructs eight VM units and
fragments directly from GR8E69. The VM sources use the existing SDK headers.

## Accepted coverage

| Library | Units | Functions | Matching code bytes |
| --- | ---: | ---: | ---: |
| AI | 3 | 19 | 2,276 |
| AMCSTUBS | 1 | 7 | 40 |
| AR | 2 | 15 | 8,028 |
| AX | 8 | 61 | 11,780 |
| BASE | 5 | 23 | 288 |
| CARD | 17 | 98 | 29,176 |
| DB | 3 | 5 | 236 |
| DSP | 3 | 15 | 2,916 |
| DVD | 8 | 87 | 17,272 |
| EABI | 2 | 6 | 300 |
| EXI | 2 | 27 | 8,112 |
| GBA | 7 | 35 | 7,160 |
| GX | 20 | 173 | 34,312 |
| MTX | 3 | 5 | 656 |
| OS | 46 | 163 | 34,784 |
| PAD | 2 | 20 | 7,184 |
| SI | 2 | 26 | 6,504 |
| VI | 1 | 21 | 8,552 |
| VM | 8 | 49 | 4,672 |

Each manifest records original function names, bindings, addresses, sizes, section ownership, dependencies and the compiler profile. Each accepted text interval contains precisely the original functions covering that interval. Unused library functions are stripped by the native linker and earn no credit. The [GX position matrix upload](research/particle-drawing.md#sdk-upload) retains the reference SDK's paired-single load and store helper. The compiler inlines it into the C FIFO routine and the linker discards the private out-of-line copy. Only the verified 80-byte public function earns credit.

## Compiler and linker

The VM units use CodeWarrior `GC/2.6` with the common flags. The other SDK units use CodeWarrior `GC/1.2.5n` from the same checksum-pinned community compiler archive used for ProDG. The common profile is `-O4,p -inline auto -sym on -nodefaults -proc gekko -fp hard -Cpp_exceptions off -enum int -warn pragmas -requireprotos -pragma "cats off"`, with `__GEKKO__`, `RELEASE` and the reference tree's `SDK_REVISION=1` defined. That last macro selects reference-source conditionals; it is not a claim that the game uses the reference project's May 2004 revision. EXIBios uses its upstream `-O3,p` profile. DVD, OSFont and CARDOpen/CARDRename use signed `char`; the other accepted units use unsigned `char`.

OSInterrupt, ai_src, OSCache, GXInit, OSTime, OSDumpContext, OS, OSSync and the [additional OS and EABI fragments](research/frontline-library.md) use `-opt nopeep`. This reproduces the observed C code following low-level routines in the references; it is a verified build setting, not proof of why the historical build selected it. OSAlarm, ai_src, OSMemory and OSFatalScreen disable unused-function stripping to retain private C callbacks referenced by original context. Explicit inline C helpers prevent absent out-of-line copies without replacing any function body with assembly.

CodeWarrior emits relocatable objects directly. ProDG 3.8.1's linker resolves their relocations at pinned original addresses, using `--strip-unused` and `--fix-sda`. The original initialization and symbols establish `r13 = 0x80459220` and `r2 = 0x80469220`. The game places SDK `.sdata2` within the r13 bank; section names alone cannot select the register.

MW `R_PPC_EMB_SDA21` references need section-relative external definitions for this linker. `sdk_build.py` supplies zero-size input sections containing symbol labels only, at validated original addresses. These anchors contain no instructions or data. Explicit input selectors prevent them from being absorbed into a source unit's data. The linker removes empty anchor sections while retaining resolved symbol values, so the verifier checks those exact values separately. All final relocations must be gone, and all compiled code/data must match. Emitted instructions are never patched.

### Diagnostic strings in split OS files

`OSRegisterVersion` and `__OSContextInit` use the OS compiler profile and
restore 44 and 72 bytes of code respectively. The target places their local
strings at `0x8045168c` in `OS.c` and `0x802deaf4` in `OSContext.c`. Both
strings start four bytes past an eight-byte boundary. Compiling either
function separately makes its string the first object in a new eight-byte
aligned section. The SN linker would insert four bytes before it.

The `sdk_string_fragment` field identifies a lone literal in a split SDK
file. The build checks the original file record, local symbol and extent.
A relocatable GNU link applies `SUBALIGN(4)` to that string section before
the usual SN link. The build rejects changes to allocated bytes, definitions
or relocation targets in the intermediate object. The final code and strings
must still match the target byte for byte. The strings earn no code credit.

## Adaptations to the target

All source differences from the pinned 2004 reference are inventoried by the provenance manifest. The substantive changes are:

- AR, ARQ, AX, CARD, DVD, DSP, EXI, PAD, SI and VI retain the exact build identifiers embedded in the target; DSP's diagnostic date/time literals are also restored. AR omits an unused synthetic math include absent from its original constant layout.
- `math.h` uses automatic constant locals in inline square-root helpers. This preserves their computation while avoiding unused static constant objects absent from the game's GXPixel data. The full generated constant block is compared; unused header facilities and debug builds remain unverified.
- GX uses the older vertex-format loop, retains indexed array base/stride caches in release code, keeps the FIFO pointers file-local in original storage order, and clears the FIFO wrap bit using a field operation. Culling uses the original switch. Fog and TEV colors use individual byte fields rather than packed word loads.
- DVD file reads preserve the original strict `offset < length` check and the three embedded diagnostic line numbers. OS reset timing uses the original six-bit field. The no-change GBS SRAM path calls `__OSUnlockSram(FALSE)`, as shown by its original zero offset argument, rather than the later extended-SRAM wrapper.
- VI omits the later extra-timing API, its private storage and modes 28–30. It restores the original mode handling, TV-format register selection, separate clock selection, diagnostic line number and register-write order. Constants, jump tables, all 21 retained functions and all storage objects match.

- CARD uses the original fixed 128-byte writes and sector-erase behavior. The later fast-mode flag, vendor probe and variable page-size paths are absent from the retained code; the private fast-mode object is also absent from the original symbols. The write-loop increments and unsigned division match the original instructions.
- PAD omits the later barrel-controller detection and storage. Its retained single-channel motor function omits the later global rumble-disable check, and recalibration clears its flag with the original byte mask. All 18 retained functions and their data/storage match.
- AXVPB initializes the original `0xA4` synchronization flags. `AXGetLpfCoefs`, its mathematical include and associated constants are omitted: neither the function nor those constants exist in this unit's original layout. The retained ratio constant, cycle tables, voice buffers and all 13 functions match.
- DVD restores the fatal-error state assignment at the original call sites, including timeout paths, rather than unconditionally in the final error callback. The later command-16 motor-state paths and private flag are absent. The two retained panic line numbers are 644 and 2868. All 47 retained functions, jump tables, constants and storage match.

- EXIUart brackets its original lock/write/unlock sequence with interrupt disable/restore, including the failed-lock path. SISamplingRate restores the target's NTSC line/count pair 15/18. Padclamp omits absent circular-clamp APIs and their constants.
- GBA fields use the types preserved by DWARF, including unsigned byte counts and a void pointer; two private callback/helper bindings are restored. GBAKey's reference DSP microcode remains data and earns no executable-code credit.
- GXFrameBuf is a function-only fragment. Its display-mode objects remain original context because the four retained global mode symbols do not establish ownership of the intervening data. GXMisc restores the observed abort sequence. OSFont, OSLink, dvdqueue and fstload reproduce their complete retained functions and generated sections.

- OSInterrupt and OSAlarm retain only their C routines; the original interrupt-entry routines remain context. SetTimer is explicitly inline. File-local dependencies are resolved against the original file, binding and address, including the audio callback stack switch and five audio timing variables.
- Audio initialization restores its April 17, 2003 identifier and excludes later profiling globals. Its prefix and `__AI_SRC_INIT` are separate fragments around the original stack-switch routine. The retained C declarations account for every owned storage object, including state consumed by original context.
- GXInit restores its April 21, 2003 identifier, function-local shutdown/reset state, and the original register-pointer storage order. The revision-register setup is inside GXInit, and the later indirect-mask call is absent. GXLight preserves the observed mask/merge operations for RGB colors and light masks. Matrix coverage is limited to the two C projection routines and their constant pool.
- OS startup restores the older ClearArena saved-region behavior, April 17, 2003 identifier, storage bindings and declaration order. The floating-point zero objects are preserved for original context. OSDumpContext inlines the reference C context getter/clearer while leaving low-level context switching external. Reset callbacks stop at the first failure before synchronizing SRAM. Memory protection, fatal-screen rendering, cache, time conversion and system-call initialization are explicitly scoped C fragments.

These changes recover the observed older behavior; they are not proposed fixes for the SDK. No claim is made that unretained functions or debug configurations reproduce this game's SDK.

## Audio frame, viewport, HID0 and forward mapping

These four AI-assisted additions use the standard profiles above. They
verify for 792 executable bytes. The hash inventory retains the original
[AXOut, PPCArch and GXTransform sources](../config/GR8E69/dolphin-source.json).
The two public viewport setters also retain their
[Frontline provenance](../config/GR8E69/frontline-library-source.json).

* `__AXOutNewFrame` starts at `0x8022f94c` and contributes 440 bytes. See
  the storage evidence below.
* `PPCDisableSpeculation` at `0x80231708` reads HID0, sets only the SDK's
  `HID0_SPD` bit and writes it back. Its 40 C bytes call two original
  privileged register accessors.
* `__GXSetViewport` at `0x80248cb8` writes the transform command and six
  floats to the FIFO. Both existing setters and the 144-byte helper
  verify in one unit with both floating-point constants. The half-width
  is positive, the half-height is negated and the x and y origins include
  the SDK's 342-unit bias.
* `__VMAllocVirtualToARAMLUT` at `0x80261850` contributes 168 bytes adjacent
  to the reverse lookup allocator. Its 8,192 four-byte entries correspond
  to the 13-bit virtual page index. The allocator reads the arena once,
  stores the shared pointer, advances the low bound and clears the table.

### AX profile storage

The pinned upstream declaration of a separate `AXPROFILE` would overlap
the next SDK unit. In GR8E69 the compiled frame routine addresses its six
64-bit timestamps relative to the output buffer at `0x80422240`. The first
offset is 19,024, placing the profile at `0x80426c90`, immediately after the
80-byte `__AXDSPTask` at `0x80426c40`. The count store at offset 19,072
writes to `0x80426cc0`, the first word of `__AXStudio` in `AXSPB.c`. The
optional copy reads 56 bytes, including the next four studio bytes, which
the count store leaves untouched.

`AXFrameStorage` is an address view for this 32-bit target. Its layout
models that observed overlap and assumes the verified placement of the two
units. It does not allocate a second profile or extend the DSP task.
The 48 bytes after the task remain original BSS and AXSPB retains sole
ownership of the studio. This is target-specific access beyond a C object
boundary. The historical declaration and the reason for this alias remain
unknown. The eight AXOut routines, their four named BSS objects and all
small BSS objects verify together.

[Frame fixtures](../tests/test_dolphin_frames.py) check the alias and copied
tail with distinct sentinels, callback order, mailbox polling, double and
triple buffer rotation, viewport FIFO writes and preservation of other
HID0 bits. [VM fixtures](../tests/test_vm_library.py) check both allocation
limits and the bytes immediately outside the tables. External services are
stubbed. These tests do not verify physical devices or game runtime.

## Verification and limits

Private context dependencies require an explicit original-file scope, local binding and exact original symbol address. A same-named symbol elsewhere cannot satisfy the reference.

The verifier rejects unexpected compiler functions, unaccounted allocated sections, partial functions, unresolved runtime dependencies and overlapping ownership. File-local discarded helpers are scoped to the original source-file symbol; a same-named local in another SDK file does not make them the same function. Compiler-generated numeric suffixes on local static data names are ignored only while comparing their underlying C identifier, binding, exact address and size.

BSS needs more than a zero-byte comparison: every named object in each claimed BSS range must match the original file scope, address, size and binding. Partial objects and foreign storage are rejected.

The final image includes each verified compiler-produced interval exactly once and removes its corresponding original interval. Source BSS reservations are included with linker address/size assertions. The complete 2,860,576-byte derived DOL equals the pinned reference SHA-1 `6abed07aefb9be8cb2cd3c4e0fa53a1fde8db04d`. Every original allocated file byte, entry point and BSS extent is also checked independently. Across the entire project, 31,496 generated data bytes and 130,738 BSS bytes are verified but earn no code credit.

Run `python3 tools/reconstruct.py` and `python3 -m unittest discover -s tests -v`. The verification tests include corrupted code/data, missing BSS endpoints, wrong progress denominators, duplicate coverage, incorrect BSS object sizes, changed SDA anchors a discarded local helper changed to global binding, and incorrect private-dependency scope, binding or address. Build reports fingerprint source, headers, manifests and tool binaries.

Runtime has not been tested. The verified image is an ELF-derived analysis DOL, not a replacement disc. Public progress uses the source-pinned verification snapshot described in [Progress.md](Progress.md).

## Projection, matrix and light transfers

Six additional GX entries restore 724 bytes with the existing GC/1.2.5n
release profile. The [source manifest](../config/GR8E69/dolphin-source.json)
records the pinned dolsdk2004 `GXTransform.c` and `GXLight.c` digests.
The original game establishes the addresses and exact retained output.
This AI-assisted adaptation follows the [position matrix fragment](research/particle-drawing.md).

| Target | Function | Bytes |
| --- | --- | ---: |
| `0x8024625c` | `GXLoadLightObjImm` | 124 |
| `0x80248a00` | `GXSetProjection` | 164 |
| `0x80248aa4` | `GXSetProjectionv` | 140 |
| `0x80248b80` | `GXLoadNrmMtxImm` | 80 |
| `0x80248c04` | `GXLoadTexMtxImm` | 180 |
| `0x80248de8` | `GXGetViewportv` | 36 |

The C functions use the reference library's hardware-specific paired-single
transfers. The older compiler accepts GQR0 as the numeric index 0 and
assigns registers to the named temporaries. Two shared helpers are explicitly
inline in [GXWriteMtx.h](../src/dolphin/gx/GXWriteMtx.h). The release fragments
omit debug-only shadow register paths. The original projection routines
both contain the projection upload. The unreferenced out-of-line copy
of `__GXSetProjection` and unused helper copies are stripped by the native
linker and earn no credit. The four-byte zero constant at `0x804528e0`
is independently verified. The viewport fragment retains the two earlier
Frontline-derived setters and their attribution.

[Isolated PowerPC tests](../tests/test_gx_uploads.py) compare both images
to expected FIFO writes for perspective and orthographic matrices, texture
matrix formats, normal vectors and multiple light IDs. The viewport test
also checks the surrounding bytes. The fixture models unquantized GQR0
pair transfers for finite floats. It does not run a GPU or test rendering.

## Floating-point state and paired-single matrices

The following C fragments retain the hardware operations in the pinned
[dolsdk2004 reference](../config/GR8E69/dolphin-source.json). Each uses
the same compiler profile as its verified library neighbors. AI assistance
was used to identify fragments and check the adaptation.

* `PPCMffpscr` and `PPCMtfpscr` at `0x8023169c` and `0x802316bc`
  restore 72 bytes. The SDK's own inline blocks use FP31 to transfer the
  floating-point status and control word through a local union. The
  compiler supplies the stack frames and preserves FP31.
* `__OSPSInit` at `0x802539cc` restores 84 bytes. The reference enables
  paired singles and quantized transfers, invalidates the instruction
  cache, synchronizes and clears GQR0 through GQR7. The special register
  operands and the SDK's use of R3 are unchanged from the reference.
* `PSMTXTrans` and `PSMTXScale` at `0x80252db0` and `0x80252de4`
  restore 92 bytes. The earlier `C_MTXIdentity` in the same reference
  file emits the one and zero constants in the observed order at
  `0x80452928`. The linker discards its body. It receives no code credit.

[PowerPC fixtures](../tests/test_sdk_low_level.py) check the rounding
mode and FP31 preservation, quantization register order and each of the
twelve matrix words. CPU control calls are stubbed. Gekko quantization
writes and paired stores of a replicated zero are modeled. No privileged
host instructions or physical hardware are involved.

## Restored SDK assembly functions

The pinned dolsdk2004 and PrimeDecomp references provide **62 CodeWarrior
assembly definitions** totaling **3,592 bytes of restored library code**.
The table above includes these bytes. The reboot handoff shares a unit
with two C functions. The other 61 definitions occupy 22 fragments.

The initial comparison used complete upstream files. It found 48
relocation-free bodies matching 1,988 bytes and 13 names requiring
relocation checks. One was a false lead. The reference's 60-byte `Run`
in `OSExec.c` differs from the 16-byte `Run` in the game's `OSReboot.c`.
All twelve other candidates matched after linking, adding 1,552 bytes.
A follow-up found the startup routine and an older reboot handoff.

| Upstream file under dolsdk2004 `src/` | Functions | Code bytes |
| --- | ---: | ---: |
| ai/ai.c | 1 | 88 |
| base/PPCArch.c | 20 | 176 |
| db/db.c | 1 | 16 |
| mtx/mtx.c | 1 | 204 |
| os/OS.c | 5 | 580 |
| os/OSAlarm.c | 1 | 80 |
| os/OSCache.c | 10 | 376 |
| os/OSContext.c | 10 | 1,408 |
| os/OSInterrupt.c | 4 | 156 |
| os/OSMemory.c | 3 | 280 |
| os/OSReset.c | 1 | 112 |
| os/OSSync.c | 1 | 32 |
| os/OSTime.c | 2 | 32 |
| os/__ppc_eabi_init.c | 1 | 36 |

AI assistance was used to select complete definitions from the
[pinned reference](../config/GR8E69/dolphin-source.json), declare
dependencies outside each fragment and verify the resulting native links.
The definitions retain the reference's register names, instructions,
labels and comments. No body was transcribed from the game. The initial 60 definitions
use the [PPCDisableSpeculation profile](../config/GR8E69/PPCDisableSpeculation.json).
Stripping is disabled so that local handlers referenced by original
context keep their symbols. The manifests pin file records, including
`OSAlarm.c` for the decrementer handler and `OSReset.c` for the local
function `Reset`. No additional credit is given for interior entry labels.

The [hardware initializer](../src/dolphin/os/OSInitHardware.c) retains
the reference's explicit `.init` declaration. It sets the floating-point
enable bit and calls `__OSPSInit`, `__OSFPRInit` and `__OSCacheInit` in
that order. It uses the existing EABI profile with unused-code stripping.
The global symbol at `0x80035668` covers the final 36 bytes of
[`.init`](Progress.md#startup-code). Its association with the original
`__ppc_eabi_init.cpp` file record is inferred from the SDK and the
neighboring code.

The [reboot handoff](../src/dolphin/os/OSReboot.c) comes from
[PrimeDecomp's OSReboot.c](https://github.com/PrimeDecomp/prime/blob/693fa74f9a9a7cdbb97f09a09d30853415e40927/extern/sdk/dolphin/os/OSReboot.c).
The only change to its definition is `static` for the original local
binding. The caller casts the boot address to the reference's pointer
type. All 860 code bytes, the header and the completion flag verify
together under the existing reboot profile. The
[unit's source record](../config/GR8E69/frontline-library-source.json)
identifies both the Frontline C source and the PrimeDecomp handoff.

The [source test](../tests/test_dolphin_arch.py) checks the
`assembly_definitions_sha256` digest of the complete definitions in each
manifest's function order. It strips trailing whitespace from each line,
uses LF separators and joins the definitions with one LF. With a local
checkout of dolsdk2004 at `2328b4164b1a98422a2255d83ce9a5a7548990cc`
and PrimeDecomp at `693fa74f9a9a7cdbb97f09a09d30853415e40927`, the
following verifies the upstream files and compares each definition
directly, accounting for the local binding of `Run`.

```sh
DOLSDK2004_ROOT=/path/to/dolsdk2004 PRIME_ROOT=/path/to/prime python3 -m unittest discover -s tests -p test_dolphin_arch.py -v
```

Separate PowerPC fixtures compare original and linked routines for
interrupt enable and restore, time-base rollover, and cache operations
at line boundaries. Startup tests stub the three SDK calls and inspect
the machine state at each call. The reboot test checks both barriers
and stops at the requested entry point. The fixtures model privileged
operations and the time base.
Hardware, exception delivery and full game execution remain untested.
