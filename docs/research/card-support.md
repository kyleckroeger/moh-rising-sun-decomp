# Memory-card driver and localization support

> The [library follow-up](library-partials.md) has since matched most of the partial
> functions below. The measurements here record the original batch.

This AI-assisted continuation of the [TRC task work](card-trc.md) reconstructs
**21 functions / 4,088 original code bytes**: 15 exact functions (1,124 bytes)
and six measured partials (2,964 bytes). These are supporting routines called by
the existing save/load handlers. No external decompilation source was imported.

## Evidence and ownership

The target is GR8E69 Disc 1 `MOH3RDVD.ELF`, SHA-256
`fc9aeb766e79f58d2db8e6bd205c76a385952eab7e532c2f13809d3371283073`.
Original symbols, instructions, static data and local Ghidra exports establish
the functions and accessed fields. Exports and compiler experiments stay ignored.
All units use the accepted `gc_interface_thread.json` ProDG 3.8.1 profile:
`-O2 -G8 -fno-exceptions -fno-implicit-templates -fno-strength-reduce`.
The historical compiler release remains unproven.

| Exact function(s) | Original entry | Code bytes |
| --- | --- | ---: |
| `Locale` constructor/destructor | `0x80216988`, `0x802169a4` | 80 |
| `Locale::SetTrcFile` | `0x802169d8` | 8 |
| `Locale::GetWstrLength` | `0x80216df4` | 48 |
| `GCMessage` destructor | `0x802951b4` | 52 |
| `GCMessage::LcGetSlotString` | `0x802953e0` | 20 |
| Both `GCInterface::GetCardName` overloads | `0x8020f170`, `0x8020f1a0` | 232 |
| `DeviceDriver` destructor | `0x80295728` | 56 |
| `BlockCalculatorImp` constructor | `0x8021659c` | 68 |
| `BlockCalculator` base destructor | `0x80295218` | 52 |
| `InterfaceImp::AddRef` / `Release` | `0x802168e8`, `0x802168fc` | 160 |
| `GCDriver::FindFirst` / `FindNext` | `0x80215de0`, `0x80215e5c` | 348 |

Native data has explicit ownership: Locale's 24-byte vtable at `0x802edc60`,
GCMessage's 24-byte vtable at `0x802ed860`, DeviceDriver's 24-byte vtable at
`0x802eda20`, BlockCalculator's 48-byte vtable at `0x802ed998`, the 4-byte card-name
signature pool at `0x802bf5b0`, and both slot strings in 8 bytes of small data at
`0x80451288`. FindNext owns the complete 108-byte `statInfo` BSS object at
`0x8040a32c`, checked against its original local symbol and `gc_driver.cpp` file
record. The lifecycle partial owns the 32-byte allocation-label pool at
`0x802bf640` and GCDriver's 24-byte vtable at `0x802ed9c8`. Descriptor vtables and
the previously reconstructed derived block-calculator vtable are dependencies,
not newly generated storage. Data/BSS earns no code credit.

The DeviceDriver destructor's class-specific sized delete is inlined in the
matching target body. ProDG also emits an unused 32-byte out-of-line copy absent
from the original symbol table. Its manifest explicitly inventories this absent
inline function and removes only that unreferenced copy through the native linker;
the verifier checks absence from the original. No original function is discarded,
no target range is clipped and no native output is patched.

The slot-string helper is a separate exact unit. The message-options comparison
retains it as explicitly declared, byte-exact context, with its complete small
data, and earns no second credit for that helper.

## Scoped interfaces and behavior

Member names are descriptive reconstructions, not recovered original field names.
`RealmcLocale.h` describes only the accessed locale and message layouts; message
storage between `+0x34` and `+0x6c` remains unknown. Locale has its file pointer at
zero and vptr at `+4`; GCMessage's vptr is at `+0x90`. Message formatting receives
its Locale pointer at `+0x6c`, argument count at `+0x70` and seven argument slots
from `+0x74`.

`RealmcDriverLifecycle.h` is an independent construction view. It preserves the
three 228-byte descriptors from `+8`, full 48-byte FileInfo records, config at
`+0x2b8`, work and sector buffers at `+0x2bc/+0x2c0`, and final CardID at `+0x2c4`.
The observed sized deletion is 712 bytes. Constructor ordering includes each
base/derived descriptor Clear call before allocating the two labelled buffers;
allocation failure is not specially handled. Destruction reloads config between
free callbacks, then performs base destruction and conditional sized deletion.

Enumeration records the current FindInfo pointer at driver `+4`, clearing its
name, length, timestamp, index, game code and company code on FindFirst. FindNext
checks indices through 126 inclusive, yields after every status attempt, retries
busy, increments the index before converting the result, and skips failed
entries. A returned name points into the shared static CARDStat record; a later
scan overwrites it. These fields do not establish an on-disc format.

