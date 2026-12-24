# Card interface lifecycle and REAL support

> The [library follow-up](library-partials.md) has since matched most of the partial
> functions below. The measurements here record the original batch.

This AI-assisted continuation of [card-support.md](card-support.md) reconstructs
**20 functions / 2,848 original code bytes**: eleven exact functions (1,148 bytes)
and nine measured partials (1,700 bytes). It connects interface startup, message
delivery and directory searches with the previous driver work, and reconstructs
related device and REAL utility routines. No external decompilation source was
imported.

## Evidence and compiler profiles

The target is the pinned GR8E69 Disc 1 `MOH3RDVD.ELF`, SHA-256
`fc9aeb766e79f58d2db8e6bd205c76a385952eab7e532c2f13809d3371283073`.
The source follows its symbols, instructions and static data, with local Ghidra
exports used as research aids. Bulk exports, native objects and experiments stay
ignored. Names of fields, helper views and unknown virtual slots are descriptive;
they are not recovered historical declarations.

The card units use the accepted `gc_interface_thread.json` ProDG 3.8.1 profile:
`-O2 -G8 -fno-exceptions -fno-implicit-templates -fno-strength-reduce`.
The REAL utilities use the existing `ea_exit.json` / `ea_ipad.json` profiles with
the same flags and their established include paths. The CODEC destructor uses
`ea_rcmp_mad_codec.json`'s existing `-G0` profile. These are shared working profiles,
not proof of the original compiler release. No function-specific flags are added.

| Exact function(s) | Original entry | Code bytes |
| --- | --- | ---: |
| `InterfaceImp` constructor | `0x802167dc` | 160 |
| `BaseInterface` destructor | `0x80295920` | 52 |
| `GCInterface::GetMessage` and generated cleanup callback | `0x8020dd24`, `0x8020dd38` | 376 |
| Local `WildCardCompare` | `0x80214734` | 228 |
| Default `CMCDevice` constructor | `0x801a7010` | 56 |
| `CMCDevice` destructor | `0x801a739c` | 52 |
| `USTR_length`, `USTR_copy`, `USTR_ncopy` | `0x802175c4`, `0x802175ec`, `0x80217614` | 160 |
| `RCMP::CODEC` destructor | `0x80295954` | 64 |

The default device constructor and InterfaceImp constructor are independently
linked fragments. Their larger source files retain them as explicit exact
comparison context for their partial neighbors, without duplicate credit.

| Partial function | Original bytes | Native bytes | Objdiff similarity |
| --- | ---: | ---: | ---: |
| `InterfaceImp` destructor | 108 | 108 | 82.96% |
| `GCInterface` constructor | 388 | 380 | 86.20% |
| Parameterized `CMCDevice` constructor | 92 | 88 | 51.91% |
| `CMCDevice::Init` | 232 | 232 | 54.53% |
| `REAL_addexit` | 112 | 92 | 51.75% |
| `REAL_removeexit` | 80 | 56 | 48.75% |
| `CPU_detect` | 80 | 80 | 86.20% |
| `iPAD_restore` | 156 | 148 | 61.54% |
| `GCInterface::Find` | 452 | 452 | 97.91% |

All partial bodies remain under `DECOMP_COMPARE` and outside the verified image.
Differences include register allocation, store scheduling, loop forms and an
out-of-line destructor in place of inlining. Whole-function sizes and generated
storage are accounted for; similarity does not establish semantic equivalence.

## Static storage and verification

GetMessage owns the complete 148-byte `sMsg` object at `0x804099e0` and its
four-byte initialization guard at `0x80451f34`, under the original
`gc_interface.cpp` file record. Find owns the 28-byte `findFileInfo` at `0x8040a310`
and its guard at `0x80451f3c`, under `tasks.cpp`. Their local symbol sequence
suffixes may differ, but stable names, guard indices, bindings, addresses and
original extents must agree.

ProDG 3.8.1 emits `.space 4` and `.size` for the small guard; NgcAs leaves its
symbol size as zero in both native object and native link. The new explicit
`standalone_small_bss_guard` option admits only that narrow shape: one local
compiler guard, occupying an entire four-byte, four-aligned NOBITS `.sbss`
section, under this compiler profile. The verifier checks the native object and
native link independently and compares the inferred section-wide extent against
an independently sized original guard in the pinned file record. It does not
rewrite native symbols. Unrelated unsized labels, extra aliases, other sizes,
wrong indices, wrong ownership and undeclared guards still fail.

Comparison diagnostics now preserve BSS as NOBITS, including its symbols and
extents. The original wrapper passes the normal complete-unit verifier; the
native wrapper checks storage type, size, flags and symbols without inventing
file bytes for BSS. Initialized data still must match completely. BSS/data earns
no executable-code credit. See [the comparison contract](../Progress.md).

Other newly owned data is the complete 240-byte BaseInterface vtable at
`0x802edb70`, the complete 64-byte CODEC vtable at `0x802edcb8`, the 16-byte
`Memcard Stack` pool at `0x802bf550`, and the 16-byte `Gekko PowerPC` pool at
`0x802bf6cc`. Unknown pure-virtual slots are explicit placeholders; their method
signatures are not recovered APIs and no calls through them are introduced.

The CODEC destructor inlines its class-specific delete callback. The compiler
also emits an unused 44-byte out-of-line delete helper absent from the original
symbol table. The manifest explicitly inventories that absent inline copy and
the native linker removes only it. No original function or data is discarded,
no target ranges are clipped, and no native instruction or object is patched.

## Scoped behavior

