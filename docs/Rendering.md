# EAGL rendering reconstruction

The rendering reconstruction covers material drawing, transforms, render state,
property parsing and texture loading. All rendering code was reconstructed from
the pinned target; generated data is checked separately and earns no code credit.
Current totals are recorded in the verified progress snapshot.

[Frame setup, material commands and the profiler](research/eagl-frame-setup.md)
documents the framebuffer and PCode interpreters, overlay, texture lookup and
the timing paths that still use comparison-only source.

The first unit reconstructs `EAGL::TevStage`: 15 functions and
1,744 executable bytes, plus 1,488 initialized data bytes and a four-byte
constructor-table entry. Its unit manifest is
[`eagl_tevstage.json`](../config/GR8E69/eagl_tevstage.json). Data earns no code credit.
The work used AI assistance to reconstruct C++ from the pinned GR8E69 executable.
It imports no EA rendering implementation from another project.

## Evidence and scope

The original `tevstage.cpp` file record scopes its two compiler-generated local
initialization functions. Exported method and static-object names are preserved.
Member names and the present header organization are descriptive reconstructions;
original spelling, visibility and exact historical compiler release are unknown.

The setters, constructor and `SetHardware` independently agree on the following
92-byte storage layout. `Use` copies 92 bytes, material callers index stages in
92-byte increments, and the original 1,472-byte array holds 16 stages.

| Offset | Observed storage and use |
| --- | --- |
| `0x00`–`0x0c` | Four alpha inputs consumed by `GXSetTevAlphaIn` |
| `0x10`–`0x1c` | Four color inputs consumed by `GXSetTevColorIn` |
| `0x20`, `0x24`, `0x28`, `0x2c`, `0x30` | Alpha operation, bias, scale, byte clamp and output register |
| `0x34`, `0x38`, `0x3c`, `0x40`, `0x44` | Color operation, bias, scale, byte clamp and output register |
| `0x48`, `0x4c`, `0x50` | Texture map, texture coordinate and color channel |
| `0x54`, `0x58` | Constant color and alpha selectors |

The clamp bytes have ordinary three-byte alignment padding. The compiler copies
that padding in aggregate assignment, as the original does; no arbitrary padding
contents are assumed. Setter symbols preserve the GX enum parameter types.
The byte active-stage count and three four-byte booleans agree with both original
object sizes and their load/store instructions. Initial data sets the count and
dirty flag to one and both overbright flags to zero.

`SetHardware` uploads dirty state, masking the texture map's top bit. The last
active stage optionally increases one-times scaling to two-times and two-times
to four-times for color and alpha separately, without changing stored scales.
`ResetToDefault` constructs a default stage, copies it to all 16 slots, adjusts
stages 1–15 to pass through the configured constant inputs, and activates one
stage. No bounds checks have been added to the original indexed interface.

## Compilation and generated storage

ProDG 3.8.1 with `-O2 -G0 -fno-exceptions -fno-implicit-templates` reproduces this
unit. GNU interface/implementation pragmas retain the out-of-line inline-method
copies and allow constructor/reset inlining. The compiler generates both static
initialization functions and the constructor-table pointer; none is hand-written
assembly. The named stage array is explicitly placed in `.data`, matching its
original section, address and size. Its 1,472 initial zero bytes and subsequent
constructor loop are both compared, together with every other generated section.

The GX enum and function declarations come from the already attributed
[dolsdk2004 headers](Dolphin.md). `include/dolphin-sn/dolphin/types.h` is their
unchanged scalar typedef subset, excluding CodeWarrior libc includes so SN game
code can use the SDK interface. Its attribution remains
[`src/dolphin/NOTICE`](../src/dolphin/NOTICE); it grants no additional license.
No SDK implementation or new library-byte credit is introduced here.

Strict unit checks verify complete allocated sections, function symbols and
external dependencies. Complete-image verification and snapshot capture remain
required before publication. Runtime rendering has not been tested. This unit
establishes no broader `GeoPrim`, material, render-context or PCodeData layout.

## Material drawing fragments and supporting views