OpenFile preserves descriptor exhaustion without touching the caller's output,
normal versus sports-card handling, read versus create mode, retry/yield order,
card-result conversion, header verification/writing and close/rollback on header
failure. CARDGetStatus's result is ignored after a successful open. A failed
sports-file lookup retains the previous raw card result; the reconstruction does
not introduce a new timeout or cancellation policy.

Locale formatting consumes up to the caller-supplied signature length into the
original seven-slot stack array. The existing callers use at most seven arguments;
there is no newly added length validation. The original legacy varargs macro
reads `c` directly as a char despite C/C++ default argument promotion. `d`, `p`
and `s` consume their corresponding argument types; unknown signature characters
do not advance the argument list. Only decimal and UTF-16 string substitutions
produce output. Quotes are stripped, each percent consumes the next wide code
unit as a one-digit argument index, and the five-buffer ring advances only after
a non-null lookup. The original signed-minimum formatting and lack of bounds
checks are preserved; the partial is not a general-purpose safe formatter.

The length/card-name helpers deliberately retain the original mixed widths:
GetString returns 16-bit text, while GetWstrLength scans 32-bit `wchar_t` values.
GetCardName clears `length * 4` bytes but bounds the final byte copy by `length`.
The wrapper passes 192 although the original `sCardName` symbol reports 192 bytes;
this does not establish that symbol as a sufficient buffer allocation. The
reconstruction declares that external array without an inferred extent and does
not silently correct the original operations.

LC_SetOptions preserves the unusual bit order (256 before 128), task-dependent
IDs, total count even when more than four choices are present, and formatting
only for argument counts 0, 1, 2, 3, 4 or 7. Counts 5/6 and other values leave
the old main text untouched. It reloads the option count after the main text
callback, then uses that cached count for up to four button strings.

InterfaceImp uses a scoped virtual-call view: reference count at `+28`, a
pre-release callback at vtable slot 248 and deleting destructor at slot 224,
including virtual `this` adjustments. Release invokes the callback before
reducing the count, clears the global interface only if it points to this object,
and returns a count reloaded after destruction. The exact source preserves that
last original operation; the view does not claim a complete class definition or
portable lifetime semantics.

## Partial measurements

The six partial bodies remain guarded by `DECOMP_COMPARE` and excluded from the
verified image. Their complete native functions and generated data are measured;
similarity does not earn exact credit. Remaining differences include register
allocation, scheduling and explicit base-destructor calls in place of inlining.

| Partial function | Original bytes | Native bytes | Objdiff similarity |
| --- | ---: | ---: | ---: |
| `Locale::GetString` | 1,044 | 1,032 | 79.57% |
| `GCMessage::LC_SetOptions` | 820 | 812 | 96.43% |
| `GCDriver::OpenFile` | 588 | 616 | 46.99% |
| `GCDriver` constructor | 332 | 332 | 94.69% |
| `GCDriver` destructor | 128 | 128 | 85.63% |
| `BlockCalculatorImp` destructor | 52 | 48 | 87.23% |

## Validation

`tests/test_card_support.py` compares original and native PowerPC execution across
eight groups with **3,748 original/native case pairs**: locale substitutions/ring wrap, option masks and argument counts,
helpers/destructor flags, card names, driver lifecycle, reference counting,
enumeration, and opening/creation/error paths. It compares returned values,
complete relevant memory, callback order and callback-time state, including
adjusted virtual calls and callbacks that replace config or change a reference
count. The fixture distinguishes a branch into the longer OpenFile epilogue from
a call to the overlapping original WriteHeaderData address; native instructions
are not modified.

External card hardware, allocation and other services are stubbed. Tests do not
establish a game boot, gameplay behavior, physical-card compatibility or behavior
for arbitrary malformed format strings and pointers.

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
also reproduces that image and passes the allocated-byte/load-layout checks.
All **2,639 accepted units** verify, including all 15 newly linked functions.
Linked coverage is **1,347,304 bytes / 54.064474%**, comprising 955,088
reconstructed-game and 392,216 restored-library bytes, across 7,112 functions.
The six partials add no exact coverage. All **165 registered comparison units**
compile and pass complete output/dependency/data accounting.

All **283 local tests** pass with Unicorn enabled and no skips. The full discovered
suite ran once across sixteen disjoint groups with four worker processes: seven
TRC groups, eight new support groups and the other 268 tests. The TRC groups used
completed comparison outputs while the exact build ran; tests requiring the
rebuilt image started after that build finished. The serial discovery command
above runs the same suite.

The public snapshot is captured only after complete local verification. CI checks
that snapshot and exports the progress report; it does not rebuild the game or
rerun proprietary compilers.

## Follow-up

The interface Find wrapper, its complete static record/guard ownership, the
interface constructor and GetMessage remain connected targets. Locale/message
formatting now has independently tested implementations available for deeper
save-flow integration checks. Matching the six maintained partials remains
separate work; their body sizes and generated data are already accounted for.

The [interface lifecycle continuation](card-interface-lifecycle.md) now reconstructs
the interface constructor, Find and GetMessage, including complete local static
object/guard ownership. The file-level static initializer remains future work.