InterfaceImp copies the four configuration callbacks, constructs its Locale,
sets the reference count at `+28` to one, clears its 28-byte mutex at `+32` and
creates that mutex. Destruction preserves mutex/Locale/base destruction order
and the observed 60-byte sized deletion. GCInterface startup clears shared card
and thread state, attaches its Locale to both messages, constructs a 712-byte
driver, allocates the 4,096-byte stack, creates the mutex/thread and initializes
the block calculator with the driver's sector size. Allocation failure is not
silently converted into a new error path.

GetMessage advances the timer only while active, constructs the static message
once and registers its cleanup, then resets the same message on every call.
When a pending task message exists, it locks, reloads that pointer, assigns the
whole message while preserving the destination vptr, clears the pending pointer
and unlocks. A null result does not imply that static message storage was left
untouched. The fixture also checks a pending pointer changed by lock or atexit
callbacks, repeated calls, and atexit failure without repeated initialization.

Find starts with message ID 25/result 11, clears the filename, initializes its
static enumeration record once, and chooses FindFirst or FindNext. It retries
entries rejected by the wildcard matcher and copies the first match's name,
length, time, company and game code. Failure leaves the default result rather
than forwarding the final driver error. The game code is a four-byte store at
message offset `+0x4e`; the scoped byte array and cast retain that observed
unaligned operation. Filename copying keeps the original unbounded strcpy.
The matcher supports `*` backtracking and `?`, and returns the signed remaining
pattern character in its final mismatch path rather than always returning one.

The CMCDevice lifecycle view uses a field-free virtual base to express the
observed vptr at zero; it does not assert historical inheritance. Its layout is
160 bytes under the target ABI, including four-byte boolean state fields. The
default constructor leaves name and block counts untouched. The parameterized
constructor ignores its first numeric argument, truncates the second into the
16-bit slot, and clears the block/state fields. Init assigns two temporaries
while preserving each destination's vptr. The name bytes are not initialized by
the real constructor; tests seed complete temporary records through a constructor
stub when checking assignment, rather than asserting arbitrary stack contents.

The REAL helpers preserve first-free callback registration, duplicate suppression
and first-match removal across 64 slots; UTF-16 copy always writes a terminator,
even for zero/negative limits.

[`CPU_detect`](../../src/ea/cpu_detect.cpp) reads the core clock word at
`0x800000fc` using the ProDG absolute address attribute. A zero high word
followed by the unsigned rate suggests a 64-bit field. The original type
is uncertain. Returning the unsigned rate in `r3` matches all 80 code bytes
and the 16-byte name literal. The boot caller ignores the result. Tests
compare the return value and complete 24-byte record for four clock rates
up to `0xffffffff`.

Pad restoration runs only when `giPADStarted` is zero. It restores sampling
state, clears both four-controller arrays and marks every error byte as -1.
[`iPAD_restore`](../../src/ea/ipad_restore.cpp) now matches all 156 bytes
at `0x80217068`. A single-pass block groups the raw array base and
signed error value with the four assignments to each array. ProDG sets
up the visible array address before the raw address. Tests compare both
arrays and the call sequence even if the callback changes the start flag.

CODEC destruction uses the free callback at `rcmp_sys + 4` when the hidden deleting-destructor flag
requires it. These scoped views do not establish complete library APIs.

## Validation

`tests/test_card_lifecycle.py` adds twelve groups with **680 original/native
PowerPC case pairs**, including repeated-message sequences, initialization guards,
callback mutations, virtual-pointer preservation, allocation results, wildcard
searches, UTF-16 bounds/aliasing, callback-table saturation and destructor flags.
It compares relevant memory, return values and external service traces. Card
hardware, allocation and thread services are stubbed; this is not an emulator
boot, gameplay test or physical-card validation.

`tests/test_comparison_bss.py` adds public guard-shape rejection tests and
original-dependent storage/ownership mutations and diagnostic-wrapper checks.
The latter reject wrong names, addresses, sizes, bindings, types, guard indices,
file scope and missing opt-in, as well as a truncated enumeration object.

```sh
python3 tools/baseline.py
python3 tools/reconstruct.py
python3 tools/comparisons.py
scratch/script-pool/venv/bin/python3 -m unittest discover -s tests -v
python3 tools/progress_report.py --capture
python3 tools/progress_report.py
```

The original-object baseline independently reproduces the 2,860,576-byte derived
DOL, SHA-1 `6abed07aefb9be8cb2cd3c4e0fa53a1fde8db04d`. The complete source build
reproduces that image and passes allocated-byte/load-layout checks. All
**2,647 accepted units** verify, including the eleven new exact functions.
Linked coverage is **1,348,452 bytes / 54.110541%**, comprising 956,236
reconstructed-game and 392,216 restored-library bytes across 7,123 functions.
The nine partials add no exact coverage. All **173 registered comparison units**
compile and pass complete output/dependency/storage accounting.

All **299 local tests** pass with Unicorn enabled and no skips. The complete
discovered suite ran once in 28 disjoint groups with four workers: seven TRC
groups, eight previous card-support groups, twelve new lifecycle groups, and
the other 272 tests (including all four new BSS safeguards). TRC groups used
completed comparison outputs while the exact build ran; the other tests started
after that build completed. The serial discovery command above runs the same
suite.

The public snapshot is captured only after full local verification, rechecking
all accepted units and recompiling all registered comparisons. CI validates the
snapshot inputs and exports the progress report; it does not rebuild the game.

## Follow-up

The interface's file-level static initializer and complete static task ownership
remain original. The exact message-delivery and wildcard functions, together
with the maintained Find partial, provide tested components for deeper save-flow
integration. Partial matching of constructors, cleanup and platform wrappers
remains separate work.
