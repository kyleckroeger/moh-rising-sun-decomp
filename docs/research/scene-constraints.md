# Scene initialization, sweeps and collision constraints

The later [scene and collision follow-up](scene-partials.md) matches `SweepAllExtents`, `SatisfyConstraints` and
both sort instances. The [vector overload of AddConstraints](../../src/geometry/AddConstraints.cpp)
now matches all 292 bytes and its four-byte literal. Assigning the record
before appending it lets the compiler reuse the temporary storage for the
by-value assignment result. The historical C++ spelling remains unknown.
The measurements below describe the original batch.

This AI-assisted reconstruction follows the GR8E69 Disc 1 revision 0 instructions
and existing [scene](../SceneNode.md), [collision](../Collision.md) and
[vector](../Matrix.md) interfaces. The seven complete functions use ProDG 3.8.1
with the existing collision and scene profiles. These are working settings,
with no claim about the historical compiler version.

| Target | Entry | Original bytes | Compiled bytes | Differing bytes | Similarity |
| --- | --- | ---: | ---: | ---: | ---: |
| CScene constructor | 0x80145e18 | 2,924 | 2,924 | 0 | Exact |
| CompareConstraints | 0x8013439c | 24 | 24 | 0 | Exact |
| AddConstraints with output vector | 0x801343b4 | 292 | 292 | 14 | 99.69863% |
| Constraint partition sort | 0x802893fc | 728 | 728 | 28 | 97.48351% |
| Scene pair partition sort | 0x80289e74 | 684 | 672 | 302 | 95.549706% |
| SweepAllExtents | 0x8014934c | 4,340 | 4,356 | 3,466 | 89.80092% |
| SatisfyConstraints | 0x80134628 | 8,872 | 8,952 | 7,305 | 86.41389% |

The first two functions enter the exact build. The other five are guarded
comparisons. The sort instantiations have individual addresses and no inferred
original file assignment. The comparison builds of their callers retain the
inlined first partition pass and use the named external recursion targets.

## Scene storage and broad phase

The 368-byte original global and the scene constructor support extending the
known layout through the six words of the command queue at +0x158. Both the
exclusions at +0x140 and this queue have count at +8, capacity at +12,
ownership at +16 and a final word at +20. The final word conventionally called
growth takes 9 and 10 here. Its purpose remains inferred. The constructor binds
three lists of up to 20 pointers, two 1,024-node extent pools, two 2,048-pair
buffers, 2,048 collisions, 2,048 exclusions and 256 commands. All ten allocations
use the same checked 28-byte label pool at 0x802a87d8. It leaves the pointers at
+4 and +0x20 untouched. Only the scene constructor's executable bytes earn
code credit.

Each axis separately clears its pair vector, finds the minimum extent, moves
it to the front and uses that sentinel to insert later extents in order. The
existing SweepExtents builds candidate pairs against the exclusion vector.
The pair sort compares the two pointers in sequence. The signed order field
travels with the pair. A pair's 16-byte stride is independent of the number
of known bytes in its payload.

## Ordering and projection

The two sort helpers share median-of-three pivot selection. Each partitions
in place, recursing on the shorter run and iterating on the longer one. They
return once a run contains at most sixteen records. Their callers finish
with an insertion pass whose first backward sweep establishes a minimum.
The separate pair and constraint copies follow the observed integer aggregate
and floating-point member accesses respectively. Compiler differences remain
in materializing the pivot and allocating temporaries. The sweep also differs
in cursor lifetimes and the order of list updates.

The vector-taking AddConstraints uses the first argument register for the
output vector. It follows contact links at +44, optionally negates the three
normal components and takes separation from +32. A full vector stops the
operation and leaves earlier appends in place. Each record is four floats.
The fourth component participates in the comparison and the plane equation.
The by-value copies in this path reflect temporary stores in the original.
Their precise C++ boundaries and stack locations remain uncertain.

The solver reads counts at +12 and +36, consistent with the first two vector
views in [the player constructor](player-lifecycle.md). It sorts by increasing
separation, then projects each correction onto the weighted right, front and
up axes of the supplied matrix. A negative plane distance produces a correction.
A second scan finds the worst residual penetration. With a nonempty second
list there are up to eight passes over both lists. The second list controls
that stopping test. The final loop tests the first list alone for up to
seventeen passes. The tolerance is 0.01. Translation is still applied if the
limit is reached. The solver's register use, temporary vectors and inlined
sorts differ. Unordered float behavior, unusual contact normals, invalid
capacities and wider gameplay effects are unverified.

[PowerPC tests](../../tests/test_scene_constraints.py) compare isolated original
and compiled functions under Unicorn. They cover constructor storage, linked
contacts, capacity failure, the partition cutoff and recursion, axis sorting
with ties, weighted corrections and contradictory planes. The allocator and
broad-phase pair production are stubbed. Original external callees can run
in the isolated comparison. No full-game run is implied.

### Actor dispatch

The two-argument `AddConstraints` selects the collision side using the
flip flag. Soldier and player contacts append an actor and the two-bit
contact field to the vector at `+0x34` before forwarding to the second
constraint group. A full actor vector returns false. Other contacts go to
the first group. The isolated routing and capacity fixture in
`tests/test_respawn_and_drawing.py` stubs the separate vector overload.