Twenty `CompBlock003` fragments add 49,044 matching code bytes. They cover the
mesh and CPT Color, Texture1, Texture1Lightmap, Texture2, Texture2Lightmap,
Falloff_Texture1 and Falloff_Texture2 variants; both
Texture1Envmap and Texture2Envmap variants; and both Falloff_Texture1Envmap
variants. Names describe the original entry points, not a promise that every
variant's rendering path is complete. Four Falloff_Texture1/Texture2 `CompBlock004` variants add 11,704 bytes.
Their behavior matches the corresponding block 3 routines, verified independently
at each original address. Eight further [directional mesh blocks](#directional-mesh-lighting)
add 27,264 exact bytes. Eight [CPT point-light blocks](#cpt-point-lights)
add 23,636 exact bytes.

Twenty outer mesh/CPT `Render` fragments add another 20,280 bytes. Each retained local function is
scoped to its original file record and binding. Each generated constant pool is
compared in full; no pool is counted twice.

### Material registration and vertex arrays

The twenty mesh and CPT renderers plus skin, player skin, particle and the two
single-draw renderers each declare a global `RenderMethod`. ProDG emits a 96-byte
initializer and a 44-byte startup wrapper for each declaration, adding 3,500
code bytes across 25 file records. Each unit also verifies its constructor
table entry, method name, 20-byte BSS object and initial `gNumVolatiles`
value. The field-name and size tables stay external and file-scoped.
The original constructor at `0x801dd910` prepends the registration to
`EAGLInternal::gpRenderMethodList`. The constructor itself remains original.

Three [render-method helpers](../src/eagl/eagl_increment_arrays.cpp) from
`rendermethod.cpp` (record 2624) add 888 code bytes. `SetArray` forwards
the binding to GX and records its address and stride. `IncrementArrays`
advances selected bases by the signed vertex count times each byte stride.
It handles texture 0 before color 1. `ModelSetScale` writes all 16 floats
in the named model transform, including the translation column.

Codex assisted this reconstruction from GR8E69 and the
[isolated PowerPC tests](../tests/test_startup.py). They check registration
against an existing list head, array order with a stubbed GX call and matrix
contents. The tests do not draw frames.

### Texture coordinates and transforms

Three texture-coordinate cache functions add 228 bytes. Their setters and reset
loop establish eight texture generators, with type/source/matrix arrays at
`0x00`, `0x20` and `0x40`, eight normalization bytes at `0x60`, and post-matrix
indices at `0x68`. The original named cache is 136 bytes. The cache and generator
count remain external original data. Subsequent constructor, destructor and
instance-method work establishes an 84-byte `TARExtension` at offset four of the
88-byte TAR object; see the shared state/property/TAR evidence below.

Seventeen transform and matrix functions add 3,488 bytes, including both transpose
overloads, matrix multiplication, point transforms, identity/scale construction,
quaternion/translation and scale/quaternion/translation construction, matrix
composition and orthogonal inversion. Static transpose handles aliasing through
a local 64-byte matrix. The point-transform overloads use separate 12-byte and
16-byte temporaries when their input and output references coincide. Their
aggregate copies and component accesses support the `COORD3` and `COORD4` storage
views; these types are distinct from the still-opaque game `CVector3`.
`MATRIX4` and `Transform` agree on sixteen floats and 64-byte copies. Field names,
helper names and header organization remain descriptive. Arithmetic expression
order, including fused operations, is preserved and all generated constants are
checked.

Two more matching fragments cover the quaternion and translation pair.
[BuildQuatTrans](../src/eagl/eagl_transform_quat.cpp) at `0x801e1714` builds
a nine-float basis and copies each row with zero in its fourth column.
It copies all four translation components, including the supplied fourth
value. [ExtractQuatTrans](../src/eagl/eagl_transform_extract.cpp) at
`0x801e181c` treats a positive trace separately. Otherwise the largest
diagonal determines the leading quaternion component. The comparisons
favor the earlier component on ties. A local pointer to the selected
diagonal reproduces the indexed load's base and index order. The fragments
include all 20 bytes of constants beginning at `0x802bd790`.
[Round-trip tests](../tests/test_mesh_frustum.py) use the original and
compiled PowerPC code for both directions with a stubbed square root,
including all three largest-diagonal branches and a tie.

`EAGLMaterial.h` deliberately supplies storage views rather than complete game
classes. The PCode interpreter independently establishes eight-byte parameter
slots and their value pointers at offset four. Material functions use those
slots for transforms, textures, state and scalar inputs; unused slot words retain
an unknown label. The 192-byte `PCodeData` storage is independently bounded by twenty callers:
each reserves a record from stack offsets `0x08` through `0xc7`, followed by a
separate color temporary. `ProcessPCode` uses its final word at `0xbc`, initializes
the execution flags, and clears the accessed scratch arrays. Render callers
initialize its configuration pointers before passing it to that interpreter.
The twenty named private `staticdata` objects independently have 116-byte sizes.
The declarations now cover those storage extents, retaining unused regions as
unknown bytes; original constructors, field names and unused field types are
unconfirmed. `GeoPrim` remains opaque. The render-context extension is accessed
through its observed `0x10` offset, without inventing a complete context class.

The drawing code preserves the original batch rounding, triangle-strip overlap,
byte and halfword indices, cache flush, and FIFO padding. SN's native `address`
attribute maps a volatile graphics-FIFO union to `0xcc008000`; it reserves no RAM
and inserts no hand-written instruction bodies. Original instructions and the
existing SDK FIFO declaration independently support this address and port widths.

Implementation inline bodies for the TevStage unit are separated from its
material-facing declarations to retain the original callers' out-of-line calls.
These are GNU/SN compilation fragments verified with this toolchain, not an
established portable C++ whole-source build. The original header organization,
source spelling and visibility remain unknown. All class storage declarations
are shared; no alternate TevStage layout is used by material callers.

## Directional mesh lighting

All eight directional-lighting `CompBlock004` functions match the pinned
GR8E69 executable byte for byte. These AI-assisted reconstructions cover
normal-matrix setup, ambient color, three directional lights, material and
texture state and the display-list and array paths. Each function retains its
local binding and original file record, and is compiled with the rest of its file.

| Variant | Source | Entry | Exact bytes |
| --- | --- | --- | ---: |
| Color | [source](../src/eagl/Moh3_Msh_Color.cpp) | `0x801c61c8` | 2,944 |
| Texture1 | [source](../src/eagl/Moh3_Msh_Texture1.cpp) | `0x801c7884` | 3,164 |
| Texture2 | [source](../src/eagl/Moh3_Msh_Texture2.cpp) | `0x801cafb4` | 3,636 |
| Texture1Lightmap | [source](../src/eagl/Moh3_Msh_Texture1Lightmap.cpp) | `0x801c92e8` | 3,636 |
| Texture2Lightmap | [source](../src/eagl/Moh3_Msh_Texture2Lightmap.cpp) | `0x801ccf74` | 4,392 |
| Texture1Envmap | [source](../src/eagl/Moh3_Msh_Texture1Envmap.cpp) | `0x801cede4` | 3,164 |
| Texture2Envmap | [source](../src/eagl/Moh3_Msh_Texture2Envmap.cpp) | `0x801d0670` | 3,164 |
| Falloff_Texture1Envmap | [source](../src/eagl/Moh3_Msh_Falloff_Texture1Envmap.cpp) | `0x801d557c` | 3,164 |

The earlier partials differed in adjacent argument setup instructions before
the first two `TransformPoint` calls and, in textured variants, before the last
`GXLoadLightObjImm`. Moving each `mask |= bit` after `GXLoadLightObjImm` in
the C++ source reproduced the original instruction order in all eight builds.
The active-light mask is consumed after all three slots. The working source
order does not establish the original spelling.

The shared `EAGLMaterialLighting.h` view covers three sixteen-byte directions
at zero, three sixteen-byte colors at `0x30` and three ambient floats at `0x60`.
The fourth word of each color record remains opaque. The view copy zeroes
translation and sets its final element to one before transforming each active
direction. Any nonzero RGB component activates a slot. Color components are
multiplied by 255 and converted without a clamp. Alpha is 255. The transformed
direction is scaled by 1,048,576 for `GXInitLightPos`. The three slot bits
are 1, 2 and 4 even when earlier slots are inactive.

The textured variants reuse the temporary space for the light object and
transformed direction for a later texture matrix. Scoping those temporaries
to the lighting block reproduces the 392-byte stack frame. Color uses 480
bytes. Each sixteen-byte constant pool is verified separately, in table order
at `0x802ba0ac`, `0x802ba268`, `0x802ba720`, `0x802ba4a8`, `0x802ba9b4`,
`0x802bac38`, `0x802bae58` and `0x802bb504`. Only executable bytes count.

Texture2Lightmap preserves the float-to-integer mode test against six, both
four-stage TEV configurations, and three separately dirty texture bindings and
texture matrices. Its state, textures, mode and matrix pointers come from parameter
slots 10, 11–13, 14 and 16–18. The three envmap-named blocks use state slot 8,
texture slot 9, fog slot 10 and texture-matrix slot 12. Their names are original
symbols; they do not justify adding a second texture upload, an environment-matrix
calculation or an extra falloff light to these particular bodies. Those paths
are absent from the inspected instructions. The three bodies have equivalent
instruction sequences after accounting for their own function, constant-pool and
direct-call addresses; they remain separately checked original ranges.

[The mesh lighting tests](../tests/test_mesh_lighting.py) verify complete
compiled code and data. They exercise each of the eight masks for each
material in isolation on PowerPC, comparing both original and native code
with expected colors, scaled positions, light IDs, channel masks and
display-list submission. The tests use an identity transform and stubs
for GPU calls. They do not render frames.

## CPT point lights

Each of the eight source files holds its two material blocks. Block 3 selects a channel layout for unlit geometry. Block 4
adds the normal matrix and point lights. Both use the same
[draw helper](../include/game/EAGLRenderMethod.h) for display lists, batch reuse
and immediate FIFO submissions. The file record and binding of each local
entry are checked separately. 
| CPT material | Block 4 entry | Index-list slot | Bytes |
|---|---|---:|---:|
| Color | `0x801b5f04` | 8 | 2,388 |
| Texture1 | `0x801b73c0` | 12 | 2,612 |
| Texture1Lightmap | `0x801b8c28` | 14 | 3,084 |
| Texture1Envmap | `0x801ba778` | 13 | 3,200 |
| Texture2 | `0x801bc22c` | 14 | 3,084 |
| Texture2Lightmap | `0x801bdff0` | 16 | 3,840 |
| Texture2Envmap | `0x801bfd30` | 14 | 2,816 |
| Falloff_Texture1Envmap | `0x801c4c5c` | 12 | 2,612 |

Parameter 3 supplies 32-byte light records. Three floats at the start supply
the color channels, the float at `+12` supplies the radius factor and three
floats at `+16` supply the position. The last four bytes are unknown. The loop
consumes at most four signed indices, stopping early on -1. Their order sets
the light bits, including when an index repeats. The position is transformed
with w equal to one and passed to both the position and direction calls.
Spot setup uses 360 degrees and flat falloff. Steep distance attenuation
uses half the recorded radius and 0.25. Record names and helper boundaries
are inferred. No bounds checks on other indices are implied.

### Quantized color conversion

All eight original loops issue three single-element `psq_st` stores through
separate address registers directly to the red, green and blue channels.
[Device initialization](research/device-and-queue.md#device-initialization)
sets GQR2 to `0x00040004`, selecting unsigned bytes with zero scale. The
[point-light helper](../include/game/EAGLPointLighting.h) exposes this
saturating hardware operation as `StoreColorChannel`. A C++ conversion to
`unsigned char` cannot express saturation for out-of-range values.

The helper is an AI-assisted reconstruction from GR8E69. Its single
instruction uses compiler-selected floating-point and address operands
and declares a memory side effect. C++ computes the channel addresses,
selects the light and supplies all arithmetic and control flow. The
[SDK matrix upload](research/particle-drawing.md#sdk-upload) likewise
inlines a hardware store. The
[PrimeDecomp SDK header](https://github.com/PrimeDecomp/prime/blob/693fa74f9a9a7cdbb97f09a09d30853415e40927/extern/sdk/include/dolphin/os/OSFastCast.h)
independently identifies GQR2 as the unsigned-byte fast-cast register.
The helper name and original SDK interface are unknown.

ProDG 3.8.1's `-mfast-cast` used a temporary and then copied each byte.
ProDG 3.9.3's `__builtin_psq_st` with `-mps-float` allowed direct stores,
but enlarged seven of the eight block 3 stack frames. The shared 3.8.1
profile now uses `-O2 -G0 -fno-exceptions -fno-implicit-templates
-fno-rerun-loop-opt` for both blocks and the corresponding render and
registration fragments in all eight files.

Removing only `-fno-rerun-loop-opt` moved constant address calculations out
of the light loop. Color block 4 stayed the same length with 180 differing
bytes. The other seven block 4 functions each grew by eight bytes. All
block 3 and render fragments stayed exact either way. With the flag all
40 functions across the 16 units reproduce 52,152 code bytes. This
establishes a working profile. The original flags remain unknown.

[The point-light tests](../tests/test_point_lighting.py) verify complete
native objects, both blocks and their constants. They compare original
and linked code in 40 isolated PowerPC cases covering empty, terminated,
repeated and full lists plus fractional and out-of-range colors. The
fixture models the GQR2 store for finite inputs, uses an identity transform
and stubs the graphics calls. It does not test hardware, nonfinite inputs
or in-game rendering.

## Render dispatch and state caching

The outer fragments initialize PCode configuration, reset graphics state when
requested, update cached vertex index widths, configure position/color/normal/UV
formats, bind arrays, dispatch blocks 3 and 4, and undo variation-pointer offsets.
Their compact six-byte variation records retain the observed unaligned word read
at offset two. The no-work dispatch cases use an inline empty helper to preserve
the compiler's switch lowering; the helper name and source grouping are
reconstruction choices, and earn no code credit. CPT also spells out the observed
no-work case 5. The comparison verifies every branch, including default behavior.

Each render method's file is whole: field names and sizes, blocks, default PCode, the function-local
`staticdata` record and the registration object are ordinary C++ in one source.
Its string pool starts with the registered variables of slots such as `MVMatrix`, `ViewMatrix` and
`Lights`, in slot order. That is the shape of an inline constructor of the file's own `GeoPrim_` class,
which the existing `SingleDrawGouraud` users expand in place; the constructor in each class is inferred
from this. The "address is out of bounds" messages have no code either: `CheckAddress` is an
empty inline standing in for the original check. The uninitialized static members (`gIdentifier`,
the volatile caches and the upload sizes) are common symbols; the files declare them, and their
addresses come from the manifests.

The falloff fragments configure a second color channel and light 7 at the origin,
then use that channel in extra alpha-combining stages. Their shared white-color
helper is descriptive source, not an imported EA implementation. Lightmap mode
selection preserves the original float-to-integer conversion before comparing
against six. No rendering behavior has been tested in an emulator.

The CPT Texture1Envmap block configures three TEV stages, clamps and filters its
texture, and builds the normal-based texture matrix from the transposed model
matrix plus scale and translation matrices. `CLAMP_MODE_0` and `FILTER_MODE_2`
record observed numeric arguments; the original enum member names are unknown.
The CPT Texture2Envmap block uses the existing texture stages and loads two TARs.

## Single-draw, particle and skin dispatch

Three additional drawing blocks add 5,324 bytes: `SingleDrawGouraud`,
`SingleDrawTexture` and `Particle`. Their state setup runs only when the PCode
reset flag is set. The single-draw variants disable enabled fog; the particle
block retains the existing fog state. Texture use remains conditional on its
dirty flag. Their display-list and array paths retain the same verified batching
and FIFO behavior as the material family.

Five outer render functions add 3,872 bytes: those three variants plus
`Moh3_Skin_LitTextureObjectFog` and `Moh3_PlayerSkin_LitTextureObjectFog`.
They call block 0 directly. The skin variants additionally enable direct position
matrix indices. The skin lighting blocks are in
[Skin](../src/eagl/Moh3_Skin_LitTextureObjectFog.cpp) and
[PlayerSkin](../src/eagl/Moh3_PlayerSkin_LitTextureObjectFog.cpp). Each calls `SkinGeneratePosAndNormalMatrices` at
`0x801eb800` before testing the reset flag. The second argument is the
first word of parameter 2. The upload uses it as the record count.
On reset, Skin enables fog and PlayerSkin disables it. Both use three
directional lights from
parameter 5 and a translation-free copy of the view at parameter 4.
Texture upload and display-list submission remain outside the reset test.

Their entries are `0x801d6628` and `0x801d6f9c`, each 1,472 bytes.
[PowerPC checks](../tests/test_skin_lighting.py) exercise all eight light
masks with reset on and off in both blocks. GX and matrix generation are
stubbed.
The single-draw functions bind arrays through original `gVolatileData` pointer
arrays, whose two/three-element declarations agree with their 8/12-byte symbols.
Their default PCode arrays and last-source arrays are likewise bounded by the
original named objects. These external objects earn no source credit.

### Skin matrix generation evidence

The two [unsized entries](CodeMap.md#boundaries-without-a-complete-function-inventory)
share a private register convention. The [upload loop](../src/eagl/eagl_skin_upload.s)
sets up a 124-byte stack frame and saves f14 through f24, then f31, f30
and f29. It loads CTR from the record count before the first iteration. There
is no initial zero check. The [matrix calculation](../src/eagl/eagl_skin_matrices.s)
keeps CTR live across the call and reads the command table through r14.
It streams the position matrix, then leaves the FIFO address in r4,
the normal offset in r11 and three rows in f14–15, f20–21 and f22–23.
The caller uses those registers directly for the normal upload.

This shared state, the interleaved paired-single operations and the two
untyped entry labels support a Gekko assembly reconstruction. The original
source language and file boundaries remain unknown. The two source files
let the linker place each range independently. The same objects reproduce
both game executables' [code windows](Progress.md#skin-matrix-assembly).
The table in `.data` remains an external dependency.

[Isolated PowerPC checks](../tests/test_skin_matrix_windows.py) run the
original routines at their respective addresses in each executable. They
also run the reconstructed pair at the DVD addresses.
An independent scalar calculation predicts the graphics FIFO bytes for one
and three input records. The tests model only the paired-single loads, stores,
multiplies and multiply-adds needed for these small finite examples.

Each record advances by 16 bytes. The first three words are read as floats.
The low byte of each also indexes a matrix with a 64-byte stride. A zero
second weight selects the first matrix without scaling, even with a nonzero
third weight in the fixture. Otherwise the code blends three matrices in
order. Each index remains part of the float used for the blend.

The next product uses the first three columns of the transform passed in
the fourth argument. Each record emits 94 bytes. The position command
writes three rows of four floats. The normal command writes the first
three floats of each row. The byte following each command advances in
steps of 12 or 9 respectively. These traces establish neither a complete
on-disc type nor GPU behavior.

## Single-draw buffers

The compiler marker for `singledraw.cpp` (file record 2668) starts at
`0x801e604c`. Its local symbol `Elem_This.1698` identifies 16 bytes of
storage at `0x803ff380`. The code reads and writes only the first word.
Codex assisted this reconstruction from GR8E69. The
[buffer declarations](../include/game/EAGLDraw.h) use descriptive member names
and preserve unknown fields. Return types for the status methods are inferred
from their zero and one results.

| Linked fragment | Functions | Code bytes |
| --- | ---: | ---: |
| [Set up a batch](../src/eagl/eagl_draw_setup.cpp) | 1 | 236 |
| [DrawArray construction and deletion](../include/game/EAGLDrawAllocation.h) and [geometry binding](../include/game/EAGLDrawGeometry.h) | 3 | 592 |
| [Parameter lookup](../include/game/EAGLDrawNames.h) and [assignment](../src/eagl/eagl_draw_variable.cpp) | 3 | 492 |
| [Draw, flush, state and matrix access](../include/game/EAGLDrawInline.h) | 7 | 772 |
| [Gouraud Init](../src/eagl/eagl_gouraud_init.cpp) and [Begin](../src/eagl/eagl_gouraud_begin.cpp) | 2 | 1,600 |
| [Textured Init](../src/eagl/eagl_textured_init.cpp) and [Begin](../src/eagl/eagl_textured_begin.cpp) | 2 | 1,856 |
| [Gouraud End and AddVertex](../src/eagl/eagl_gouraud_vertices.cpp) | 2 | 1,160 |
| [Textured End and AddVertex](../src/eagl/eagl_textured_vertices.cpp) | 2 | 1,220 |
| [Gouraud construction and deletion](../src/eagl/eagl_gouraud_lifetime.cpp) | 2 | 480 |
| [Textured construction and deletion](../src/eagl/eagl_textured_lifetime.cpp) | 2 | 524 |
| [Texture binding](../src/eagl/eagl_textured_bind.cpp) | 1 | 344 |

The 60-byte `DrawArray` owns an 88-byte dynamic model and a 260-byte display
list. Binding a geometry primitive walks the render method's null-terminated
field-name table and allocates twelve bytes per variable plus a four-byte size
prefix. Zero stride binds a single value immediately. For strided variables,
each batch advances by the starting vertex times the stride. A length of -1
uses the current batch length. The designated count slot points to the shared
word in `Elem_This`. The complete allocation label, alignment warning and
static storage are checked separately from the code.

The [dynamic model](../include/game/EAGLDraw.h) starts with an identity transform.
`AddGeoPrim` grows parallel arrays from 16 entries by doubling capacity, copying existing
entries and clearing new draw-array slots. Its return value is the appended index.
The allocation strings include an unused spelling between the two referenced labels.
The destructor deletes owned draw arrays, then frees their pointer storage. It frees
only the pointer storage for the primitive list.

[Dynamic drawing](../src/eagl/eagl_dynamic_model_draw.cpp) dispatches through each
primitive's render method unless a draw array replaces it. Both paths use the current
model matrix. [Model drawing](../src/eagl/eagl_model_draw.cpp) also supports sphere
culling, variation patches and groups. Each group in the command stream has a count
followed by that many primitive pointers. A hidden group advances over the same number of
words. The optimization pass starts its primitive indices at zero for each group.

The [model view](../include/game/EAGLModel.h) retains the transform at `+12` and the
bounding sphere at `+140`. The child lists at `+164`, `+168` and `+172` respectively
use the parent matrix, the child's own matrix and a transform composed with the
parent. The last-drawn frame at `+220` starts five frames behind the current counter.
Deletion waits when the unsigned difference is zero or one. Field names and helper
boundaries are descriptive, and the view covers only the accessed prefix.

[Isolated PowerPC tests](../tests/test_eagl_models.py) compare the original code
with the linked units using stubbed allocator, matrix, device and render calls. They
check child dispatch and transform arguments without testing the resulting pixels.

The deleting destructors pass 200 and 220 bytes to the free callback for
Gouraud and textured objects respectively. Each constructor points the embedded
primitive at its [registered method](#material-registration-and-vertex-arrays).
The second parameter holds the model-view matrix returned by
`DynamicLoader::GetRegisteredVar`. Both callers emit its 36-byte name at
`0x802bdad8`. Each copy is verified and the Gouraud unit supplies the single
linked copy. The loader implementation stays external to these fragments.
`SetTexture` flushes queued vertices with the current binding before looking up
the texture slot and storing the new pointer.

The Gouraud and textured paths place the array at offsets 12 and 16 and
return the state at offsets 124 and 144. The buffers hold 192 vertices with
12-byte positions, four-byte colors and optional eight-byte texture coordinates.
At capacity they finish edits, flush and resume. Primitive 0x98 carries the last
two vertices forward and 0xb0 carries the last one. The separate `End` paths
retain a second flush for these types even though the first normally empties
the buffer.

Both initializers allocate size-prefixed buffers and bind the last 16 bytes
of each draw object to `Parameters`. The `MVMatrix` binding uses
`ViewPort::gpModelViewProjectionMatrix`. The textured version also sets
`Texture` to null. The [shared initialization header](../include/game/EAGLDrawInit.h)
preserves the field-name pool and color label. Both copies reproduce the
original bytes, with the Gouraud unit owning the linked copy. The coordinate
labels differ by a space. The allocation label for the variable table belongs
to the geometry binding unit. The texture name belongs to the texture setter.

The [primitive switch](../include/game/EAGLDrawPrimitive.h) now matches
in the 160-byte standalone `DrawArray::SetPrimitiveType` at `0x801e7f98`
and in all four `Init` and `Begin` callers. The public method returns a
success flag. Its initial false value and the zero overlap share a
register. The four callers ignore the result and initialize the overlap
separately. Both forms share the same switch and batch-limit calculation.
The helper boundaries are inferred.

Triangle strips keep two vertices. The explicit 0xa0 case takes the
default path. The setter also rejects 0xb0 even though the vertex paths
handle it. Rejection writes -1 to the overlap field and preserves the
previous primitive and limits.

[Isolated PowerPC tests](../tests/test_single_draw.py) compare the switch
with the original across nine primitive values. They also check parameter
binding with complete and missing field names, the
allocation prefix, release sizes, matrix lookup, parameter lookup, alignment
warning, final short batch, display-list selection, cache calls, texture
replacement order and vertex carryover.
Hardware and model draw calls are stubbed. Frame output remains untested.

## State-name lookup

`StringToPlatformStateEnum` and `StringToCommonStateEnum` add 4,096 code bytes
and 2,760 checked string-table bytes. They first classify each name by its prefix,
then compare full strings and return the observed numeric value. The original
strings include aliases, negative primitive-type values, and the error messages;
invalid values retain the original diagnostic call and zero result. The two
functions cover 79 platform names and 47 common names. The declared integer
return represents the observed ABI; the original return-type spelling is unknown.
Neither the strings nor the reconstructed lookup tables establish complete
historical enum declarations.

## Shared state, properties and texture loading

`GeoPrimStateExtension` now has a shared 60-byte storage view, supported by its
constructor, setters, full-record copies in `Use`, and the named current-state
object. `GeoPrimState` contains the extension at offset zero: the destructor's
member-destruction ABI flag distinguishes this from base-class destruction.
The extension fields retain descriptive names. Its custom blend fields are not
initialized by the default constructor, matching the original.

State use retains the original cache invalidation, culling and depth overrides,
blend/alpha tests and alpha-write override. Initial invalidation copies the state
and increments every byte of the cached record; it is not replaced by clearing
memory. The vertex-format cache configures the observed 22 attribute bits.
Unsupported primitive values and no-op shading/texture/chroma setters retain
their original failure results. Global cache storage remains original context.

The property dispatcher and runtime state/texture constructors share a recovered
parser. Twelve-byte property records contain a name, argument count and argument
array. Sixteen-byte parser locals contain the property count/array and copied
text length/pointer. Parsing recognizes `=`, `,` and `;`, preserves its original
termination behavior and frees both argument arrays and copied text. The
four-byte argument wrapper is descriptive; its original name is unknown. Its
zero initialization, native array cookies and sized cleanup are verified rather
than replaced with raw object bytes. State/texture argument quirks remain intact,
including the state loader's indexed vertex-format arguments and its repeated
first argument for the fractional format field.

The four-byte `Colour` view is independently supported by by-value argument
copies and the Gouraud vertex array's allocation, four-byte stride and copies.
Its packed member name does not establish channel order or the original union.

Texture constructors, copy/destruction, setters, upload and property loading
establish an 88-byte `TAR` containing its 84-byte extension at offset four. The
copy constructor copies the extension only; the unknown leading word is retained.
The runtime loader rounds allocation/element spacing to 96 bytes. That spacing
is distinct from the object size passed by the deleting destructor. Texture and
palette objects use the existing attributed GX declarations.

Only the first sixteen bytes of a variable-sized `SHAPE` are described by the
header view. Width/height accesses, format bytes, flags and inline/offset pixel
access agree across initialization, clamping, palette upload and drawing. The
original fallback shape and symbol pool remain external context. The texture
loader preserves its symbol lookup and fallback behavior, including the CLUT
lookup path that discards the secondary lookup result. Reconstructing that path
is not a runtime bug fix.

Texture initialization and palette-format switches use inline empty helpers for
the observed no-work cases, as the existing material dispatch does. These retain
native switch lowering without adding instructions or hiding comparisons.
Mipmap filtering preserves context overrides, palette restrictions, anisotropy
selection and the original LOD-bias bounds. Generated property strings, diagnostics
and float/double constants are all compared in full. Runtime loading and rendering
remain untested.

## Screen, font and surface-type fragments

`CScreen`'s `Init`, `GetVSyncs`, clear-state accessors and
`GetDepthBufferMax` compile with the standard ProDG 3.8.1 profile. `include/game/Screen.h`
models only the members these read (the table pointer at `+100` is not declared);
`m_sFrameNum` is volatile because `GetVSyncs` stores and immediately reloads it.
`CFont` keeps its `FONT` record at `+0`; `SetDepth` ignores its argument and stores 0.0.
[`CFont::GetColor`](../src/game/font.cpp) unpacks the font's 32-bit color, red in the high byte.
`CSurfaceType` reads a 12-byte record table at `CDB+0x34`, guarded by the word at
`CDB+0x20`; the record field names follow the accessors and the flags are bits 0 to 3 of
its first halfword.

## CStaticMesh

`CStaticMesh` keeps the mesh pointer at `+0x00`, lighting and fogging flags at `+0x04` and `+0x08`,
the animated-texture shape list at `+0x0c`, two words set to -1 at `+0x10` and `+0x14`, and its
table pointer at `+0x18`. Its `Update` advances each animated shape and each mesh material
animation at most once per frame count. `CStaticAnimMesh` adds a frame table at `+0x1c`, a frame
count at `+0x20` and ticks per frame at `+0x24`. `SetFrame` selects the frame's mesh, and `Draw`
selects the requested frame, draws, then returns to frame 0.

The [default constructor](research/frontline-schedules.md#other-verified-functions)
now has a verified standalone definition. `CStaticMesh::~CStaticMesh` releases
material binding vectors and clears both loader references. Its native 96-byte
table at `0x802ebd48` matches in full. This unit uses the declaration-only
constructor view to keep its standalone owner in `mesh_default`.

`GetBasis` unions the minima and maxima of the two mesh parts, using opposite
finite float extrema for missing parts. Each output axis has one nonzero
component equal to its half extent. `SetAllShapesClamped` walks both model
directories, advancing over each name, count, TAR array and padded bit field.
It applies the variation stride only when the corresponding bit is set and
sets every selected texture to clamp mode. The local iterator helpers advance
the record pointer in place, reproducing both directory scans.

`CStaticMesh::Draw` queues one command per mesh part. The first part sorts by its own address and
the second by its view depth squared, capped at 1000000 and scaled by 256. `DrawMesh` sets the
light block from the command's node and writes the part's `ComputationIndex::ComputationIndex`
variables only when the mode differs from the one recorded at `+0x10` or `+0x14`. `IsVisible` tests
both parts' bounding spheres through a virtual slot of `CDrawContext`, whose table pointer is at
`+0x224`. The slot's name is inferred. `Draw` passes the address of the context's `+0xc0` member to
`EAGL::Transform::BuildMatrix`, while `DrawMesh` loads the same member as a matrix pointer.

## CFader

`CFader` owns a 240-byte primitive that extends `EAGL::DrawGouraud`, adding a fade colour of
four floats at `+0xd0`, a fade-in time at `+0xe0`, a fade-out time at `+0xe4` and the elapsed time
at `+0xe8`. The separate fader view reserves the full 208-byte prefix before
the color. The [standalone destructor](#single-draw-buffers) establishes a
200-byte draw object. The intervening eight bytes remain unidentified.
Its `Update` lerps the colour from black during the first interval, holds when the
second interval is the largest float, then lerps back. It doubles the colour, and draws a
screen-covering quad when the result's alpha is positive, with channels clamped to 255. The unit
compiles with `-ffast-math`, which folds subtractions and additions of the known zero red channel.
`FadeIn` and `FadeOut` use normal blending, and `Flash` uses additive blending. The file's static
initialization remains original.

## CStaticScreen

The screen object owns two sprites at `+0x04` and `+0x08` and a 16-byte block at `+0x50`, which
`Init` allocates once. Its table pointer is at `+0x58`.

## CHeadsUpDisplay and the X-Files text

All ten accepted `HeadsUpDisplay.cpp` fragments share `-ffast-math`.
The compass damping loop's first test is `i >= time` and its bottom test `i < time`;
this profile reproduces the reversal. `DrawWeaponName` names the inner alpha and
vertical-offset products to preserve their evaluation steps under that shared
profile. Every fragment still verifies byte-for-byte. This is a working profile,
not evidence of the original setting.

`HeadsUpDisplay.h` is a scoped view holding only the small state functions. `UpdateHitStatus`
reduces four hit-direction timers at `+0x7b0` by the elapsed time scaled by `0.0166834`, and
`ChangeHitStatus` sets a direction's timer to 3 for directions 1 through 4. Interface state setters
store a state with a time: the compass gets 5 when turned on and 4.5 otherwise, and ammo always
gets 4.5.

`XFiles` is a file-local block of the landmark and time stamp text state. Its member names come from
Frontline's corresponding file-local variables and are inferred. `SetLandmarkStampString` and
`SetTimeStampString` treat null and a single space as no text. `FadeTheXFilesText` reduces the text
alpha at `0.35035` per unit of elapsed time, and finishing is signalled once alpha falls below zero.

[`DisplayLandmarkStamp` and `DisplayTimeStamp`](research/frontline-mid.md) use the
inline `SoundAliasEvent` construction in `SoundPlaybackInit.h` for typewriter audio.
Both functions verify together with their literal pool and two frame counters.

`DrawViewportEdge` runs for the first player of a split screen. It draws a two-pixel grey line across
the middle of the screen with two players, and a second line down the middle with more.

## PopUpMessageHandler

The handler holds `PopUpMessage popups[5][4]` (four records for each of five viewports), the fonts
and sprites at `+0x644` to `+0x650`, the prompt message table at `+0x660` and the subtitle table at
`+0x674`. `GetOldest` picks by each viewport's scroll direction and resets the record it picks.
`GetNewest` has a nested loop for viewports 1 and 2 that shares one counter.
The constructor, destructor and subtitle update/teardown helpers are reconstructed.
The [placement and subtitle helpers](research/frontend-popup-display.md) and
[popup loop](research/popup-loop.md) cover slot selection, viewport filtering,
background and text drawing, scrolling and the per-message timer.

## CDeviceManager

The device manager holds four 2284-byte `CGcDevice` records, each with a signed pad port at `+0`
(-1 for none), input state at `+2` and an event table at `+0x60`. The count is at `+0x23b0`.
The [constructor](research/frontline-review.md) initializes the four slots and
clears both file-local port tables in the `devicemgr.cpp` scope.
[The controller update and port queries](research/gameplay-linking.md) use the
same records. The manager samples PAD once per new VSync after checking for
changes to connected devices.

## Animated-texture controls

The [animated-texture sweep](research/broad-source-sweep.md#animated-textures)
reconstructs `AnimShape` lookup, CRC controls, list operations and frame-selection
helpers. The [follow-up](research/broad-source-sweep.md#matching-the-remaining-animated-texture-functions) matches frame advancement and TAR rebinding. Together with shape setup and startup, the 16 verified fragments in the original file cover 25 functions and 3,496 executable bytes.

## Render context

`EAGL::RenderContext` and its helpers come from one original file: a `gcc2_compiled.`
marker opens it at `0x801db4b8` and the next closes it at `0x801dd444`. Class, method and
static-member names come from the symbol table. Instance member names are inferred from
use; [`EAGLRenderContext.h`](../include/game/EAGLRenderContext.h) establishes only the
offsets the code touches, so it is a view and not a complete layout.

Verified by the constructors and tables: `RenderContext` holds its extension at `+16` and
its private data at `+56`, with `RenderContextBase`'s table pointer at `+12` and the device
at `+236`. Table pointers follow each class's own fields. `RenderContextPrivate` defaults to
640 by 448 and a `0x40000` FIFO. `GetEFBAsTAR` uses a seven-byte soft vertical filter.

The render-context destructor frees both volatile buffers, then releases the external
frame buffer and FIFO using the sizes at private offsets `+60` and `+140`. The base
destructor removes viewports from the front of the list. Each of the three base
destructors has both an inline use and an out-of-line copy. The split headers use
`#pragma interface` with `#pragma implementation` to control that emission.

`EnableMotionBlur` creates a full- or half-size shape and reuses the TAR when switching
sizes. The inferred amount at `+152` scales the quad's alpha by 224. `EndFrame` draws
the previous texture only when the ready word at `+156` is set. It captures the new
frame even during the black-frame countdown, which delays setting that word. It then
waits on the message queue, requests token `0x8000`, submits the display copy and
switches volatile buffers. `ReceiveToken` handles that token separately from `0x4xxx`
visibility queries, which sum the top and bottom pixel counts into 16-bit slots.

The unreferenced frame-buffer diagnostic at `0x802bc1bc` shares the retained constant
range after the blur quad. Its label is descriptive. The isolated [frame tests](../tests/test_eagl_frame.py)
compare original and compiled routines with GX, message handling and allocation stubbed.
They cover the FIFO writes and state changes. Hardware timing remains untested.

The `GetEFBAsTAR` parameter names, `gDoScreenClear`'s meaning and the private
members named `unknown_*` are not established.

## CProjector

Projectors live in a pool, `g_ProjectorList`, with the same five-word shape as the particle system
pool, linked through `+608`. [`Projector.h`](../include/game/Projector.h) holds the frustum at `+64`,
the local-to-world matrix at `+368`, the projection matrix at `+432`, the radius at `+564` and four
frustum parameters at `+568`. Names are inferred from use. `SetTMLocalToWorld` rebuilds the frustum
from those parameters. [Attach](SceneNode.md#effect-attachments) shares its node search with the particle systems.

[`projector.cpp`](../src/camera/projector.cpp) is whole: 5,964 code bytes at `0x80131e44`, its literals, statics,
class table and startup function. `SetFrustum` to `GetFrustum` and the two casts after the startup function were inline in
the class. The label `source/display/projector.cpp:152` comes from the texture's tagged `operator new`, which drops it.

The [constructor](../src/camera/projector.cpp) at `0x80131f64` matches
420 bytes and its two constants. It clears ten words at +24 through +60,
constructs the frustum and checks matrix class initialization for each
embedded matrix. It keeps a pointer to the definition at +596, takes the
type from resource entry 2 and reads entries 3 through 6 into the frustum
parameters before updating the projection. The cleared words' meanings
remain unknown. The [destructor](../src/camera/projector.cpp) matches
108 bytes at `0x801321ac` and emits the complete 768-byte virtual table at
`0x802e9220`. Its last six method entries confirm the order from `StateSetup`
through `GetType` in the header. [PowerPC fixtures](../tests/test_character_and_shell.py)
check the initialized and uninitialized paths with stubbed matrix setup and
projection calls. They trace destruction of the frustum and observer and
the low flag bit that controls deallocation.

[`StateSetup`](../src/camera/projector.cpp) builds a view matrix from the
local-to-world axes in right, up, front order. The position row contains the negative
dot products of those axes with the projector position. It multiplies the view by
the projection into the file-local `g_MOH3TextureProjector` and applies a translation
of `(0.5, 0.5, 0)` through `CMatrix::s_TempMat`. The [PowerPC checks](../tests/test_character_and_shell.py)
use a translated projector with identity projection and exercise both states of
the matrix initialization flag. The test stubs class initialization and uses the
original matrix methods.

`InitClass` allocates the pool of 16 and fills a private `_STL::map` from each type 16 level resource, keyed by the
definition's first value; `Create` looks an id up there. `Create` constructs 608 bytes while the pool's stride is 624 with
the link at `+608`, so the header places the link in a pool node outside the class. That node's shape is inferred; the
allocation tag `source/system/freepool.h:38` suggests a pool template.

`BeginUpdate` composes the attached node's transform with the attach matrix at `+560` and the offset at `+496`.

`CVolFrustum` is 304 bytes (`Create` allocates that size). Its copy constructor, `operator=` and `TransformedCopy` copy only the six planes at `+80`. Ten collision tests, `TestVisibility` and
`GetExtents` build a `CVolSphere` from its bounding centre at `+64` and radius at `+272`, set the radius
through the table, and delegate to the sphere. See [`VolFrustum.h`](../include/game/VolFrustum.h).
`Transform` moves the six planes, then recomputes two points from `(0,0,0)` and `(0,1,0)` and the bounding center from
the point at `+48`. The box and sphere tests walk the planes: a box compares the center's distance with its half
extents projected on the normal, and a sphere reports contact as soon as it straddles one plane.

The [frustum factory](../src/geometry/frustum.cpp) at `0x8013f67c` allocates
304 bytes with the label `source/volume/frustum.h:20`, through the inline `operator new` in `VolFrustum.h`.
The [PowerPC allocation check](../tests/test_mesh_frustum.py) compares all
304 bytes and inspects the ten fourth-component stores to the vectors and
plane normals. The allocator itself is stubbed.

## Viewport

`EAGL::ViewPort` occupies 428 bytes: `NewViewPort` allocates that size and the destructor frees
it. Its private data sits at `+12`, viewports link through `+420`, and `RenderContextBase` keeps
the list head and the current viewport in its private base. Class, method and static names come
from the symbol table. Member names in
[`EAGLViewPort.h`](../include/game/EAGLViewPort.h) are inferred from use.

`IsSphereInView` tests a transformed centre against the near and far clips, then, for a
perspective view, against four side planes stored as a tangent and a sine. `EnactFogSettings`
copies the render context's fog state to GX and optionally builds a range-adjust table from the
projection and the viewport centre. `EndView` also appears inline in `ReBegin`, so its header
gives an inline body, emitted through the same `#pragma interface` and `#pragma implementation`
arrangement as the render context bases.

`SetShape` and `SetPerspective` match together with their complete constant pool. The shape stores integer coordinates,
clips each edge to the context dimensions, and uses the clipped spans to
derive four side scales. A full-size or zero-area intersection uses unit
scales. Perspective setup writes both projection views and updates each
side's tangent and complementary sine. PowerPC fixtures cover
partially visible, full, empty and fractional rectangles in both projection
modes, with stubbed context, matrix, trigonometry and GX calls.

[BeginView and ClearViewPort](../src/eagl/eagl_viewport_sphere_private.cpp)
build with the adjacent sphere, constructor and fog routines. This keeps
their full 56-byte pool at `0x802bd8b0` under one owner. Beginning a view
preserves the previous view chain and clips the scissor bounds before
setting projection and fog. Both global matrix copies use the view matrix,
even though one destination is named `gGlobalViewProjectionMatrix`.
Field rendering selects the jittered viewport call. Clearing both buffers
on the first full-screen view can avoid a quad if the cached color matches.
The two low flag bits select color and depth. [DeleteViewPort](../src/eagl/eagl_rendercontext_deleteviewport.cpp)
expects a member of the context list and clears the current pointer if needed.

[SetOrthographicScreenSpace](../src/eagl/eagl_viewport_ortho.cpp) uses
the signed pixel dimensions to build an orthographic projection. Its 24
literal bytes at `0x802bd8fc` include a double at `0x802bd908`. Separate
zero and one literals preserve the alignment of the intervening pool.
[PowerPC checks](../tests/test_feng_pools_and_viewport.py) exercise the
argument order, signed conversion and model matrix writes with stubbed
matrix and GX calls. The viewport static initializers are now in [startup](Startup.md).

## EAGL font driver

The AI-assisted `fonteagl.cpp` reconstruction uses the shared EAGL profile.
[Texture creation and glyph batches](../src/eagl/eagl_font_texture.cpp)
reproduce the 104 bytes of direct, palette and indexed format tables at
`0x802d2d50`. The shape offset is relative to the font base. The driver
assumes supported formats. It reuses an 80-byte allocation when present.
The [runtime views](../include/game/EAGLFont.h) describe the observed
fields from `FONT + 32` through the state pointer at `FONT + 124`.
The data names and the interpretation of the flag at `ViewPort + 416`
remain inferred.

[Draw setup](../src/eagl/eagl_font_start.cpp) saves the current primitive
state, selects depth and filtering settings and binds the texture.
[Single glyphs](../src/eagl/eagl_font_draw.cpp) use the batch path. Each
quad includes a half-pixel adjustment and adds one to the glyph width and
height. Texture coordinates use unsigned halfwords at glyph offsets 4 and 6.
This differs from the signed byte offsets used for position.

[PowerPC checks](../tests/test_eagl_viewport_font.py) cover both viewport
paths, scissor clipping, list removal, cached and explicit clears, texture
selection, FIFO words for two glyphs, state restoration and cleanup.
These runs use stubbed GX services and do not verify a live display.

## EAGL profiler

Five routines in `profiler_cmn.cpp` cover region insertion and removal,
the nested profiler constructor, sample updates and the overlay traversal.
The two 32-entry histories store cycles and a frame-relative value scaled
by 40. Updates subtract the outgoing samples, record the new ones and
update running totals. An idle region ages for at most 32 frames.
The overlay makes three passes, advances by 34 pixels per visible region
and wraps its highlight against the visible count.

The region and profiler layouts use names inferred from those accesses.
The font view establishes only the overlay's write at offset 32. The
PowerPC tests check sample replacement and inactivity saturation.
The frame timer, individual bar rendering and hardware output remain
outside that test.

## Movie player

`CMoviePlayer` lives in the original `rcmpplayer.cpp`, alongside the `RCMPAlloc`
hooks. Its heap setup and teardown, language column table, constructor, and `PlayMovie`
are reconstructed. Member names are inferred from the code. `Play`, the no-argument
`SetupSubtitle` and `GetSubtitle` are not yet: they share `.rodata` that starts with an
empty string and the unreferenced `bad_alloc` string, and a double literal behind that.

### GameCube video output

The AI-assisted [factory and constructor](../src/ea/gchw_vd_create.cpp),
[destructor](../src/ea/gchw_vd_destroy.cpp) and [frame draw](../src/ea/gchw_vd_idraw.cpp)
use the [RCMP compiler profile](Loading.md#rcmp-flags). The destructor unit
also reproduces the 64-byte `GCHW_VD` virtual table. The base table stays
external. The [frame views](../include/game/GCHWFrame.h) describe the accessed
offsets only. Their names and the driver field names are inferred.

The constructor centers the image in the framebuffer. For each frame, bit
`0x10000000` selects a byte offset stored after the 16-byte image header.
Otherwise the samples begin immediately after the header. The driver flushes
luma followed by the second and first chroma planes, then submits a four-vertex
quad and restores the saved vertex formats. Plane starts use half dimensions
for chroma, while the flush lengths use a quarter of the full pixel count.

[Texture swizzling](../src/ea/bigswizzler.cpp) builds two IA8 maps covering
one tile row. The two bytes per sample select a source tile or encode an
intra-tile offset. Each map uses 4×4 blocks in memory. [YUV setup](../src/ea/bigyuvswizzler.cpp)
shares one map pair between both chroma planes and builds three 256-entry
palettes. The 1,600-byte allocation includes an unidentified tail. The name
pool at `0x802b867c` belongs to this unit, separate from the second copy in
`bigswizzler.cpp`.

The [isolated PowerPC checks](../tests/test_rcmp_video.py) compare all eight
supported texture formats, palette data, stage setup, centering, release
order, both frame layouts and FIFO writes. GX and memory services are
stubbed. Playback and rendered colors still need runtime verification.

## Draw context

`CDrawContext` holds thirteen render bins at `+0x120`, each a queue of `DrawCommandData`. Each
bin has the shape of STLport's `priority_queue`, shown by the `push_heap` and `pop_heap`
instances; the project's STLport headers lack that class, so the source names a small local
queue with the same members. `ExecCommands` swaps bins 8 and 9 when
`b_ReverseParticleVsTranslucentSorting` is set. `CDrawContextEAGL` keeps its viewport at
`+0x234`. Verified: command queuing, the EAGL constructor, `BeginDraw`, `EndDraw`, class
setup and shutdown. Member names and the small `Rebuild` helper are inferred.
[`GetFogValue`](research/particle-drawing.md) also matches. It clamps the linear fog
factor to the unit interval and returns whether that factor is positive.

[`DrawContextMatrices.cpp`](../src/camera/DrawContextMatrices.cpp) adds two
verified setters, reconstructed with AI assistance from GR8E69. `SetCamera`
at `0x8012ded8` stores pointers to the camera and its matrices at offsets
144 and 208 within the camera. It updates only the first cached product.
`SetViewport` at `0x8012e230` obtains the clip-to-view matrix from the
viewport, multiplies it by the screen matrix and updates the final product.
The products at context offsets 0, 64 and 128 use the same sixteen ordered
assignments as [matrix multiplication](Matrix.md#rotation-coordinate-conversion-and-startup).
The setters contribute 856 and 1,704 code bytes.

The constructor at `0x8012d400` obtains the screen matrix via the slot at
`+80` of the table reached through `CScreen+100`. The original accessor
returns the address of `CScreen+32`, and callers read its full matrix. The
shared declaration models this as a const reference. The historical return
spelling, the four initial factors at `+0xe0` and the meaning of `+0xfc` remain
uncertain. Of the three visible-list pointers identified in `SceneUpdate.cpp`,
only the first and third are zeroed during construction.

The constructor now matches its full 2,776-byte body and four-byte constant
pool alongside both existing setters. The private matrix helper follows the
defaulted identity argument in [Frontline's CMatrix.h](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/include/game/CMatrix.h)
by kyleckroeger and contributors ([CC0 1.0](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/docs/Licensing.md)).
Each of the three instances uses the default zero argument. This lets ProDG
reuse the initial zero across the class initialization checks. The optional
identity path uses [Rising Sun's `GetSlot(0)`](Matrix.md), also seen in
`CDrawContext::AddCommand` when no model-view matrix is set. This caller
establishes only the default path. The parameter type and original
constructor spelling remain inferred.

[`test_draw_context_matrices.py`](../tests/test_draw_context_matrices.py)
checks both initialization states, the untouched pointer and the three
products before and after each setter. The screen and viewport accessors
are stubbed. No rendering or game runtime was exercised.

## Motion blur

`MotionBlur` is a namespace, shown by its function and static symbols. `SetFrameBlur` starts a
ramp to an amount; `Update` runs state 1 (ramp up), 2 (hold) and 3 (ramp down). `Update`'s empty
`case 0` gives the decision tree its root and is inferred. The state numbers' meanings are
inferred from the code. An unreferenced zero word at `0x8029a5c8` sits between `Update`'s and
`Pause`'s literals; no source for it is known, so `Pause` is its own fragment.

## Glare

`CGlareManager` keeps a table of `CGlareResource` built from the level's type 15 and 16 resources, and a free-list pool
of 64 glares tagged `source/system/freepool.h:38`. The constructor and destructor match with the
[scoped moving-node storage](research/particle-manager.md) also used by IParticleSystem.
The position occupies a CVector3 at `+64`. Its fourth component starts at one, as does the
draw-enabled word at `+80`. The resource pointer follows at `+84`. The verified SetPosition
copies only XYZ. The typed declaration retains the 112-byte pool stride.

## Decal manager

`CDecalManager` is a scene node with a private singleton. It holds an `_STL::vector<DecalSet>` at `+64`, one set per type 34
level resource, and a live decal count at `+60`. A `DecalSet` is 16 bytes: an `_STL::list<Decal>` and, at `+12`, its level
resource. `ClearDecals` empties every set, `Reset` also puts the manager back in the scene, and `AddBulletDecal` finds the
surface's decal CRC from the collision's first contact. `Draw` submits `ExecuteDraw` to render bin 7. The contact's word at
`+36` is read as a surface record here; that reading, and the record's two names, are inferred.

The singleton accessors now match using the local symbol `g_pSingleton` in `decal.cpp`, file index 477.
The allocation label at `0x8029a354`, 300-byte allocation and destructor agree with
[DecalStorage.h](../include/game/DecalStorage.h). The allocator at `+56` is passed to each
DecalSet constructor. DrawTextured begins at `+80`. Destruction deletes each texture before
releasing the draw object and the vector. BeginUpdate returns immediately.

Init configures alpha blending, depth comparison and disabled depth writes. For each level
resource it loads the texture named by record one, converts record six to radians, appends a set
and uses the shape offset in the file's sixth word. A missing texture emits the warning at
`0x8029a388` and stores a null texture. The set keeps the original resource pointer in both cases.
The renderer state and vector growth match with the established EAGL and STLport profile.
[PowerPC checks](../tests/test_geometry_effects.py) exercise singleton reuse and destruction.

## Character shadow

`CCharacterShadow::InitProjector` creates the `npcshadow` projector once and clears its word at `+592`; on failure it
clears the fields at `+16` and `+32`. `SetShadowCaster` stores the object and looks up its `JO_hip_L` and `JO_hip_R` joints.
The AI-assisted `InitData` and `AttachProjector` fragments match at
`0x800677a4` and `0x800679e8`. The first caches resource 25 field 30.
Resource 27 field 60 enables an override from fields 61 through 68.
The defaults and image pointer occupy 32 bytes of initialized data at
`0x802c1c58`. The second averages the two hip positions in local space
only when both indices are strictly positive. It transforms that point to
world space or takes the caster position directly, adds three to Z and
points the projector down. Its five constants begin at `0x8029a160`.
`tests/test_animation_materials.py` covers cached data, overrides and both
position paths with stubbed resource and scene calls. The AI-assisted `Draw` reconstruction
at `0x80067d78` obtains the caster box and camera position through virtual
calls. It disables the projector at the fade distance or when alpha fails
the strict 0.01 threshold, limits each projection dimension to 0.5 and
appends the shadow to the context list only for a visible adjusted box.
The original and native disabled and missing-projector paths are covered in
`tests/test_animation_materials.py`.

## GameCube screen

The GR8E69 `Screen.cpp` record at symbol index 396 ties the two screen
tables at 0x802e15f8 and 0x802e1570 to the base class and EAGL platform
paths. The table pointers are at +100. The platform overrides identify the
shutdown, orthographic context, context creation and deletion slots. The
last two slots call the base clear and capture functions. The capture
callback prints a diagnostic and returns zero.

[Screen.h](../include/game/Screen.h) covers the 104-byte base. The
constructor receives the width and format enum types named in the symbol.
The view-to-screen getter adapts the corresponding
[CC0 Frontline code by kyleckroeger and contributors](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/Screen.cpp).
Rising Sun halves signed integer dimensions before conversion, scales Z
by the unsigned depth maximum times −1/32 and overwrites the resulting X
and Y translation with 2048. The matrix begins at +32 and its validity
flag is at +96.

The [platform view](../include/game/LoopScreen.h) is bounded by the
960-byte `g_screen` symbol. The device, render context and loader pointers
are at +112, +116 and +120. The embedded camera and viewport occupy slots
at +128 and +832. Only observed accesses inside these slots are modeled.
The orthographic draw context pointer follows at +944. Creating a draw
context first requests a viewport, sets its color and shape and allocates
576 bytes with flag 1024. The viewport at draw context +564 is released
before virtual deletion. The device itself requests 20 bytes.

[SetCurrent](../src/game/Screen.cpp) handles loader format 1
by selecting 512 × 528 and 50 ticks per second. The separate VI format
switch selects NTSC, PAL or MPAL data. The PAL branch writes the width
into a local copy but passes the original mode to the extension. The
function then sets up the FIFO, depth and frame buffers, orthographic
view, fog and initial frame transitions. The allocation callbacks retain
both original diagnostic tests. The retrace callback tests the private
draw completion flag and its own frame count. The wait path restarts the
frame on a swap and clamps the elapsed count to at least one.

The safe area, viewport setup and fog initialization now match.

- The safe-area calculation rounds each edge toward zero. Its X inset
  literal at 0x8029956c precedes the double-aligned pool at 0x80299570.
  [`CScreen::SetupSafeArea`](../src/game/Screen.cpp) matches 412 bytes
  of code and 28 bytes of constants. Modeling both axes and their insets
  with a local single-float dimension type reproduces the original operand
  order. This type is inferred and leaves the screen layout unchanged.
- The EAGL constructor matches with a real [camera member](Camera.md#embedded-camera-initialization)
  and two viewports. The inferred viewport constructor stores its width and height
  arguments as the right and bottom edges.
- The file initializer builds the fog object and matches. The separate startup entry and
  its four-byte pointer at 0x802959bc call the original initializer.

[Isolated PowerPC tests](../tests/test_gamecube_screen.py) compare the
camera and viewport storage, safe area, cached screen matrix, frame wait
and viewport cleanup against the original. Graphics and device services
are stubbed. Video output and hardware timing remain untested.

## Sprite submission

The `sprite.cpp` fragments from `0x8005d268` to `0x8005e6a4` include draw
object setup and shutdown, shape binding, both pairs of coordinate and color
helpers, the existing STQ helpers and all five draw entries. The local helper
and global pointer names are resolved in this original file. The shape
initializer relocates the first entry, creates an 88-byte TAR, selects clamp
mode and reads signed dimensions. The retained counter at `0x802c1be0`
increments on every initialization.

The volatile-buffer guard reserves 1 KiB for a simple draw, 4 KiB for a quad
and 1 KiB per polygon vertex. Equality fails the check. The transformed path
applies each enabled screen scale and displacement before rounding with
`floorf(value + 0.5f)`. A full-screen quad bypasses that transform. The first
three comparisons reject magnitudes at least `0.0001`, while the final
comparison requires a smaller magnitude. This preserves unordered comparisons.
Quad indices are `0, 1, 3, 2`. Polygon mode alternates the first and last
remaining vertices, with a single middle submission for an odd count.

The simple draw's separately named half-pixel constant at `0x80299ae4`
precedes the aligned conversion pool. The primitive group owns its common
quad order and three rounding literals at `0x80299b08`. All emitted data
matches without substituting original data for generated output.

## Loading screen geometry

`DrawLoadingScreen` brackets a full-screen sprite with orthographic context
calls. `DrawLoadingScreenFull` adds the optional full progress bar and two
icons. The bar starts at vertical coordinate 361 and is five design units
high. The icons are inset by 80 or 40 design units depending on video mode.
`DrawLoadingProgress` scales both the bar width and its final texture coordinate
by progress. The icon counter at `+0x0c` advances only when the icon is present
and wraps after frame 32. Opaque black quads precede the two animated polygons.
Cosine modulates their horizontal radius, and the original sine call remains
even though the vertical radius is constant.

The four-vertex aggregate initializers account for the compiler's per-record
clears and temporary copies. The smaller full-screen draw retains the unit
literal at `0x802b6098`, directly after its two conversion factors.
`tests/test_sprite_loading.py` checks original and native vertex payloads,
buffer boundaries, signed dimensions, video modes and frame wrap with stubbed
draw calls. This does not test hardware rendering.

## Material animation and partition visibility

`CCompartment::CullTreeNodes` matches all 1,596 bytes at `0x80070d50`.

[MaterialAnim::Update](../src/staticmesh/material_anim_update.cpp) matches all
2,040 bytes at `0x8006c3cc`. It reads a rate, mode, reverse flag, floating-point frame and
a vector of matrix pointers at +20. The count at +36 governs 28-byte keys
starting at +40. Mode 1 wraps to frame zero. Mode 2 clamps and reverses at
the endpoints. Mode 3 uses the first key. The code interpolates UV offsets,
two scale values and three angles, then applies the centered transform to
every bound matrix. Binding the axis reference after the temporary rotation
matrix and passing the matrix initialization flag by reference for the
translation preserve the original address calculations. The local GCC 2.95 `bad_alloc::what` body supplies the native string
at the start of the 40-byte constant range at `0x8029a778`. The other
container profiles keep their existing declarations. See [STLport](STLport.md)
and the [container notice](../src/stlport/CONTAINERS_NOTICE).

The branch and leaf storage follow the serialized GR8E69 partition records.
The traversal uses the [CC0 Frontline compartment reference](research/frontline-mid.md)
and the packed bounds already used by `IsVisible`. A ten-plane mask carries
only intersections into each child. Light positions are tested against the
oriented bounds and at most four indices go to each eligible leaf record.
Bit 0x800 remembers visibility.
[HideNodes](../src/geometry/compartment_hide.cpp) now matches all 300 bytes
at `0x80070c24`. Local pointers to the per-part group and model entries
preserve the original base and index order. The loop skips absent groups,
clears the referenced visibility bytes and preserves all other node flags.

[InitClass](../src/geometry/compartment_class.cpp) checks the file-local
`bReady.4954`, stores the screen pointer and registers `Compartment::Lights`
when the flag is clear. The symbol alias follows the original local entry,
as in the static mesh initializer. The function leaves the flag unchanged.
`GetShared` returns the address of `g_GlobalCpt` and `UnLoadShared` passes
it to `DeInit`.

The [light block](../src/geometry/compartment_light_block.cpp) holds sixteen
32-byte entries and a count at +512. The file-local `Clamp0to255` at
`0x8006d4dc` bounds each floating RGB channel. The fourth color word comes
from the scalar argument. Its interpretation as a radius is inferred.
The position's fourth component is one. [DrawCompartment](../src/geometry/compartment_draw_callback.cpp)
matches 264 bytes at `0x80071b84`. It walks four 544-byte slots, stopping at
the first matching index. The slot pointer supplies the count while the
slot number indexes the source entries. Only active entries are copied to
the registered block.

[DrawInstance](../src/geometry/compartment_draw_instance.cpp) matches 408 bytes
at `0x80071c8c`. It sets writable computation indices to three, then applies
the byte scale and four offsets from the record at argument 3. Each offset
is an unsigned byte multiplied by `1/127` and biased by minus one. The
instance uses the context matrix at +192. Drawing is followed by restoring
the global color defaults. The name at `0x8029ace4` and conversion factor at
`0x8029ad18` use separate native read-only sections around the eight-byte
aligned constant pool. All 56 bytes are checked, ending immediately before
the existing `IsVisible` constant at `0x8029ad1c`. The model variable walk
follows the same interface as `CStaticMesh::DrawMesh` above.

`CVolFrustum::Set` stores the projection dimensions and clip distances at
+276 through +288 and constructs six planes. It intersects the far plane
with a ray along the cross product of side normals to derive a bounding
radius. It matches all 964 bytes at `0x8013f000`.

`test_animation_materials.py`, `test_partition_visibility.py` and
`test_volume_bounds.py` compare original and rebuilt PowerPC execution on
controlled inputs. They use stubbed matrix, light, intersection and drawing
callees. They do not validate a rendered frame.

## Device teardown and rendering resources

The 20-byte EAGL device begins with a four-byte extension pointing back to
its owner. Context removal drains the head at +12 before both current render
pointers are cleared. Teardown removes type registrations, unregisters the
six matrices registered by `SymbolInit`, frees three pools and walks the
20-byte render-method registrations. The GC buffer constructor clears all
four words. The ordinary TAR is 88 bytes. Its runtime array destructor
advances by 96 bytes and passes that same stride to the free callback.
The extra eight bytes remain unidentified. The extension starts with
bilinear filtering, linear mipmapping, repeat on both axes and zero bias.

`CFont` keeps twelve-byte entries in the STLport vector. A repeated name
pointer shares a handle and increments its count. The final release destroys
the handle and erases its entry. The screenshot helpers derive signed
viewport offsets from the shot grid and add either a subpixel grid offset
or the indexed Poisson sample. These exact matches verify compiled code
and literal placement without exercising hardware rendering.

## Further GR8E69 draw matches

`AcquireDecal` now matches all 576 code bytes and its four-byte literal.
The end pointer is saved before choosing the first candidate for eviction.
It selects the first set with the requested CRC. At 256 live
decals it removes the oldest member from a largest set, keeping the first
set on ties. The new decal is cleared, belongs to the requested set and
starts with a fade of minus one. The collision path optionally reverses
the contact normal, chooses an axis from the relative magnitudes of its
X and Z components and constructs the other two axes with cross products.
It applies a random Z rotation and scale to the four corners. Each has
a local normal offset of 0.005.

ExecuteDraw loads matrix slot zero and updates the EAGL model matrices.
It configures a white channel with depth and blending already set by Init,
disables fog if active and submits quads only for nonempty lists. Each
vertex writes three positions and two texture coordinates through the
GameCube FIFO. The order is 0, 2, 3, 1. The tests trace all twenty writes
of one quad, the empty-list case and fog state changes.

[`CGlareResource::Init`](../src/game/game_glare_resource.cpp) matches all
396 code bytes at `0x8006d208` and 20 bytes of constants at `0x8029a848`.
The two fade comparisons use zero in f11. The cone checks reuse another
zero in f13. A GNU C++ local register declaration for the fade value
reproduces the allocation on the shared ProDG profile. The original
source spelling is unknown.

The initializer corrects a negative fade start in the resource but still
compares the end with the original signed start. For example, a start of
−5 and an end of 2 become 5 and 2. When both cone angles are zero the
cosine calls are skipped. Otherwise an inner angle outside [0, 90) resets
to zero. An outer angle at or below the corrected inner angle becomes
the inner angle plus 30 degrees. The tests cover 63 combinations and
check the arguments of the cosine, texture and clamp calls.

[CGlare::IsVisible](../src/game/game_glare_visible.cpp) now matches all
168 bytes. The routine clears a 12-byte position, copies XYZ and passes a
separate coordinate copy and the third record's radius to the active
viewport. The [PowerPC fixture](../tests/test_geometry_effects.py) checks the
viewport, position, radius and return value with the sphere test stubbed.

The compartment draw entry refreshes the active frustum and rebinds
animated and swapped textures. Model drawing can reset the four light
slots on a new frame, reuse a previous compartment's slot or select the
next slot. It binds space for sixteen lights, filters them against the
root box and supplies the selected mask to CullTreeNodes. This view
preserves the original capacity assumptions. The first model uses bin 3,
later models use distance keys in bin 8, and instance variations use bin 9.
The original draw-context matrix is restored after the instance loop.
The root test uses the same packed bounds as the existing
[Frontline-derived traversal](../src/geometry/compartment_cull.cpp).

[Isolated PowerPC tests](../tests/test_geometry_effects.py) compare the
original and compiled entries, including light selection, model bins,
resource corrections, vertex placement and the command stream. Rendering,
texture loading and randomness are stubbed at selected call boundaries.
These checks do not establish full-game or hardware behavior.
