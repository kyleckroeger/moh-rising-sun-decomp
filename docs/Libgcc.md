# GCC runtime restoration

Fifteen runtime routines restore **5,976 code bytes** from [GCC 2.95.2](https://github.com/gcc-mirror/gcc/tree/releases/gcc-2.95.2/gcc). They cover signed and unsigned 64-bit division and remainder, three 64-bit shifts, signed-64-to-float conversion, global construction, runtime termination, and integer register saves and restores. The entire function bodies match the pinned executable. They are restored library code, with AI assistance used for target adaptation and verification.

## Source and target configuration

The [provenance manifest](../config/GR8E69/libgcc-source.json) records each source URL and SHA-256. Upstream notices, the GNU GPL v2 and the runtime-linking exceptions in libgcc2.c and eabi.asm are preserved. The target configuration supplies the observed big-endian 32-bit PowerPC ABI and selects upstream portable C arithmetic with `NO_ASM`. No assembly arithmetic implementations are compiled or credited. Only the selected routines are verified.

The original ELF identifies four separate private `__clz_tab` symbols, each 256 bytes, at `0x804529f8`, `0x80452af8`, `0x80452bf8` and `0x80452cf8`. Each division/remainder unit owns one table. Their definitions and declarations receive a `.sdata2` section attribute, matching that explicit symbol/section evidence. This is a target storage annotation, not a recovered historical spelling. Table contents remain unchanged upstream data. The float-conversion helper also reproduces its 24-byte read-only constant pool.

The `L__main` unit restores the 144-byte `__do_global_ctors` and the 56-byte `__main`.
The [target header](../src/libgcc/gbl-ctors.h) reconstructs the observed reverse walk.
The first word gives the count or selects a null-terminated scan when set to -1.
The guard is in BSS at `0x804474a8`, set before any callback. This target's
`inhibit_libc` variant omits the absent global destructor entry. The original
constructor table remains external. [PowerPC tests](../tests/test_runtime_completion.py)
check both list formats, an empty list and repeated calls with stub constructors.

## Build and verification

The eleven C objects use ProDG 3.8.1 with `-O2 -G8`, selecting one upstream `L_` variant per object. The exact historical compiler release remains unproven. Native SN linking resolves the original small-data references, followed by the same complete object, linked-section and full-image checks used throughout the project. Each retained function is counted once; the 1,052 generated initialized data bytes earn no executable-code credit. The source stays shared rather than duplicating the implementation for each build variant.

The existing target configuration defines `inhibit_libc`. Under that
configuration the upstream `L_pure` body calls `__terminate` without a
diagnostic. The `L_eh` adaptation keeps the default and indirect termination
functions and omits the thread and exception machinery. The original
`__terminate_func` pointer at `0x802e0f38` belongs in initialized data.
The default handler calls the non-returning abort routine. The [PowerPC
tests](../tests/test_sn_io.py) check the pure virtual callback and the
initial value and replacement of the termination handler. They do not
invoke the real abort routine.

## Shared EABI register routines

The [assembler source](../src/libgcc/eabi-gpr.S) selects the complete
integer save and restore families from GCC 2.95.2
[`eabi.asm`](https://github.com/gcc-mirror/gcc/blob/releases/gcc-2.95.2/gcc/config/rs6000/eabi.asm).
Its [preprocessor header](https://github.com/gcc-mirror/gcc/blob/releases/gcc-2.95.2/gcc/ginclude/ppc-asm.h)
is included in full. Local changes retain the upstream notices and
definitions, add an AI assistance note and trim trailing whitespace.
The original ELF contains an `eabi.asm` file record. The precise historical
compiler and source revision are unproven.

The ProDG 3.8.1 driver preprocesses the selected assembly using
`-O2 -G8 -x assembler-with-cpp -E`. The same SN assembler and linker as
the C units produce the complete object and linked image, with stripping
disabled. The table counts each instruction once.

| Owner | Start | Last interior entry | Unique bytes |
| --- | --- | --- | ---: |
| `_savegpr_14` | `0x8026d1a8` | `_savegpr_31` | 76 |
| `_restgpr_14` | `0x8026d1f4` | `_restgpr_31` | 76 |

Each entry through register 31 starts one instruction later and shares
the rest of its routine, including the return. Register 11 points just
past the storage for the saved registers. The
[manifest](../config/GR8E69/libgcc_gpr.json) records the two owners and
34 interior entry points. The verifier checks all 36 names, bindings,
offsets and sizes in the object and every address after linking. The
interior entries earn no additional function or byte credit.

[PowerPC fixtures](../tests/test_libgcc_gpr.py) exercise all entries on
both images and check the untouched registers and memory on either side
of the range. To compare the two files directly against a GCC 2.95.2
checkout, set `GCC2952_ROOT` to the directory containing `gcc/`.

```sh
GCC2952_ROOT=/path/to/gcc-2.95.2 python3 -m unittest discover -s tests -p test_libgcc_gpr.py -v
```

Unselected libgcc code and target configurations remain unverified.
