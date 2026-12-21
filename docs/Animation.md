# EAGL animation reconstruction

The animation work adapts the public NFS Most Wanted reconstruction to Rising
Sun's older `EAGLAnim` interface. It includes scalar/vector delta decoding,
compressed channels, composition, events, skeleton poses, run blending, raw and
cyclic channels, allocation support and stateless control interfaces. The first
two delta-compressed animation decoder units cover
22 functions and 15,012 executable bytes: `FnDeltaF1` contributes 6,388 bytes and
`FnDeltaF3` contributes 8,624. Each generated 184-byte virtual table and 80-byte
constant pool is checked separately and earns no code credit. AI assistance from Codex and Claude Code was
used for reconstruction and review.

## Reference and target evidence

The reference is [dbalatoni13/nfsmw at revision
1f2cdd7996791c81a580b3f7b36b44d4f9f6719c](https://github.com/dbalatoni13/nfsmw/tree/1f2cdd7996791c81a580b3f7b36b44d4f9f6719c/src/Speed/Indep/Src/EAGL4Anim).
Its CC0 license and attribution are preserved in
[`src/eagl_anim/NOTICE`](../src/eagl_anim/NOTICE) and
[`LICENSE.nfsmw`](../src/eagl_anim/LICENSE.nfsmw). This is reconstructed game code,
not restored SDK/library credit. Reference names are useful reconstruction names;
they do not establish original Rising Sun member spelling.

Original mangled symbols establish the classes and method interfaces. The
`FnDeltaF1` constructor, destructor and evaluators independently establish a
48-byte object: previous key/block/value fields at `0x10`/`0x14`/`0x18`, next
key/block/value fields at `0x1c`/`0x20`/`0x24`, a mask pointer at `0x28`, and a
pointer to 16-byte unquantization records at `0x2c`. The deleting destructor
passes 48 to the original allocation callback. The base constructor zeroes its
unknown word at offset four and animation pointer at offset twelve. The unknown
word's original type remains unspecified.

The memory-mapped animation header occupies twenty bytes before its per-bone
records in both formats. The original accesses establish the index/time pointers, frame and bone
counts, bin-length exponent and constant-bone count. Each following `DeltaF1` record has
two floats and two unsigned halfwords, with a twelve-byte stride. Physical
samples are unsigned halfwords; delta samples are bytes. Arithmetic and integer
conversion order follow the target, including signed promotion during sample
unquantization and unsigned conversion in direct frame-count casts.

The original `BoneMask` copy constructor at `0x801eddc8` copies 32 bytes, supporting
the eight-word mask view independently of the reference. Masked evaluation uses
an eighty-byte temporary index array, established by its stack accesses. No new
bounds checks are added. Base and memory-manager virtual-slot ordering is checked
against the original tables. The default base implementations and memory-map methods are now reconstructed;
allocation callbacks remain external original context.

## Three-component decoder

`FnDeltaF3` uses the same 48-byte object layout with animation type 20; the
`FnDeltaF1` constructor stores type 21. Its value buffers contain 16-byte `COORD4`
elements, with three components used, and its decoded range records occupy
48 bytes. Each encoded per-bone record has a 36-byte stride: three physical
minimum floats at offset zero, three range floats at twelve, and unsigned
halfword minimum/range triplets at twenty-four and thirty. Original allocation
sizes, accesses and the three-iteration decoding loop support these layouts.
The coordinate declarations reuse the established [transform interface](Rendering.md).
Reference field names remain descriptive; there is no claim to original member names.

Both evaluators recover physical samples at bin boundaries, accumulate forward
or reverse deltas, cache the adjacent sample and interpolate when required.
The masked evaluator preserves the original mask-cache invalidation and constant
bone handling. The target's expression order is preserved, including differences
between its masked and unmasked interpolation formulas. In `EvalSQT`, one shared
frame-loop counter and the original pointer/index update order are needed to
reproduce the compiler's scheduling. These source decisions follow the target
instructions; no register pins or instruction substitutions are used.

## Compilation and verification

The working profile is ProDG 3.8.1 with `-O2 -G0 -fno-exceptions
-fno-implicit-templates`. It is not proof of the original compiler release.
The compiler emits the virtual tables in their native named
`.gnu.linkonce.d._vt.Q28EAGLAnim9FnDeltaF1` and
`.gnu.linkonce.d._vt.Q28EAGLAnim9FnDeltaF3` input sections. The linker resolves each
weak object to the original global binding. The manifest places that complete
section at the original `.data` address; there are no instruction or object
patches.

The verifier permits only named native vtable sections for this additional data
mapping. It checks the complete original object, compiler ownership and binding,
linked ownership and original binding, allocated-section flags, relocations,
external definitions and all bytes. Mutation tests reject partial/moved vtables,
altered metadata and attempts to map arbitrary link-once sections or code.
Existing code and BSS mapping restrictions remain in force.

The shared class declarations describe the checked interface and storage needed
by these fragments. Exact historical header organization and visibility remain
unknown. Undecompiled animation formats earn no credit.
Complete-image verification is required before snapshot publication; no animation
runtime or emulator testing has been performed.


## Composition, masks and base methods

`CompoundChannel` adds 19 functions and 4,604 code bytes, with its complete
80-byte constant pool checked separately. Its map prefix has attributes at four,
unsigned halfword channel/frame counts at eight/ten, then a variable pointer
array. The function object is 28 bytes: inherited map at twelve, channel array
at sixteen, four-byte FPS-enable flag at twenty and byte FPS at twenty-four.
Its deleting destructor and all evaluators independently support this storage.

The composition routines initialize and dispatch subchannels through the original
memory-manager slots. They preserve the original new-map-before-cleanup order,
reverse iteration and non-short-circuit accumulation of child results. The
attribute helper retains a two-byte ID, its by-value copies and the returned
pointer slot's high byte for FPS. Reference member names remain descriptive.
The composition vtable stays original context under a scoped native interface
pragma; no generated data is silently removed.

The six `BoneMask` functions add 524 bytes. Construction, complement, equality
and bit mutation agree on eight 32-bit words. Separate constructor and operation
fragments preserve the compiler's inline constructor copies without duplicate
credit. Seventeen default `FnAnim` methods add 128 bytes; their no-op, false and
null results are present in the original, not placeholders for unfinished code.
Six `FnAnimMemoryMap` methods add 120 bytes.

The recovered base destructor corrects the initial allocator placement:
`FnAnimMemoryMap` performs ordinary deletion, while the decoded leaf classes
use the EAGL free callback. The class-body allocation include now belongs to those
leaf classes. Both previously accepted delta decoders remain byte-identical after
this correction. The original macro/header organization is still unknown.

## Compressed scalar and quaternion channels

`DeltaCompressedData` contributes four functions and 3,592 code bytes; `DeltaChan`
contributes 25 functions and 9,136 bytes. Their complete 32/128-byte constant pools
also match. The former has a four-byte count/quantization prefix followed by
12-byte minimum/range/initial-value records and the delta stream. The latter's
plain and keyed maps have variable index arrays starting at ten and fourteen;
rounded C++ object size is not used as serialized-header length.

Constructors, buffer accesses and deleting destructors support the two 36-byte
function-object layouts. Scalar and quaternion evaluators retain their cache,
mask and interpolation behavior. The target reallocates when the new DOF count
is greater than or equal to the previous count; this is not changed to a
conventional capacity check. The indexed four-bit decoder retains its unusual
initial nibble selection. Masked decompression supports the two observed sample
widths only.

Key-time index minus one denotes the implicit initial sample at time zero.
The equivalent expression `lowKey - 1 == -1` preserves the original compiler's
separate comparison in the four keyed evaluators. The source retains this index
interpretation rather than substituting machine instructions. Masked evaluation
uses an eight-bit bone index; bone enumeration retains its observed 16-bit result.
Original vtables remain external context for these channel fragments.

Four derived channel destructors add 768 bytes at `0x80293368`–`0x80293668`:
`FnDeltaLerpChan`, `FnDeltaQuatChan`, `FnKeyLerpChan` and `FnKeyQuatChan`.
Each releases the previous-value buffer and DOF mask independently when non-null,
then invokes `FnAnimMemoryMap` destruction with a zero deletion flag. If the
incoming deletion flag's low bit is set, it finally calls `EAGLFree` with the
object pointer and size 36. The target installs the appropriate plain/keyed base
vtable before buffer cleanup. No additional derived fields are implied.

`DeltaChanDestruction.cpp` supplies scoped inline copies of the two already
reconstructed base destructor bodies so ProDG can inline inherited cleanup into
the four empty derived destructors. The out-of-line base bodies remain in
`DeltaChan.cpp`; their behavior must stay synchronized. This follows the native
compilation-fragment approach used for the channel and BoneMask interfaces,
not a recovered historical header boundary. The resulting object contains exactly
the four expected functions, with no generated allocated data, extra base
functions or discarded code. It uses the existing ProDG 3.8.1 animation profile.

Isolated PowerPC fixtures compare original and compiled destructors in 576 cases:
both nullable buffers, six deletion flags, signed virtual-call adjustments, and
memory-manager replacement after the first buffer free. They check call order,
the 36-byte object-free argument, object guards and preserved registers/stack.
External callbacks are stubbed; this does not test the game or allocator runtime.

## Event and allocation support

The event, bank, allocator, scratch-buffer and raw-pose support fragments add
35 functions and 4,028 code bytes. Each complete generated constant pool is
checked. Event traversal retains looping and cached-time behavior. CSIS records
have an eight-byte event, a twelve-byte dictionary prefix with variable metadata,
and a sixteen-byte parameter view. The original function reserves a 255-integer
parameter buffer. Raw event records occupy sixteen bytes after their eight-byte
channel prefix. Original handler accesses place the successor at zero and native
virtual pointer at four; no handler storage beyond the observed interface is
inferred. Both function wrappers have 24-byte extents established by deletion.

`AnimBank` describes only its observed twenty-byte prefix. Factories use the
original embedded object offsets: minus 24 for stateless formats and minus 16
for pose animation. They call through the established base interface. Compound
construction initializes the independently established 28-byte object. Type-ID
copies and destruction retain the observed halfword temporary.

Memory-pool fragments reconstruct allocation, cleanup, indexed free, usage and
map-based factory behavior. Embedded animation types bypass deletion; ordinary objects
retain the original virtual destruction followed by type-based free. The named
free-list storage has 26 pointers but its size table has only 25 halfwords; these
extents are deliberately not conflated. The manager deleting destructor passes
four bytes. Original pool storage remains external.

Scratch buffers have twelve-byte records and a named three-record global array.
Freeing decrements the reference count first and clears only the buffer pointer.
Raw-pose initialization preserves its two variable signature tables, native helper
addresses and invalid-type diagnostic. Its map prefix is sixteen bytes; the
function wrapper is twenty bytes, independently established by deletion. The
interpolated raw-pose evaluator remains original context; the completed frame
evaluator and six transformation helpers are described below.

## Stateless control interfaces

The stateless F3 and quaternion control fragments contribute ten functions each,
852 and 896 code bytes respectively. Each complete native 184-byte vtable and
8-byte conversion constant pool also matches. The F3 fast evaluator is linked from source. See [F3 sampling](#stateless-f3-sampling)
and the [Q comparison source](#partial-stateless-quaternion-evaluators) for the remaining evaluators.
A matching control fragment does not imply decoded format coverage.

Both function objects occupy 24 bytes, with previous-key halfword at sixteen,
FPS-enable/FPS bytes at eighteen/nineteen and mask pointer at twenty. The Q
constructor initializes the previous key; F3 does not. F3's serialized prefix
holds key count at sixteen and byte bone counts at eighteen/nineteen. Q has a
companion F3 function pointer at sixteen, then key/bone counts at twenty through
twenty-three. Q's bone enumerator forwards to that companion when present.
F3 frame-count conversion retains unsigned-halfword truncation; Q uses a signed
integer result. These differences are established by the original instructions.
All formats remain runtime untested.

### Partial stateless quaternion evaluators

`src/eagl_anim/FnStatelessQEval.cpp` maintains `EvalSQT` and `EvalSQTMask` under
`DECOMP_COMPARE`, inheriting the accepted Q control profile. Their original sizes
are 1,480 and 900 bytes; native output is 1,476 and 900 bytes, with the second
entry four bytes early. Objdiff similarity is 92.24% and 97.22%, respectively.
Both remain partial, with no exact or linked credit. The full 24-byte constant
pool at `0x802bf228` matches; there are no discarded functions or emitted vtables.

The existing 24-byte Q map is followed by four unsigned halfwords per animated
bone per key, then constant-bone data. Constant indices follow animated indices.
Each component expands to float bits as
`((value & 0x8000) << 16) | ((value & 0x7fff) << 15)`. The guarded helpers and
temporary union are reconstruction choices. The pinned NFS reference supplies
attributed names/interfaces, but its corresponding evaluator/format bodies are
empty; these bodies follow GR8E69 instructions.

Time selection preserves FPS scaling, cached forward/backward sparse-key search,
the implicit first sparse key at time zero, and the final-key interpolation gate.
Four decoded components are interpolated linearly without normalization or
shortest-path sign adjustment. Quaternion outputs occupy `sqt + 4 + 12 * bone`;
other pose components are preserved. The linked F3 evaluator receives the already
selected time/key/scale and its return value is ignored.

For masked constant bones, the packed-data pointer advances only when the bone
is selected. Skipping a constant bone therefore leaves its values for the next
selected constant bone. This surprising target behavior is preserved and checked
explicitly. Input key counts, cached indices and backing storage remain original
preconditions, not a validated file format.

Key-loop scheduling, the shared last-key comparison and register allocation remain
unmatched. [Batch verification](research/shortlist-partials.md) exercises sparse
and dense time selection, FPS mode, cache histories, masks, constant skipping,
shifted native entry addresses and the optional F3 call with isolated PPC checks.

## Skeleton poses and matrix callback

The skeleton fragment adds six functions and 3,916 code bytes, with its complete
four-byte constant pool. An adjacent private matrix callback adds 708 code bytes
and the original four-byte initialized `MatrixMultiply` pointer. The latter's
local function binding is scoped to the original `System.cpp` file record; that
scope is not used to infer ownership of unrelated global functions.

The serialized skeleton prefix occupies sixteen bytes, followed by 112-byte
bone records. Independent pose, skinning and mirroring loops establish the record
stride and its scale, signed parent index, quaternion, translation, signed mirror
index and 64-byte inverse base matrix. The prefix's first eight bytes remain
unknown storage; only its bone count and inverse-scale pointer are interpreted.
The implementation reuses the independently checked transform and coordinate
types. Reference headers supply attributed field and interface names; their empty
Skeleton implementation supplies no method bodies.

Mirroring preserves separate masked, unmasked, in-place and separate-buffer
paths. Paired bones exchange quaternion and translation components with the
original sign changes. Separate-buffer paths also copy scale xyz; neither path
silently initializes untouched pose slots. Nonlocal mirroring adjusts the root
quaternion and translation. Mask checks apply to the source bone.

Pose conversion retains the extra first-column scale, parent composition and
root assignment. Unselected transforms remain untouched. Still-pose generation
uses inverse bone scales when available and writes the original homogeneous
components. Skinning composes the current transform with the inverse base matrix,
then transposes the result.

The callback's argument order is output, first input, second input. Its arithmetic
uses a real 64-byte temporary before copying to the output, preserving aliasing.
It adapts the project's existing matrix expression sequence with the target's
operand order; it must not be substituted for the rendering helper's different
calling interface. No new imported implementation, compiler flags, generated-code
exclusions or runtime claims are introduced.

## Single-axis quaternion delta format

`FnDeltaSingleQ` reconstructs eight functions and 13,472 code bytes, plus its
complete 160-byte constant pool and native 192-byte virtual table. Native unused
function stripping removes the separately emitted inline `InitBuffersAsRequired`
body; its constants remain verified, and the discarded code receives no credit.
The compiler profile otherwise matches the existing animation units.

The function object occupies 48 bytes, as established by construction, deletion
and field accesses. Its sixteen-byte serialized map is followed by fourteen-byte
per-bone range records, then bins. Physical samples contain two bytes: the selected
axis component and quaternion w. Each one-byte delta holds two four-bit values.
Expanded ranges occupy 28 bytes, including the observed byte-sized axis index.
The record/header extents follow target strides rather than C++ padding guesses.

Initialization allocates three independent quaternion buffers. The destructor
frees all three only when the previous-sample allocation is nonnull. The reference
`GetArrays` interface returns range and bin pointers by reference; this reproduces
the observed access ordering without artificial memory barriers. Encoded angles
expand over minus pi through pi, and the two constant Euler components establish
pre- and post-alignment quaternions for the selected axis.

Backward requests reload the physical sample; forward requests accumulate
component deltas. Linear interpolation normalizes the result before specialized
quaternion products restore the constant alignment. Output uses the established
twelve-float pose stride and quaternion offset four. Masked evaluation preserves
its previous-key cache and selects physical, delta and output updates separately.
The generic `Eval` wrapper retains the original virtual call and null mask argument;
no unverified assumption of null-safe runtime behavior is added.

The reference implementation bodies are empty. Mathematical bodies are newly
reconstructed from the pinned instructions using the already checked scalar/vector
decoder structure. Helper names describe their operations and do not claim original
inline boundaries. Every generated allocated byte is checked; runtime behavior in
the game remains untested.

## Quaternion support and control fragments

### Maintained partial evaluators

The registered `src/eagl_anim/FnDeltaQFast.cpp` and `FnDeltaQ.cpp`
comparison units reproduce the earlier drafts against the pinned original. Their
four unfinished evaluators total 15,228
bytes, all still original context. Both fast evaluators differ at the same
reverse-playback guard: the draft selects CR0 where the original selects CR7,
changing three bytes per function. Both regular evaluators also differ in
instruction scheduling, for fifteen differing bytes each. Function addresses,
sizes and the full generated constant/vtable sections agree in these drafts.
These are maintained partial source, measured by `tools/comparisons.py` and the
public snapshot. They earn similarity credit, zero exact or linked credit, and
have not been tested in the game.

| Evaluator | Target bytes | Objdiff similarity | Differing bytes |
| --- | ---: | ---: | ---: |
| `FnDeltaQFast::EvalSQT` | 2,692 | 99.82169% | 3 |
| `FnDeltaQFast::EvalSQTMask` | 2,020 | 99.762375% | 3 |
| `FnDeltaQ::EvalSQT` | 5,040 | 99.42857% | 15 |
| `FnDeltaQ::EvalSQTMasked` | 5,476 | 99.47407% | 15 |

The full comparison units retain sixteen already-linked support functions as
explicit exact context, without double counting. Their complete pools/vtables
(224/184 bytes for Fast, 88/192 bytes for regular) match. `DECOMP_COMPARE` enables
the unfinished evaluator bodies and their inline helpers under the same ProDG
3.8.1 animation profile. No optimization settings change. The independent exact
fragments remain the source of linked code; a context drift fails comparison.

Regular `DeltaQ` comparison declarations add scoped packed storage views:
twelve-byte range records hold three unsigned halfword minima and ranges;
six-byte physical samples use a fifteen-bit x plus a sign bit for w, then
sixteen-bit y/z. Three-byte deltas use seven-bit x plus w sign and eight-bit y/z.
The decoded x/y/z determine w through a square root; if their squared length
exceeds one, the draft normalizes them and sets w to zero. Interpolation normalizes
the result. These operations and access strides follow the target instructions,
not an implemented NFS reference. Helper boundaries and historical field names
remain unproven, and the bitfield views are compiler-specific.

The masked regular evaluator intentionally tests constant-bone selection through
`mBoneIdxs`, writes through `mConstBoneIdxs`, and invalidates `mPrevKey` afterward.
The existing wrapper still passes a null mask to the masked virtual method.
Do not silently change these observed quirks or infer safe input ranges from a
high similarity score. Tests here verify native output and reporting safeguards;
they do not establish runtime safety for arbitrary animation data.

ProDG 3.5, 3.5b140, 3.7, 3.8.1 and 3.9.3 reproduced the same differences.
Equivalent guard rewrites and tested whole-file optimization variations did not
resolve them while preserving the rest of each unit. A compiler-version switch
alone is therefore not the next useful experiment. Investigate the condition's
source lifetime and surrounding cache logic; retain complete comparisons and
avoid register constraints or instruction patches. The reference quaternion
implementation bodies remain empty, so they cannot supply the missing fix.

### Accepted support

Three `FnDeltaQFast` fragments add ten functions and **4,104 code bytes**:
map binding and buffer initialization, unmasked next-key reconstruction, three
masked delta/next-key helpers, construction/destruction, length lookup, the generic
`Eval` wrapper and animated-bone enumeration. Their three complete constant pools
occupy 24 bytes at `0x802bebf0`, 24 at `0x802bec28` and 80 at `0x802bec60`.
The complete native virtual table occupies 184 bytes at `0x802ec948`.

These are independent source fragments, not a completed decoder translation unit.
The two main quaternion evaluators still have unresolved compiler differences and
remain original context, with zero exact or linked credit; their partial source is measured above. The masked/control fragment's
native link discards the separately emitted inline `InitBuffers` body. That helper
is used by the accepted map-binding fragment; its generated constant pool is fully
retained and compared in the masked/control fragment. No mismatching target
function is compiled and then stripped, and no pool or padding is clipped. The unfinished accumulation helper bodies are enabled only for comparison builds.

The `FnDeltaQFast` object has 64 bytes and type value 18, supported by constructor,
deleting destructor and field accesses. It allocates one block containing a
32-byte expanded range record and two 16-byte quaternion slots per animated bone.
The recorded previous/next block pointers point inside this allocation. Destruction
frees the range-block base once; it does not free those interior pointers.

The encoded map's records begin at byte 18, independently of the C++ header's
rounded size. Each encoded range record is sixteen bytes: four unsigned halfword
minima and four ranges. Minima expand with `2/65535 * value - 1`, ranges with
`2/65535 * value`. Six-byte physical samples hold four twelve-bit components: the
first three occupy the upper twelve bits of successive halfwords, and w is
assembled from their three low nibbles. Each component expands over [-1, 1].
Three-byte delta samples use the upper six bits of each byte for x/y/z and combine
the three low two-bit fields for w. Per-component deltas use the expanded minimum
and range with a `1/63` factor. Bitfield declarations describe the verified SN
compiler's target layout, not a portable serialization interface.

Next-key reconstruction reloads a physical sample when crossing a bin boundary,
otherwise adds one decoded delta to the previous quaternion. It updates the cached
next key afterward. Masked variants update only selected bones while advancing the
encoded sample position for every bone. Forward and reverse accumulation preserve
the target's component order and frame/bone traversal. These support routines add
no normalization or interpolation behavior beyond their matched instructions.

A separate `FnDeltaQ` control fragment adds six functions and **636 bytes**, plus
an eight-byte conversion pool at `0x802bed70` and the complete 192-byte virtual table
at `0x802ecab8`. Construction and deletion establish its 48-byte extent and type
value 17. Its encoded range/sample types remain opaque in exact builds; comparison mode
adds the scoped views above. The two main evaluators and buffer initialization
remain original context in the verified image. The
wrapper calls the protected virtual masked evaluator with a null mask, preserving
the original call without asserting that this is a safe runtime entry point.
Both decoder families enumerate animated bone indices and derive length from the
key count or the final stored key time. Existing valid-map/count preconditions are
preserved.

The reference headers supply attributed names and interface leads, but their
relevant implementation bodies are empty. These bodies were reconstructed from
the pinned GameCube instructions with Codex assistance. Inline helper boundaries
and historical member names remain unproven. The normal ProDG 3.8.1 animation
profile matches every generated allocated byte; no new compiler options, register
constraints, assembly bodies or instruction patches are used.

## Raw state decoding

Two fragments add four `FnRawStateChan` functions and **560 code bytes**: its
packed-field decoder, deleting destructor, length lookup and generic `Eval`
wrapper. The control fragment also verifies its eight-byte conversion pool at
`0x802beb98` and complete 184-byte native virtual table at `0x802ec720`.
The separately emitted inline metadata accessor is natively stripped; it generates
no extra constant pool and is used in the accepted decoder. The [comparison for `EvalState`](research/eagl-frame-setup.md#animation-and-file-options)
retains the original backward-search behavior at `0x801edb4c`. The target stores
the key pointer to a stack slot and loads the pointer bits as a float.
Isolated PowerPC tests check forward and backward selection, including a case
where reading the pointed-to timestamp would select a different key.

Deletion establishes a twenty-byte function object. Independent inspection of
the original evaluator identifies the cached key index at `+0x10`. The map view records frame count at `+4`, field count at `+8`,
and a variable array of halfword field descriptions beginning at `+0x0a`.
The key-count and key-size fields follow the attributed reference and independent
inspection of the original evaluator; they establish no complete allocation or
portable file format. `FindTime` at `0x801edca8` now has a matching body.
It rounds the first key up to a four-byte boundary after the halfword field table.
It skips timestamps at or before the requested time and decodes the next candidates
to local storage. The predicate at table offset eight accepts or rejects each
candidate. On failure the output time is untouched. The state buffer view fits
the stack allocation and the predicate is a scoped virtual interface. Their full
historical definitions are unknown.

Each field description uses bits 15–13 as a stored-width exponent, bits 12–11
plus one as the destination byte width, and its low byte as a destination offset.
Bits 10–8 are not interpreted by this decoder. Exponents 0, 1 and 2 extract one,
two or four bits from the current source byte, most-significant bits first. After
eight consumed bits the source advances and the bit counter resets. Exponents
3, 4 and 5 read one, two or four bytes directly. The decoder writes only destination
widths one, two and four. Other exponents retain the previous decoded value;
width three produces no write. It does not insert alignment fixes, clear the
output record or add bounds checks. The original map and destination-storage
preconditions remain the caller's responsibility.

The generic wrapper forwards to the original virtual `EvalState`, and length
lookup converts the unsigned frame count. The CC0 `RawStateChan.h` supplied
interface names; its decoder/evaluator bodies were empty. Implementation and
packed-field evidence come from the pinned target. Complete-image comparison is
required, and runtime behavior remains untested.

## Raw-pose, cyclic and linear channels

Six raw-pose transformation helpers and two evaluators add 3,020 code bytes.
Each complete generated constant pool matches. Quaternion/translation copies
advance the input pointer per component. Interpolation retains the reference's
quaternion sign selection and normalization, and the target's translation math.
Euler conversion follows the original half-angle trigonometric calls and degree
conversion. The original 28-byte `qt0` global remains external storage.

The frame evaluator consumes a count and patched helper addresses from each
signature record. Masked-out channels advance their input by three or four floats
according to the helper, without writing output. The interpolated evaluator
truncates the time before testing the frame index. It delegates to the frame
evaluator for out-of-range indices, the last frame, integral times and disabled
interpolation. Otherwise it walks the patched interpolation signature. Skipping a
bone advances both frame streams by the encoded component counts.

The eight-byte conversion bias at `0x802bef38` and the four-byte zero at
`0x802bef40` have separate native sections. Emitting the zero in its own
`.rodata.zero` section keeps the full compiler output within the observed
boundary before the Euler constants at `0x802bef44`. The isolated PowerPC
checks in `tests/test_animation_eval.py` compare frame and interpolation calls,
using deterministic stand-ins for the transform helpers.

The cyclic wrapper adds six functions and 1,460 bytes. Four evaluators agree on
its 28-byte extent and start/end/length/child fields, forwarding through the
established virtual interface. Time wrapping retains signed truncation and the
original unusual below-start expression. Four independent conversion pools are
checked; its constructor and virtual table remain original context.

The raw-linear wrapper adds four functions and 708 bytes. Its deleting destructor
establishes twenty bytes, including the four-byte interpolation flag. The map has
an eight-byte prefix with halfword DOF/frame counts, an index array aligned to an
even halfword count, then float frame data. Clamping, interpolation and per-element
count reloads are preserved. The two complete conversion pools also match.
Reference method bodies for these wrappers are empty; their implementations are
reconstructed from original instructions using attributed interface names.

## Phase and pose palette channels

Four `FnPhaseChan` methods at `0x802008f8` add 836 code bytes and a complete
40-byte pool. A phase map stores frame count and start time at offsets four
and six, flags at eight, then a cycle count and at least two cycle bytes. The
angle bytes after those records map 0 through 255 to −180 through 180 degrees.
Map binding resets the index, copies the start frame, inverts the start-side
flag and selects the first rate flag in ascending order (one, two, four or
eight frames per sample). No rate flags means one. The evaluator retains the
original signed truncation for negative cyclic times and extrapolates from the
previous sample when the computed index is beyond the normal range.

The pose map initializer at `0x801fe330` copies only the temporary evaluator's
virtual table pointer to the 16-byte prefix of the serialized map. Its 68 bytes
and four methods at `0x8020601c` match, including the original conversion of
integer zero to float for the length query. The implicitly generated phase and
pose destructors at `0x80293e14` are consecutive native linkonce sections.
They verify two complete 184-byte virtual tables and pass sizes 28 and 20
respectively to the EAGL allocator when the deletion flag is set.

The palette evaluator at `0x80205af0` remains comparison-only. Its 1,316
compiled bytes measure 98.58006% similarity against 1,324 target bytes,
with 976 differing bytes after linking. The key search lacks two register
copies and has different register allocation. The complete 32-byte constant
pool matches. It clamps endpoint keys, searches in both directions from the
cached index, then walks translation and quaternion records backwards through
the palette. Each record has a four-float stride. Translation touches only
the first three components. Fractional times use smoothstep before the blend.

The CC0 `PhaseChan.h`, `FnPoseAnim.h`, `PoseAnim.h` and `PosePalette.h`
supply reference names and candidate layouts. The original instructions
establish the accesses and behavior. The existing attributed quaternion
helper supplies interpolation. `tests/test_phase_pose.py` compares the native
and original PowerPC paths for the sampled angles, sparse palette writes,
cached forward and backward searches, prefix updates, and destructor flags.
These tests assume valid authored maps and buffers.

## Run and pose blending fragments

Seven run-blender functions add 3,940 code bytes and verify 72 constant bytes.
They cover destruction, pose evaluation, weight changes, velocity alignment and
blending, root-quaternion computation and root alignment. The 128-byte object
extent follows its deleting destructor; repeated accesses establish its arrays,
four child evaluators, timing values and alignment quaternion. Unproven storage
at `0x6c` remains unknown, and the owned allocation at `0x7c` is an untyped pointer.
The associated phase-channel declaration describes only its observed twelve-byte
prefix. Additional timing, facing and initialization methods are covered below.

Weight changes preserve adjacent-channel reuse and optional velocity channels.
Pose evaluation retains the original use of unmasked child calls, scratch storage,
and cycle/root alignment even though its public signature accepts a mask.
Quaternion multiplication uses ordinary float-array inputs, preserving the target's
component reloads where arrays may overlap. There are no register constraints or
special compiler flags.

The static pose-blending function adds 1,048 bytes and its complete eight-byte
constant pool. It blends and normalizes quaternions, linearly blends translation,
and preserves scale and untouched pose components. Masked paths skip unselected
bones. The two transition evaluators, destructor and delete operator add a
contiguous 4,772 code bytes at `0x801ff0ac` and sixteen constant bytes at
`0x802befa0`. The destructor passes 160 bytes to the EAGL free callback.
The evaluators identify two scratch poses, two children and their time offsets,
the alignment root at `+0x28`, the transform at `+0x40`, three transition
parameters at `+0x80` and two four-byte reset flags at `+0x8c`. Unknown
storage at `+0x2c` and `+0x94` is left uninterpreted.

At either transition endpoint the corresponding child writes directly to the
destination. Inside the interval the evaluators can reset each scratch pose
independently, then blend rotations from the last bone down. The alignment
path transforms the second child's root in place. Its subsequent translation
blend uses the **unscaled** root index plus eight floats, even though the
alignment and rotation addresses use a twelve-float bone stride. The SQT
entry honors the optional mask and returns early on either child failure.
`tests/test_pose_blender.py` compares the original and native PowerPC routines
with controlled child, transform, skeleton and allocator callbacks.

The quaternion blending helper retains CC0 `AnimUtil.h` attribution. The original
run/pose implementation bodies are not supplied by that reference; target
instructions establish the reconstructed control flow and pointer behavior.
All these fragments require complete-image verification. In-game behavior remains untested.

## Turn blending and additional run controls

The turn-blender fragments reconstruct all fifteen `FnTurnBlender` methods
identified by the original symbols, totaling **4,796 code bytes**. The main
fragment spans `0x80202a48` through `0x80203c4b`; the separate cycle-time helper
occupies 184 bytes at `0x80203c4c`. Their complete constant pools are 288 bytes at
`0x802bf0f8` and eight at `0x802bf218`. The main fragment also reproduces the
160-byte native virtual table at `0x802ed490` and the four-byte initialized
function-static diagnostic counter at `0x802d3314`. The counter's source identifier,
local binding, address and size agree with the original `i.1497` object in the
`FnTurnBlender.cpp` symbol scope; the compiler's numeric suffix is not a recovered
source name. None of this generated data earns code credit.

The constructor, deleting destructor and repeated accesses establish a 92-byte
function object. It contains an owned animation-pointer array at `+0x0c`, two
borrowed child pointers at `+0x10`, weight at `+0x18`, count/index at `+0x1c/+0x20`,
skeleton at `+0x24`, paired cycle lengths and offsets at `+0x28/+0x30`, frequency
at `+0x38`, previous time and time offset at `+0x3c/+0x40`, cycle index at `+0x44`,
alignment quaternion at `+0x48`, and the target compiler's four-byte boolean at
`+0x58`. Type value nine is stored by construction. Destruction releases scratch
buffer one when the animation count is nonzero, frees the pointer-array allocation
when present, and leaves the borrowed children alone. Constructor-uninitialized
fields and valid-animation/count preconditions remain unchanged.

Weight changes choose adjacent animations, reuse an existing child pointer when
moving to a neighboring pair, and update frequency while maintaining the time
offset. They clamp the pair index, without additionally clamping the fractional
weight. Calls and accesses independently identify run-blender children where their
frequency, time offset and endpoint root quaternions are used. The new
`FnRunBlender::GetOffset` inline accessor reads the already established `+0x50`
field; its name follows the reference header. This does not make every arbitrary
`FnAnim` child a valid run blender.

Pose evaluation uses scratch buffer one and passes null masks to both children,
including when its own caller supplied a mask. Velocity blending preserves the
weighted vector length after directional interpolation. Both evaluations map
through twice each child cycle length, subtract the child offsets and apply cycle
alignment. Facing blends use quaternion sign selection and normalization, rotate
the original `(0, 1, 0, 1)` vector, and return its x/z components. The first alignment
call initializes an identity quaternion and cycle index minus one; later changes
compose the begin/end-facing rotation, reversing its y component for an adjacent
backward step. No extra clamping, normalization or zero-length checks are added.

The cycle helpers preserve signed truncation, the original nonnegative result for
below-start cycle-index requests, and the distinction between the `< start` and
`>= end` branches. Their shared delta and integer temporaries express the target's
calculation order. `EvalPhase` returns false in the original; it is not a temporary
stub. Original velocity, facing and alignment diagnostic prints, formatting,
argument order and the incrementing counter are retained.

The main turn fragment natively strips only the separately emitted inline
`ComputeAlignQ` helper, which is used in its accepted cycle-alignment method and
has no original standalone function symbol. All constants emitted for that helper
remain in the fully compared pool. No mismatching target method is compiled then
stripped, and no data or padding is clipped. The helper's historical inline boundary
is unproven; it is a descriptive reconstruction supported by the reference interface
and observed calculations.

Four additional run-blender fragments add nine functions and **1,520 code bytes**:
constructor, generic evaluation wrapper, both cycle helpers, the original false
phase result, frequency lookup, begin/end root-quaternion wrappers, and facing
blending. They verify complete pools of 16 bytes at `0x802bf0c8`, four at
`0x802bf0ec`, eight at `0x802bf0f0`, and 24 at `0x802bf09c`, plus the complete
160-byte run-blender virtual table at `0x802ed3f0`. The control fragment natively
strips only the separately emitted `GetOffset` inline accessor used by turn
blending; it adds no data. The constructor confirms type eight and the existing
128-byte layout. Endpoint wrappers sample zero or each phase map's final frame.
Facing evaluation retains its scratch-buffer-zero use, separate pose copies and
original failure returns.

A further three run-blender methods add 2,232 bytes starting at `0x802015bc`
and 60 constant bytes at `0x802bf050`. The final half-angle factor at
`0x802bf088` has its own four-byte `.rodata.half` section to keep the
complete native pool clear of the next method's constants. Velocity evaluation
records the requested time even when no velocity channels exist. The mapped
child times use independent phase lengths. The original inlines the two cycle
calculations here and uses the standalone entry points in the pose evaluator.
The first cycle-alignment call initializes the identity and index minus one.
Later changes compose the facing rotation, reversing its y component only for
one backward step. The run and turn paths share quaternion composition in
`BlenderMath.h`.

The phase search samples through the virtual phase evaluator. It initializes
the phase once and ignores the evaluator's boolean return. It divides the
requested search length by the one-frame sample rate before truncating and
limiting the iteration count. A forward crossing with a compatible derivative
returns the interpolated time, using the midpoint for equal samples. Otherwise
the nearest sample wins, with the first retained on ties. The field names in
`PhaseChan.h` follow the CC0 reference. Isolated original and native PowerPC
checks in `tests/test_run_motion.py` exercise the phase, facing and velocity
paths with deterministic callbacks.

These bodies were reconstructed from the pinned GR8E69 target with Codex
assistance. The pinned CC0 nfsmw headers supply attributed interface/member names,
but their relevant implementation bodies are empty. Quaternion blend math retains
its existing `AnimUtil.h` attribution; rotation expressions reuse this project's
checked transform reconstruction with target operand order. ProDG 3.8.1 and the
normal animation flags match every accepted generated allocated byte. Complete
local image verification is required before publication; runtime remains untested.

## Character skeleton lookups

`EALA::Character::Skeleton`'s joint lookups forward to its `SkeletonData` when the pointer at `+0` is
set. The view is in [`CharacterSkeleton.h`](../include/game/CharacterSkeleton.h). The test as a
`HasData` inline is inferred from the materialized boolean in each body; that name is descriptive.

`GetStillPose` and `StorePose` go through the word at `+12` of `SkeletonData`, an `EAGLAnim::Skeleton`; the
member name is inferred. `GetJointIndex` maps the two `TYPE_JOINT` values it tests to themselves and anything
else to -1; only the type name is recovered.

## Character task tree

`EALA::Character::Task` ([`CharacterTask.h`](../include/game/CharacterTask.h)) is a reference-counted
`Resource` that is also an `ISubject`, with a weak pointer to its parent task, a counted pointer to its
`State`, a substate index and a core pose. The virtual table order, member offsets and every method name come
from the image; member names are inferred from use. The constant 99 stored as the initial core pose acts as
"no pose": `StateIterator::Set` will not look for an authored transition when either side has it.

A parent-less task's messages go to the current `Choreographer`. `StateIterator` keeps one child task and,
when the child stops being busy, asks the state for the next substate; after eleven attempts it installs a
`Sentinel`. `DumpPrefix` writes its indent spaces after the four-character `<!> ` tag but puts the terminator
at the unshifted index, so the printed prefix is shorter than the indent it wrote: that is the target's
behavior and is kept.

The inline `EALA::Resource` destructor has a separate weak copy. The interface pragma in
`EALAResource.h` keeps other units from emitting it. Each of the ten task allocation and
release pairs refers to a distinct 36-byte pool. The external declarations use the
original anonymous namespace labels from each file record, including the unusual
`Message` label containing `ms_cfMaxPoseTime`. These declarations specify linker names
only. Initialization and shutdown of the pools remain original code.

`Choreographer` maps skeleton partitions to a counted `StateIterator`, an `EALA::Task`
to run on a message, an enable word and a blend weight. `SetState` at `0x8008055c`
splits the first colon and skips a second adjacent colon. The target logs a failed
load and continues. A new context allocates an iterator. A non-null partition with
the byte at +40 set skips the initial weight store, so the copy uses the untouched
stack word. Existing contexts call the iterator's `Set` with the supplied blend.
The string form of `SetAuthoredTransitionState` clears the reference on a null or
empty string. Both functions push the current choreographer before loading and pop
it after the temporary handles are released. The count at `0x802c2160` indexes a
32-entry stack at `0x80449d94`. `Current` reads the top without an empty check.

`State` keeps a `Substate` pointer per index after a 40-byte header, a name map and
a counted loader pointer. Member names follow observed uses.

`Jump`, `Message`, `Sentinel`, `Sequence` and `Transition` are the small task types. A `Jump` evaluates its
target substate once, either immediately (promoting the result into its parent) or by a blended
`StateIterator::Set` of `blendFrames` thirtieths of a second. A `Message` sends one message to its parent and
then holds its kept task, or the still pose once it is older than ten seconds. A `Sequence` runs up to sixteen
tasks and promotes the last one when it is alone. A `Transition` keeps both tasks until its time runs out, then
promotes the target. It forwards the target's events only during the final evaluation.

`Operation` is the serialized tree a state's substates point at ([`CharacterOperation.h`](../include/game/CharacterOperation.h)).
`AnimationOperation`, `MessageOperation`, `TransitionOperation` and `CompoundOperation` evaluate to a task; a
compound holds an `Operation::Operator` and its `Operation::Operand`s. Slot orders, offsets and method names come
from the tables and symbols; member names and `SerializedString`, `SerializedBlock` and their relatives are inferred.
The class's small virtuals (`SizeOf`, `ClassName`, the `NoInit` constructors, `As*Operand`) follow the file's
static initialization in the image and their strings lead its `.rodata`, as class-inline definitions would. They are
written out of line here in that order, so their unit owns the strings. The header's `#pragma interface` keeps the tables and the implicit
destructors, which the image holds in linkonce storage, out of these units. [`MatrixBlendOperator::Eval`](../src/eala/MatrixBlendOperator.cpp)
reserves one subtask entry per operand. It obtains both coordinates through separate
virtual queries and evaluates each operand before passing the vector to the factory.
The word at `0x8029cadc`, between
the script string and `GetTaskDuration`'s zero at `0x8029cae0`, has no reference in the image and no unit owns it.

The AI-assisted operation lifetime fragments cover 19 functions at
`0x80280b54..0x8028113c`. The base returns zero for the default pose and
false for an authored transition. `OperationDestructors.cpp` instantiates
the 15 implicit destructors and class tables in `CharacterOperation.h`.
Their [native sections](Progress.md#native-sn-destructor-sections) follow
the original function order. `CharacterOperationBase.h` keeps the base
declarations and compound operation separate. As with the channel fragments,
the base destructors have scoped inline copies and separate out-of-line
bodies. Both operand copies call the same child deletion helper.

The inferred `OwnedSerializedString` serializes through the ordinary string
overload. Its destructor frees non-null text and clears both words. The
matrix blend releases column before row. The script operator leaves the
script buffer untouched. The four operands delete a non-null child via its
virtual destructor, then clear the pointer. The low flag bit controls final
`Serializable` deletion. Isolated original and native PowerPC checks exercise
all four flag values and every combination of null and non-null members,
with deallocation and child calls stubbed.

`CharacterTasks.h` and `CharacterBlends.h` are `#pragma interface` headers: a unit that defines a task's destructor, which is the class's key function, then emits neither its table nor the secondary `_vt.X.8ISubject` table. Those tables stay unowned, as they did before the destructors landed. Each destructor is empty in source; the base's inline destructor supplies the body.

`LinearBlend` and `Playback` are the tasks the operations build. A `LinearBlend` holds up to four tasks, each with a range of a client value, and blends the two around the value. Its blend is [verified](#task-transition-comparisons). A `Playback` plays one cached animation a chosen number of loops, fires its opcodes as the time passes their frames, and tracks root motion through inverse quaternions. See [playback and root motion](#playback-and-root-motion).

`Animation` is a counted handle on one animation of a bank, on a list of live handles. `Gameloop_LoadLevel_Fixup_Animation` loads the level's bank and sorts a table of `AnimID`s (name hash, index) from the bank's `S_0x%08x` names, which `Alloc` searches when no bank is given. The timed `GetRootTransform` overload has a [registered comparison](#playback-and-root-motion). `PoolAllocator` is a first-fit free list with its links in the free blocks; the strings after `Dump`'s at `0x8029c850` have no remaining reference and no unit owns them.

## Playback and root motion

The AI-assisted GR8E69 reconstruction of the [constructor](../src/eala/PlaybackCtor.cpp)
and [total root rotation](../src/eala/PlaybackRotation.cpp) verifies with
the existing character profile. The constructor initializes elapsed time and
opcode time from the start argument, while cycle time starts at zero. It
reports the duration of all loops to the parent and samples both ends of
one cycle. The quaternion inverse divides the conjugate by the squared
length. Keeping the identity quaternion's final component at `0x8029c710`
separate from the double-aligned constant pool avoids claiming the next
function's zero at `0x8029c714`.

The rotation query samples zero and total duration, then projects the
first axes of both transforms into the XY plane. The cross product's
magnitude and the dot product give the angle through `atan2f`. The sign
comes from the cross product's Z component. The translation output and
the four-float transform input share a stack slot. Its fourth word is
unspecified and does not enter the angle.

[`Playback::EvalPose`](../src/eala/PlaybackEval.cpp) clamps at total
duration, advances the loop phase and processes opcodes even with no output.
A masked root still refreshes the saved transform. Crossing the end of a
cycle joins the old tail to the new prefix and resets accumulated rotation
to the new prefix alone. The timed
[`Animation::GetRootTransform`](../src/eala/AnimationRoot.cpp) calls the
still-pose and animation evaluators with all bones enabled before reading
the root. Both comparison units compile four bytes short. Their skeleton
lookup sets the null result before the conditional branch. The original
loads zero on the alternate path. Objdiff scores are 99.199066% and
93.333336%, respectively. The comparison code stays out of the linked image.

[PowerPC tests](../tests/test_playback.py) compare initialization, non-unit
rotation inversion, both rotation signs, timed sampling, skipped output,
root masking, cycle wrapping and the end clamp. They use synthetic poses
and stubbed calls and do not exercise playback in the game.

## Restoring serialized operations

[`OperationRestore.cpp`](../src/eala/OperationRestore.cpp) instantiates the
sixteen `RegisterSerializable<T>::Restore` methods at `0x8028113c–0x8028147b`.
Together they contribute 832 game-code bytes. Each 24-byte native registration
table from `0x802e3a30` through `0x802e3baf` points to its own restore function at
table offset 12. The complete tables are checked as data and earn no code credit.

All sixteen functions test the supplied object for null. On a nonnull pointer
they construct the corresponding operation, operator or operand in place.
The calls target the existing `const Serializable::NoInit &` constructors.
The original stores a zero word before passing its address, so the shared
header now represents the tag with four bytes. The symbol and store establish
the name and observed use. They leave the original declaration and member
name unknown. The registration base exposes the restore slot and the two static registry methods.
The AI-assisted source was checked against GR8E69 with the existing operation
compiler profile. Game runtime testing remains outstanding.

## SkeletonData name lookups

The 96-byte `SkeletonData` allocation at `0x80083f10` holds two 16-byte maps and a
16-byte vector. The loader at offset 8 of the counted file supplies the skeleton
address and the `Bone` symbols. `GatherJoints` stores the suffix after the last
dot with the integer loaded through the full symbol name. It then calls the
bounding-volume exclusion pass. The names here describe their observed use.

The map at +64 stores a joint index. The map at +48 stores an eight-byte
`AttachPoint`. `RemapAttachPoint` leaves existing names alone. For a known joint,
it copies the index and the parent field from the 112-byte bone record following
the 16-byte skeleton header. The default constructor leaves both words untouched
before assignment. The name lookup methods now use the actual map types. Their
compiled bytes are unchanged.

The constructor registers `EAGLAnimationBuffer` once, tries both values of the file
loader flag, and populates the whole-body mask when it finds a skeleton. It
releases the dynamic loader on success and clears the file handle on failure.
The skinning destination at `0x802fdfe0` has space for 69 transforms. The
destructor removes the cache entry whose value equals this resource and then
releases the file. Cache iteration and erasure require the original node layout.
The [tree instantiations](STLport.md#loader-and-skeleton-string-maps) establish
ordinary string ordering for the file-local comparator. The constructor and destructor
use the shared character compiler profile and refer to the original file-local
storage by its exact linker labels.

## Skeleton binding and pose storage

The AI-assisted character reconstructions use the existing ProDG character profile.
The 64-byte skeleton holds its counted data handle at +0, a 48-byte whole-body partition
at +4, a transform array at +52 and the bone count at +56. Each partition owns a handle
and a 32-byte mask. Comparison uses the mask alone. The file-local current partition at
`0x802c2168` belongs to the first `Skeleton.cpp` record. The order at +36 is a separate
key used by the context map.

`Bind` frees the previous array using its count eight bytes before the first transform,
allocates eight header bytes plus 64 bytes per bone and initializes the pose and partition.
The header's second word remains unknown. Attach-point lookup falls back to joint lookup.
Bounds always start at matrix zero. The later joints contribute their translation unless
excluded. An unordered comparison retains the lower bound and takes the new upper value.
Each side expands by 0.1.

`PoseBuffer` claims the first free one of three 4 KiB scratch slots. Exhaustion leaves its
pointer untouched. Release compares pointer identity. The 4 KiB output area is separate.
The source owns the buffers and usage flags in BSS. They add no executable coverage.

## Character collision records

[`CollisionData::size_of`](../src/eala/CharacterCollisionData.cpp) returns
`4 + 76 * count` bytes. `DoSerialize` transfers a two-byte field and an unsigned
byte count separately, then starts the records at offset four. It visits seventeen
four-byte words per record, each through its own stream call. Their individual
meanings remain unknown. The pointer and length occupy offsets 68 and 72 within
each record. The name field is inferred from the extra byte included before
rounding the string storage up to four bytes.

The stream receives the address of the pointer slot as well as its current value.
A positive visit decision triggers start, byte transfer and finish operations on
the padded block. The [isolated checks](../tests/test_character_and_shell.py)
compare the call order and sizes for empty and two-record inputs, including a skipped
pointer. The factory loader uses the [same storage view](../include/game/CharacterCollisionData.h)
and remains a separate partial comparison. No original filename is assigned to the
two functions at `0x80090290` and `0x80090710`.

## Input stream and class registration

`Serialize::In` at `0x801ac45c` sets the base and length. The descending range map
at +12 is supplied separately, as seen in `State::Load`. A zero offset leaves the
destination alone. For a nonzero offset, the stream stores the rebased pointer and
requests a visit if the pointer lies outside the half-open range found by the map.
The target does not enforce the stream length here.

The class registry hashes signed bytes with the target's 32-bit arithmetic and
arithmetic right shifts. The object stream temporarily writes the hash in the
first word on output. Input dispatches the registered restore slot before visiting
the object. The size rounds up to four bytes. The original assumes a valid handler.
Registry storage and the initialization guard belong to `serialize.cpp`.

## Choreographer comparisons

The constructor and partial `EvalPose` use the same compiler profile as
`ai_ChoreoState`. The first verified comparison measured 164 generated bytes
against 148 for the constructor (83% objdiff) and 1,708 against 1,644 for
`EvalPose` (92.19708% objdiff). The constructor subsequently matched all
148 bytes after deriving the stateless partition comparator from STLport
`binary_function`. This also matches the comparator byte at +44 on nonzero
storage. The same base is used by the skeleton name maps. These are working
declarations. Exact code does not uniquely identify the original C++ types. In `EvalPose`, a null partition selects the
whole body. Weight changes by eight times the time step, clamps to [0, 1] and
skips evaluation at zero. For a partial weight the target records the
selected joint indices but reads and writes consecutive pose records. A mask
selecting joints 0 and 2 saves and blends records 0 and 1. Quaternion interpolation
reuses the attributed CC0 nfsmw helper in `RawPoseMath.h`. Copy expansion, register assignment and
floating-point branches still differ. Non-finite quaternion behavior is unverified.

`tests/test_character_runtime.py` compares isolated original and compiled PowerPC
functions with controlled memory and stubbed calls. This includes pool selection,
pose exhaustion and reuse, skeleton rebinding, excluded joints, stream ranges,
class hashes, authored-state lifetime, construction on zeroed and nonzero storage,
weight clamping and sparse masks. These checks do not run the game.

## Loading character states

`State::Load` at `0x80084730` searches the case-insensitive cache using the last
path component after dropping a four-character suffix beginning with a dot.
It uses the original name length when checking this suffix and assumes a
bounded input of at least four characters. A cache miss appends `.aso` and
requests the level file. Failure returns an empty handle. Success installs a
temporary descending range map on the input stream, visits the state in place,
detaches the map, initializes the state and caches it. The map's lifetime ends
before initialization. The inline stream destructor restores the base table.

## Task transition comparisons

The AI-assisted reconstruction uses the existing ProDG 3.8.1 character profile.
The matrix task occupies 164 bytes, holds seven 12-byte subtask records and
starts with three indices set to -1. Its busy query returns true before the
first selection and otherwise delegates to task zero. The creation, construction,
destruction, busy, dump, evaluation and blend methods are verified.

[`MatrixBlend::EvalPose`](../src/eala/MatrixBlendEval.cpp) reads the two
client values and searches triangle records in order. Each record contains
three integer indices. Each is loaded as a word and multiplied by 12 to
index the task array without float conversion. This corrects the earlier
interpretation of the record as three floats. The stream still serializes
three four-byte fields. The three signed cross products must be all
nonnegative or all negative. The first two weights come from absolute
area ratios and the third is the remainder. A miss requests the masked
still pose and emits both diagnostics.

All six `MatrixBlend.cpp` units verify with the shared ProDG 3.8.1
`-ffast-math` profile. In the triangle test it reuses the first floating-point
comparison between the two sign tests. This does not establish behavior for
NaNs or degenerate triangles. The operator belongs to `Operations.cpp` and
keeps that file's profile. [PowerPC checks](../tests/test_matrix_blend.py)
cover both orientations, a boundary point, later triangles, misses, skipped
output and reference lifetimes for one, three and seven operands.

`Transition::EvalPose` subtracts the time step and sets values below 0.001 to
zero. At zero it drops the old task, enables event forwarding during the new
task's evaluation and asks the parent to promote that task. Otherwise it blends
using the mean of the old and new fractions of the total duration.

The three `PerformBlend` methods are byte-exact. They visit bones backwards
and skip masked joints. Linear blending advances inactive tasks with no output
and reverses quaternion inputs relative to translation. A transition evaluates
the old task into the output and forwards events during the temporary new pose.
Matrix blending retains the first task's translation. It combines the first two
rotations with `w1 / (w0 + w1)`, then reuses the temporary buffer for the third
task and blends with `w2`.

[`CharacterBlendMath.h`](../include/game/CharacterBlendMath.h) adapts the CC0
nfsmw quaternion helper. These tasks negate the second quaternion for an
ordered nonpositive dot product. The EAGL pose blender also negates it for an
unordered comparison. The distinction accounts for the branch after `fcmpu`.

The maintained comparisons isolate the following behavior from the linked image.

- `StateIterator::Set` builds an authored sequence only for different pose IDs
  other than 99 and a successful transition lookup. It reparents the intermediate
  task to the entry transition before replacing the child. Two address loads
  occur later in the compiled version.
- `Transition::Create` copies both handles before allocation. Its second argument
  address and register assignment differ. `Sentinel::EvalPose` skips a null pose
  and otherwise asks the animation skeleton for its masked still pose. The
  conditional skeleton lookup has different branches.

| Comparison | objdiff similarity |
| --- | ---: |
| `StateIterator::Set` | 99.067600% |
| `Sentinel::EvalPose` | 92.888885% |
| `Transition::Create` | 94.184210% |

The PowerPC fixtures cover state file hits and misses, dotted and unqualified
joint names, authored and direct transitions, the promotion threshold, both
quaternion signs and sparse masks. They use stubbed external calls and controlled
object storage. No in-game playback is implied.


## Stateless F3 sampling

The fast evaluator at `0x80205438` matches all 868 code bytes and the eight-byte
constant pool at `0x802bf268`. The entry caches the floor-key halfword and
delegates masked work. The map has one 32-byte record per animated vector
following its 24-byte header. Each record supplies three scale factors at
`+0x10`. Samples are signed halfword triples in frame order. Constant float
triples start at the next word boundary after those samples. Output halfwords
are float-slot indices into the SQT buffer. Interpolation takes place after
each triple has been scaled.

`FnStatelessF3Eval.cpp` keeps time selection and masked sampling under
`DECOMP_COMPARE`. The comparison owns the complete 32-byte constant pool at
`0x802bf248`. Its first body is 1,460 bytes against 1,476 original bytes.
The 1,052-byte masked body starts sixteen bytes early in the native comparison.
The observed differences include register allocation and control flow. Both
original bodies remain in the verified image. The sparse path uses a previous
key hint and stored timestamps. A masked-out vector consumes no packed input.
The constant pass tests the mask indices derived from the animated slots.
The caller must supply a valid map, including suitable channel counts for the
120-byte local index array.

## Animation map and channel dispatch

The [initializer and map dispatcher](research/eagl-frame-setup.md#animation-and-file-options)
cover default and overridden memory managers, bank registration and typed map
initialization. The reconstruction keeps the existing allocator override in
place when a new default manager is allocated.

`StatelessQ::InitAnimMemoryMap` and `StatelessF3::InitAnimMemoryMap` copy the
first word of a temporary function object's virtual layout to the reserved
24-byte prefix. For a companion F3 mapping the Q initializer also binds the
map through virtual slot `+152` and replaces the pointer at `+16` with the
function object's address. The scoped binding header keeps calls to the
existing out-of-line constructors and destructors. The full control views
continue to own those bodies.

`MemoryPoolManager` uses indexed free-list heads for fixed-size blocks.
Variable-size allocations take the low eight bits of `size >> 4`, with a
four-byte bucket header before the returned address. An empty bucket advances
the pool by four bytes plus `16 * (bucket + 1)`. Both paths reuse a linked
head without advancing the pool. `AttributeBlock::GetAttribute` searches a
sorted table of eight-byte records by unsigned halfword ID and writes the
pointer word only on a hit.

`FnGraft` evaluates children in array order. `FnPoseMirror` forwards directly
when disabled. Otherwise it redirects evaluation to scratch storage and calls
`Skeleton::MirrorPose`. A failed SQT evaluation suppresses the mirror call.
`FnEventBlender` subtracts each child's own time offset. Before or at the lower
bound the first child runs, after or at the upper bound the second runs. Within
the interval, modes zero and one select one child and other modes invoke both
in order. The deleting destructors establish sizes of 20, 32 and 44 bytes for
these three wrappers. The complete 160-byte native tables are retained.

## Aim modifier initialization

The constructor, enable switch, joint initialization and both the derived and
base deleting destructors match GR8E69. The native tables at `0x802e2e80` and
`0x802e2ea0` each occupy 32 bytes. The derived object occupies 364 bytes.
Disabling it clears active state, requests a reset and sets the weight to one.
Initialization stores sine and cosine of half the configured angle. Starting
at the target, it inserts each ancestor at the start of a path in embedded
storage. The rotation records walk in the opposite direction from the last
joint to the first joint, inclusive. Each record starts with an identity
quaternion after its four-byte index. Valid skeleton links and capacities
of 24 path entries and eight joint records are caller preconditions.

[ModifyPose](../src/eala/AimModify.cpp) matches the 4,396 bytes at
`0x8007d8a0` and the 28-byte constant pool at `0x8029b178`. Each bone has a
48-byte record with a quaternion at +16 and position at +32. When enabled,
the modifier reapplies saved joint rotations. With the flag at +16 clear it
first fades those rotations toward identity, then computes fresh corrections.
The client at +56 supplies a target and a transform through virtual offsets
16 and 8 respectively. The soldier `AimClient` and `LookAtClient` tables at
`0x802e5850` and `0x802e5830` both point at `GetTMLocalToWorld` at slot +8
and a client-specific `GetTarget` at +16. The base declaration is inferred
from those two signatures.
The code converts the target along the path from the root through the last
joint. A reverse walk brings the forward axis from the tip to the same space.

For each joint the step speed bounds the rotation angle. The cross product
supplies its axis, and the half angle gives the quaternion components. The
updated correction determines how much of the adjustment reaches the next
joint. On a disabled reset the modifier instead applies the weighted saved
rotations and subtracts four times the step from the weight. Exhausting that
weight restores identity in the cache. No guards for degenerate axes or zero
limits are inferred. The consecutive normalizations in the enabled path
are present in the target. A temporary and `memcpy` preserve the original
three-word transfers after rotating a vector in place.

`tests/test_aim_and_stateless.py` compares PowerPC calls against the original
for joint order, reset state, direct and masked vector decoding, sparse time
selection and FPS scaling. Pose cases compare the entire modifier and three
bone records, including both interpolation signs, empty and nonempty chains,
replay and reset. The fixtures stub the client and math library and run the
original EAGL transforms. The channel and allocation fixtures exercise
independent function entries. These local checks use Unicorn and synthetic
inputs. They do not establish in-game behavior.

## Animation pool dispatch

The AI-assisted type overload of `MemoryPoolManager::NewFnAnimAux`
at `0x801ed058` matches 952 bytes, along with the zero scalar at
`0x802beb50`. The animation declarations retain the [CC0 reference
attribution](../src/eagl_anim/NOTICE). Numeric type assignments follow
the switch targets and constructor calls in GR8E69.

The manager obtains a block through virtual slot +64 using the low 16
bits of the requested type. The full type then selects a placement
constructor. Cases 0 through 21 and 24 construct channels. The existing
map overload handles the embedded types 22, 23 and 25 directly. The
factory retains external calls for the five delta channels at types 17
through 21. Its scoped views reserve the slot widths recorded by the
original 25-entry `gFreeListSize` table. The evaluation units hold the
more detailed declarations for those types.

`tests/test_animation_materials.py` checks all 25 table indices against the
original with allocation and out-of-line constructors stubbed. It compares
the returned pointer, constructor selection, inline type and table stores,
and sentinels beyond each slot. It does not exercise the live allocator.

## Constant bone data, root motion and skeleton caching

AI-assisted reconstruction against GR8E69 with the existing ProDG 3.8.1
profiles. The four constant-bone accessors at `0x80293188..0x80293367`
use the 18-byte channel header and 16-byte (DeltaQFast) or 12-byte (DeltaQ)
range records. Each complete bin is rounded to an even byte count. A short
last bin is appended without padding, then the physical table starts on the
next even address after the constant indices. The separate quaternion
evaluators retain their existing comparison status.

`Choreographer::ApplyMotion` at `0x80081008` reads joint zero's mapped index
and computes yaw from the rotated positive x axis. The client's first slot
receives the translation and angle. The function clears the pose's translation
and removes that yaw by composing a negative z-axis rotation with the saved
quaternion. The component product order is shared with playback. The two
axis vectors and three scalar constants verify at `0x8029b388`.

The contiguous skeleton cache methods at `0x80083c88..0x80084167` use
the map rooted at `0x802fdfc0`. Shutdown advances before deletion because
the destructor removes its cache entry. Allocation reuses a hit or inserts a
new 96-byte skeleton, deleting it on insertion failure. The excluded-joint
list accepts only positive indices for `JO_gun` and `JO_prop`. These strings
share verified storage with the attachment names, and the animation buffer
name with the constructor. The map's comparator is file-local in the original.
Two typed inline specializations reference the original tree methods by their
complete linker names, including that compiler-generated namespace suffix.
The ordinary STLport lookup and ownership operations stay in C++.

`tests/test_animation_materials.py` compares original and native table
addresses for complete, empty and partial final bins.

## Animated texture settings by CRC

The comparison for `AnimShape::InitByCRC` at `0x8006a2c0` uses the original
eight-byte InitParams type named by the STLport insertion symbol. The class
lookup and cached settings use the same signed key. If an animated shape is
already loaded, its state and frame rate change immediately and both frame
fields become minus one. The settings map is updated even when lookup fails.

The native output has the original 304-byte size. The stores to the loaded
shape at offsets 5 and 20 move after the two frame resets, giving 86.76%
similarity. The [PowerPC fixture](../tests/test_geometry_effects.py) checks
both lookup results with an existing map node. This remains comparison-only.
