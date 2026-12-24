# Level images, model variables and texture binding

The later [scene and collision follow-up](scene-partials.md) matches `BuildSymbolLookup`,
`GetVariableFromSymbolLookup` and the `InitGeomExt` model loop. `CCompartment::Init`
has since [matched and linked](#register-allocation-in-ccompartmentinit).
Measurements below are those of the original batch.

This AI-assisted reconstruction uses the GR8E69 Disc 1 revision 0 executable, its symbols and the project's existing ProDG 3.8.1 profiles. Field names describe accesses in the executable. The headers expose the portions used here and do not establish complete disc formats. The EAGL loader declarations retain the [NFS attribution](../../src/eagl_loading/NOTICE).

## Verified functions

The level and mesh batch adds 21 verified functions covering 5,540 code bytes. This includes the [collision database](cdb-setup.md) and [symbol search](../Loading.md#symbol-lookup-and-model-loading) previously measured as partials.

| Functions | Code bytes |
| --- | ---: |
| CCDBObject::Init | 796 |
| CCompartment::InitInstances and CInstanceModel::LoadInstDef | 1,696 |
| CInstanceModel copy constructor and destructor | 512 |
| EALA::EAGLLoader::LoadFromMemory with relocations | 500 |
| EAGL::SymbolPool::Search | 280 |
| _GetGeomRangeEnd | 124 |
| CCompartment::InitGeomExt, recursive walk | 328 |
| AnimShape::Init | 412 |
| VariableMap::capacity and index | 24 |
| BitField::GetBit and both GetMemoryImageSize overloads | 116 |
| ModelShape_iterator constructor, TAR_iterator constructor and dereference | 136 |
| Model::GetTARList | 564 |
| Model::Variable::IsModifiable | 24 |
| TLT_FindExtData::Reset | 28 |

The bit field has a two-byte bit count followed by the packed bytes. Bit zero uses the low bit of the first byte. A shape iterator converts a variation number to a 96-byte stride. A TAR iterator applies that stride only to entries selected by the mask. The lookup helpers preserve the original assumption of valid indices and storage.

The AI-assisted `GetTARList` reconstruction at `0x801d9e78` now matches.
It scans to the null name by advancing over each packed record and rounding
the variation mask size to whole words. A null or missing name leaves the
empty return value.

[Model::SetTextures](../../src/eagl/eagl_model_textures.cpp) at `0x801d9a94`
now matches and links all 996 bytes. A reference to the iterator's item
table keeps both loads after the variation test relative to the iterator
base. The end comparison still uses the table address as the sentinel.
The [PowerPC cases](../../tests/test_level_setup.py) check null, missing,
long and short names and a nonzero variation offset.

The matching model variable lookups used by
[DrawInstance](../Rendering.md#material-animation-and-partition-visibility)
walk 16-byte records. [find_first](../../src/eagl/eagl_model_variables.cpp)
at `0x801dad94` matches 144 bytes and returns the first prefix match.
[find_end](../../src/eagl/eagl_model_variable_end.cpp) at `0x801da9fc` matches
156 bytes. It searches backward, returning one past the last matching name.
It tests a 32-bit address sentinel before reading any candidate. Both return
the table end on a miss. The [PowerPC cases](../../tests/test_level_setup.py)
cover both records, an absent prefix, an empty prefix and a zero-length table.

## Message logging

[`EAGL::PrintMessage`](../../src/eagl/eagl_print.cpp) now matches all 212 bytes.
It copies the argument record from `__builtin_saveregs()` directly, using
the same ABI as `font_drawf.cpp`. The earlier `va_start` expansion called
`memcpy`. [PowerPC tests](../../tests/test_level_setup.py) cover suppressed
output, an installed handler and the `vfprintf` fallback.

## Original comparisons

The [mesh initializer](static-mesh-init.md) and the [loader constructor and resolver](loader-resolution.md) have separate measurements. The original batch used the guarded comparison workflow for each row. Each row counts original executable bytes. Native sizes may differ.

| Function | Target bytes | Native similarity |
| --- | ---: | ---: |
| CCompartment::Init(CRtcFile *) | 10,592 | 86.36% |
| CCompartment::InitGeomExt, model loop | 444 | 82.85% |
| CCompartment::BuildSymbolLookup | 592 | 84.70% |
| CCompartment::GetVariableFromSymbolLookup for void pointers | 688 | 77.86% |
| Model::SetTextures | 996 | 99.95%, later exact |
| CStaticMesh::RegisterAllTextures | 248 | 86.02%, later [exact](static-mesh-init.md#shape-map-and-texture-registration) |

The animated texture initializer reads the saved state as a word and stores its low byte. A missing entry selects looping playback at 30 frames per second. The first shape supplies the compression flag. For compressed data the last two offsets select swap buffers and the frame count excludes both. The uncompressed path clears both pointers.

## Reading the compartment

The initializer reads an 84-byte header. Before deserialization, a nonzero offset at +0x50 selects the trailing detail database. Its byte size is subtracted from the input length. The stream tracks ranges for one object graph. A pointer callback can skip the associated block. File data lengths round up to multiples of 128. The four tables at +0x14, +0x1c, +0x24 and +0x2c use the same count and pointer/length pairs.

The material table at +0x3c precedes [instances](compartment-instances.md) at +0x34 in stream order. Instance definitions advertise a 96-byte start block and visit 18 words of each 80-byte variation beginning at +16. The two primer tables advertise 12 plus 20 bytes per entry. The callbacks themselves visit a sequence of eight-byte pairs after the 12-byte prefix. The range helper reads the second word of each pair. The meaning of the additional space remains uncertain.

After loading, the routine binds animated shapes from the level and the shared compartment. A matching swap name selects a shape, sets its state to O and advances it. The endian-adjusted model number selects up to three texture bindings. Per-material matrix bindings are looked up over the selected group range. Finally the group visibility halfwords are cleared and the compartment draw flag is set.

## Geometry and name lookup

A leaf contributes two slots per group record. Branches visit both non-null children. Model variable names beginning with I or C select a slot and a numeric suffix. The lookup builder starts at the first MOHM prefix and skips intervening names. The lookup checks hash and spelling, then falls back to a model prefix search when it has no modifiable value. Both the compartment and loader maps use signed remainders. Negative values address the tail of the entry storage before the bucket array. The fixed capacity and valid-input assumptions follow the executable. No validation for arbitrary input is implied.

The recursive walk computes a byte offset from the part index. The group pointer is one pointer width beyond that offset, after the table count. The other overload still differs in the model loop. Stream inlining, live ranges, iterator temporaries, loop exits and allocation paths account for many differences in larger bodies. All allocated constant sections are checked separately.

## Runtime checks

The PowerPC fixtures compare original and native calls with deterministic inputs. They cover nested instance and primer callbacks, skipped pointers, detail database sizing, relocation keys, model and shape registration, swap tags, material bindings, initial visibility, fallback lookup, collision chains, variable permissions, compressed animation buffers and diagnostic dispatch. They use controlled stream, allocation, loader and graphics services. They do not test a full level load or GPU output.

## Compartment lifetime

The GR8E69 constructor, destructor and DeInit at `0x8007062c`, `0x80070774` and `0x80070270` match the pinned executable. [CompartmentStorage.h](../../include/game/CompartmentStorage.h) enables the seven 16-byte vectors for these fragments. Destruction walks animated shapes in reverse container order, destroys each instance model and releases two lists of reference-counted loaders. The intervening pointer vector is named by analogy with the first model list. Its elements are only observed through container teardown here.

DeInit disables drawing and unregisters each loaded model's matching texture references from the global animated and swap lists. The local animated list is destroyed and reconstructed between these walks. The two loops have distinct native texture iterator temporaries. An inline count accessor taking the list by reference preserves those lifetimes. The global object's symbol is resolved in the original `compartment.cpp` file scope.

Only nonshared compartments delete the per-material binding vectors. The two shape collections and texture image are unregistered when the packed model table is absent. The header pointer is then cleared, instance loaders released, and any symbol table deleted and cleared. [PowerPC checks](../../tests/test_geometry_effects.py) exercise the shared and nonshared paths with and without packed models.

## Register allocation in CCompartment::Init

[`CCompartment::Init`](../../src/geometry/compartment_setup.cpp) now
matches all 10,592 bytes at `0x8006d60c`, plus 168 read-only bytes and
12 writable bytes under the same ProDG 3.8.1 profile.

In the texture swap loop, `GetData` returns the variable's data when
modifiable and clears its output on failure. The lookup passes a local
pointer initialized to null and copies it out only on success. The caller
checks the result before registering the texture. A missing group leaves
the format string unchanged. The local names and helper boundaries are
inferred.

Those two details affect code outside the helper. In the compiler's
allocation dump the scaled model index stays live for 69 instructions,
one longer than in the earlier separate lookup. It can now reuse r26
with a later material lookup. The iterator address uses r31 and the
texture output address uses r22. Keeping registration in the caller
makes the load at `+0x2394` use the stack slot directly at `436(r1)`.
This resolves the last five instruction differences from the previous
comparison.

The [isolated swap test](../../tests/test_compartment_setup.py) loads two
models and selects the second with a byte-swapped index. Its three texture
lookups return a valid variable, the end iterator and a read-only variable,
in order. Both the pinned routine and the linked build check the
modifiability of the two valid iterators and register only the first
texture. This exercises the scaled index, iterator and cleared TAR output
with distinct values. Additional cases exercise both out-of-range group
indices and a modifiable variable whose data pointer is null. Loader and
texture services are stubbed.
