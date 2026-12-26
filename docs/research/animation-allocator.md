# Character animation allocator

The later [scene and collision follow-up](scene-partials.md) matches the pool's `Alloc`.
Measurements below are those of the original batch.

AI-assisted reconstruction from the GR8E69 `AnimationAllocator.cpp` symbol group.
[`AnimationAllocator.cpp`](../../src/eala/AnimationAllocator.cpp) is one unit. `Pool`
is a class in an [unnamed namespace](../WholeFiles.md), as its linker names show, and
its members cover the 44 bytes requested by its factory.
The first two words are the reference count and virtual table of the resource
base. Other field names, including the counter at +40, describe observed use.

## Initialization and lifetime

`Animation::Init` at `0x8007fb80` uses one static 20-byte allocator and its
four-byte guard at `0x802fdfa0`. The constructor at `0x8007f730` calls
`Initializer::InitInternal(8, true)`, publishes the memory manager and creates
112 KiB and 32 KiB pools. Each backing allocation requests alignment 64
and offset 16, using the parameter interpretation in `src/ea/memalloc.cpp`. The local static cleanup and the
deleting destructor release the second resource before the first. The
base and derived destructor bodies are visible at the original inlining sites.

## Allocation

Block sizes include a 16-byte header and a four-byte footer pointing back
to the header. The size mask is `0x3fffffff`. Bit 31 marks an allocation.
Bit 30 has no established independent meaning. Requests round up to 16 bytes.
A remainder of at least 32 bytes stays on the free list and the caller gets
the tail. Freeing a block walks backwards through footers to find its list
position, then merges touching neighbors in both directions. The range
predicate accepts both endpoints, including the address just past the pool.
It does not validate the supplied pointer as the start of an allocation.

A primary miss marks overflow even if the secondary succeeds. The last
fallback is `DWI_alloc`. On the next update the allocator suppresses pool
frees during `DecacheAll`, resets both pools and clears both flags before
`EncacheAll`. External frees still go through `DWI_free`.

## Verification

The 512-byte `Free` at `0x8007f530` matches and links. The typed pointer
steps back one header before clearing the allocation flag. The adjacency
check first tests whether the first block ends at the second. Otherwise
it computes the reverse comparison as a separate Boolean result. This
reproduces the two inlined checks in the backward and forward merge loops.

`Alloc` remains a guarded comparison. Run `python3 tools/comparisons.py`
to reproduce its measurement.

| Method | Address | Target bytes | Differing bytes | Objdiff |
| --- | --- | ---: | ---: | ---: |
| Alloc | `0x8007f428` | 220 | 151 | 90.27273% |

The allocation candidate uses a different register for the split and
generates one fewer instruction. The paired PowerPC checks in
`tests/test_animation_allocator.py` exercise the inclusive bounds,
creation and destruction, splitting, exhaustion, six free orders, merging
across a newly freed gap, the external fallback and the overflow update.
Heap and cache services are stubbed. The checks do not establish behavior
for malformed blocks.
