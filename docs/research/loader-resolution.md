# Loading a level resource from memory

These AI-assisted reconstructions use the GR8E69 executable. The
[loader declarations](../Loading.md#reference-and-storage-evidence) retain
the CC0 NFS Most Wanted attribution in [NOTICE](../../src/eagl_loading/NOTICE).
The pointer cache uses the existing [STLport profile](../STLport.md).
The field and helper names describe observations in this version of the game.

| Entry | Target bytes | Compiled bytes | Objdiff similarity |
| --- | ---: | ---: | ---: |
| [Four-argument LoadFromMemory](../../src/eagl_loading/EAGLLoaderMemory.cpp) at `0x801ac190` | 500 | 500 | 100% |
| [EALA::EAGLLoader](../../src/eagl_loading/EAGLLoaderCtor.cpp) at `0x801ab444` | 1,056 | 1,056 | 96.780304% |
| [EAGL::DynamicLoader::Resolve](../../src/eagl_loading/DynamicLoaderResolve.cpp) at `0x801e9534` | 1,660 | 1,648 | 94.48675% |

All three use ProDG 3.8.1 with the existing `EAGLLoader.cpp` or `dlopen.cpp`
profile. Only `LoadFromMemory` is an exact unit. Its 36-byte allocation label
at `0x802b7f20` also matches. The constructor has 53 differing bytes in the
hash and insertion sequences, principally register choices and scheduling.
The resolver has 472 differing bytes. Register allocation, instruction ordering
and the relocation switch still differ. Both remain guarded comparisons.

## Cache and construction

The entry at `0x801ac190` takes data, size, separate relocations and a shape
directory. The older declaration at `0x801abfa0` covers a distinct overload.
The four-argument version looks up the data pointer in the same file-local map
as [the startup initializer](../../src/startup/startup_EAGLLoader.cpp).
A hit returns the cached resource and increments its reference count. A miss
requests 16 bytes with flag 1024, constructs a non-owning loader and caches a
successful result. [EAGLLoader.h](../../include/game/EAGLLoader.h) extends the
shared resource view with the ownership word at +12.

Construction requests a 48-byte `DynamicLoader` with deferred resolution.
A temporary map on the stack holds a count, 4,096 twelve-byte entries and
4,096 bucket pointers. The callback at `0x801ab060` confirms the signed-byte
hash, the arithmetic shifts and the signed remainder. A negative remainder
addresses the tail of the entry storage. Both the lookup and insertion use
that offset. The source calculates it from the start of the whole map.
There is no observed capacity check.

A non-null `EAGL::TAR` symbol beginning with `moh_tar` contributes a hash over
`RUNTIME_ALLOC::` followed by its name. The optional directory contributes
`shape_` plus each four-character name paired with its relative address.
During resolution, the loader substitutes the file-local TAR constructor
while retaining the registered destructor. It then restores the old pair and
clears the temporary map pointer. The 8-byte prefix at `0x802b7e64` is shared
with earlier code, separate from the 28-byte pool at `0x802b7e98`. Both pools
match in full. The file-local shape prefix pointer refers to `0x802b7e6c`.

## Relocation and symbol resolution

`Resolve` marks the handle before searching other loaders. The loader's own
resolved flag is set after constructor dispatch. Section type 9 contains
little-endian eight-byte relocation records. The section links have already
been rebased by [Initialize](../../src/eagl_loading/DynamicLoaderInitialize.cpp).
Each successful external lookup caches the result relative to section 1 and
retries the symbol. Its `st_other` value records the source in search order.

| Value | Successful source |
| ---: | --- |
| 2 | Another loader via the file-local `dlsym` |
| 3 | The handle's search callback |
| 4 | Global symbol pool |
| 5 | Runtime allocation constructor |

A runtime constructor receives the name without the allocation prefix, the
loader, auxiliary and ownership outputs, and the original name. Owned non-null
results add a node to the destructor chain. Missing names are deduplicated by
pointer up to 32 entries. Diagnostics continue into relocation and constructor
dispatch. Every destination word is byte-swapped, including for unsupported
types. The input's MIPS jump and halfword operations survive in this GameCube
executable. The complete 1,116-byte diagnostic pool at `0x802be2d4` matches.

## Checks

After reconstruction and comparison builds, run
`PYTHONPATH=tests python3 -m unittest test_loader_resolution -v` with Unicorn.
[The fixtures](../../tests/test_loader_resolution.py) compare original and
compiled PowerPC code on cache hits and misses, constructor failure and cleanup,
filtered TAR names, duplicate negative shape hashes, all four lookup paths,
owned and borrowed runtime objects, repeated missing symbols, relocation
types 0 through 12 and 17, and repeated resolution. They use synthetic memory
and stubbed services. They do not exercise a level in Dolphin.
