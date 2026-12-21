# GCC runtime restoration

Thirteen runtime helpers restore **5,824 code bytes** from [GCC 2.95.2](https://github.com/gcc-mirror/gcc/tree/releases/gcc-2.95.2/gcc). They cover signed and unsigned 64-bit division and remainder, three 64-bit shifts, signed-64-to-float conversion, global construction and runtime termination. The entire function bodies match the pinned executable. They are restored library code, with AI assistance used for target adaptation and verification.

## Source and target configuration

The [provenance manifest](../config/GR8E69/libgcc-source.json) records each source URL and SHA-256. Upstream notices, the GNU GPL v2 and libgcc2.c's runtime-linking exception are preserved. The target configuration supplies the observed big-endian 32-bit PowerPC ABI and selects upstream portable C arithmetic with `NO_ASM`. No assembly arithmetic implementations are compiled or credited. Only the selected routines are verified.

The original ELF identifies four separate private `__clz_tab` symbols, each 256 bytes, at `0x804529f8`, `0x80452af8`, `0x80452bf8` and `0x80452cf8`. Each division/remainder unit owns one table. Their definitions and declarations receive a `.sdata2` section attribute, matching that explicit symbol/section evidence. This is a target storage annotation, not a recovered historical spelling. Table contents remain unchanged upstream data. The float-conversion helper also reproduces its 24-byte read-only constant pool.

The `L__main` unit restores the 144-byte `__do_global_ctors` and the 56-byte `__main`.
The [target header](../src/libgcc/gbl-ctors.h) reconstructs the observed reverse walk.
The first word gives the count or selects a null-terminated scan when set to -1.
The guard is in BSS at `0x804474a8`, set before any callback. This target's
`inhibit_libc` variant omits the absent global destructor entry. The original
constructor table remains external. [PowerPC tests](../tests/test_runtime_completion.py)
check both list formats, an empty list and repeated calls with stub constructors.

## Build and verification

All eleven objects use ProDG 3.8.1 with `-O2 -G8`, selecting one upstream `L_` variant per object. The exact historical compiler release remains unproven. Native SN linking resolves the original small-data references, followed by the same complete object, linked-section and full-image checks used throughout the project. Each retained function is counted once; the 1,056 generated data bytes earn no executable-code credit. The source stays shared rather than duplicating the implementation for each build variant.

The existing target configuration defines `inhibit_libc`. Under that
configuration the upstream `L_pure` body calls `__terminate` without a
diagnostic. The `L_eh` adaptation keeps the default and indirect termination
functions and omits the thread and exception machinery. The original
`__terminate_func` pointer at `0x802e0f38` belongs in initialized data.
The default handler calls the non-returning abort routine. The [PowerPC
tests](../tests/test_sn_io.py) check the pure virtual callback and the
initial value and replacement of the termination handler. They do not
invoke the real abort routine.

Unselected libgcc code and target configurations remain unverified.
