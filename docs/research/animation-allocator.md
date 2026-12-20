# Character animation allocator

AI-assisted reconstruction from the GR8E69 `AnimationAllocator.cpp` symbol group.
These source fragments share the character task compiler profile. The local
`Pool` uses explicit receivers and the anonymous namespace's original linker
names. `AnimationPool` describes the 44 bytes requested by its factory.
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

Twenty routines totaling 1,968 bytes match. Two guarded comparisons remain
outside the linked build. Run `python3 tools/comparisons.py` to measure them.

| Method | Address | Target bytes | Differing bytes | Objdiff |
| --- | --- | ---: | ---: | ---: |
| Alloc | `0x8007f428` | 220 | 151 | 90.27273% |
| Free | `0x8007f530` | 512 | 75 | 90.65625% |

The allocation candidate uses a different register for the split and
generates one fewer instruction. Free differs in the initial header load
and the two adjacency checks. The paired PowerPC checks in
`tests/test_animation_allocator.py` exercise the inclusive bounds,
creation and destruction, splitting, exhaustion, six free orders, the
external fallback and the overflow update. Heap and cache services are
stubbed. The checks do not establish behavior for malformed blocks.
