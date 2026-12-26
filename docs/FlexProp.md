# FlexProp and string CRC evidence

[kyleckroeger’s research offer in issue #4](https://github.com/lifewillbeokay/moh-rising-sun/issues/4) highlighted CRC-derived FlexProp setting names. That useful lead prompted this reconstruction of the GameCube lookup path. The detailed notes and 241-name list were shared after these fragments were reconstructed and are now available in the [PS2 FlexProp research](research/ps2/flexprop-crc-names.md). These bodies and scoped storage views were independently reconstructed from the pinned GR8E69 executable with Codex assistance; no name from that list or PS2 layout is claimed as evidence for the accepted source here.

## Accepted lookup path

`src/flexprop/` reconstructs field search and its comparator, name-to-key wrappers, typed scalar/list access, position access and class ancestry queries. `src/string_crc.cpp` reconstructs their string hash dependency. The original lookup fragments comprise 25 functions and 1,552 executable bytes; the string-table/database helpers add seven functions and 436 bytes, the database loading/cleanup extension adds four functions and 3,396 bytes, and the matrix getter adds one function and 240 bytes. Individual ranges and generated string/constant storage are recorded in their manifests.

`FlexProp` holds a format pointer at offset zero. The format’s pointer at `+4` leads to a class-description record containing its name at `+0`, parent at `+8`, field count at `+12`, and a variable tail of twelve-byte field records at `+16`. Each field contains a signed CRC key, a type word and a byte offset. The original `bsearch` stride, comparator and field accesses independently establish those three words. The zero-length array in the scoped header represents the variable tail; it is not a complete class allocation.

`FlexPropFormat::GetField` searches each class’s sorted fields, then its parent if no field matches. Its twelve-byte search record initializes only the key, which is the only word the comparator reads. Comparisons use signed 32-bit ordering; CRC bit patterns must retain that ordering when interpreting these field arrays.

`GetDataPtr` returns null for a missing field; otherwise it adds the field offset to the format’s `0x3c`-byte prefix. `GetFieldOffset` returns -1 for a missing field, and `GetData` adds an already supplied byte offset without validation. Integer, enum, float and boolean getters retain original diagnostics and zero/false fallback results. List lookup returns the original shared empty-list object when absent; the script group filters now establish its signed count and variable tail of signed
32-bit values; complete allocation and serialization remain unknown. See
[the script evidence](Script.md#thread-lifecycle-queued-delivery-and-group-filters). The private empty-list symbol is scoped to the original `flexprop.cpp` record and remains uncredited context.

Name-taking wrappers hash the exact input and call their integer-key overloads. Both string-getter overloads are accepted; the integer-key implementation uses the recovered string-table virtual interface described below. `GetFieldType` returns zero for an absent field. `GetClassName` reads the first class name; `IsA` compares names with `strcmp` while following parents. Case folding is not added.

Position accesses confirm floats at format offsets `0x30`, `0x34` and `0x38`, with `SetPositionZ` writing the last. The now-reconstructed matrix getter independently verifies the twelve-float transform prefix beginning at `0x0c`; see [matrix reconstruction](#matrix-reconstruction). The position helper writes only the first three floats of the independently recovered 16-byte CVector3 representation; its fourth word is preserved. The database loaders below establish the remaining leading name/size fields. Complete allocation sizes, original field spelling and historical return-type spelling remain unproven.

## CRC details useful for future name recovery

The matching `GetStringCRC` operates on unsigned string bytes, stops before the terminating zero, and performs no case conversion or other normalization. Null and empty inputs return zero. Nonempty inputs start at `0xffffffff`, update as `table[(byte ^ crc) & 255] ^ (crc >> 8)`, and complement the final result.

The private `crcTable` at `0x802b7fc0` belongs to the original `crc.cpp`
file record. A [data-only object](../src/data/script.s) now generates
all 256 read-only words from the reflected polynomial `0xedb88320`.
The public label in that object lets the verifier locate the table.
The original symbol remains local. The [script registrations](Script.md#scheduled-checks-and-gameplay-messages)
use the same polynomial after upper-casing each callback name.
A matching CRC alone cannot establish a setting’s spelling or semantics.

## String-table and database extension

The [EA reference comparison](research/ea-shared-code.md) highlighted the same
FlexProp and string-table families in Rogue Agent and European Assault. The
following seven functions were independently reconstructed from Rising Sun's
instructions with Codex assistance; no source from those games was imported.

| Function | GR8E69 address | Code bytes |
| --- | --- | ---: |
| `FlexProp::GetString(int) const` | `0x801265b4` | 120 |
| `StringTable::Create(char *)` | `0x801268ec` | 68 |
| `StringTableImpl::StringTableImpl(char *)` | `0x80126930` | 140 |
| `StringTableImpl::LookupString(int)` | `0x801269bc` | 36 |
| `FlexPropDatabase::Rewind()` | `0x8012617c` | 20 |
| `FlexPropDatabase::GetNumProperties()` | `0x80126190` | 28 |
| `FlexPropDatabase::GetPropertyByIndex(int, FlexProp &)` | `0x801261ac` | 24 |

The integer-key string getter reads a four-byte index from the field returned by
`GetDataPtr`, then dispatches through `g_pStringTable` (`0x802c4ae0`). The original
virtual call reads the signed adjustment at vtable `+8` and function pointer at
`+12`. The original 24-byte `StringTableImpl` vtable at `0x802e8258` identifies
`LookupString(int)` in that slot and contains no destructor entry. The source
uses a virtual C++ interface, not a manually assembled dispatch table.

A missing property prints the original diagnostic and returns an empty string.
An existing property delegates even if its index is zero; the original lookup
returns null for zero. These two cases must not be conflated. The complete
56-byte diagnostic/empty-string pool at `0x802a6d68` matches, including padding.

`Create` requests eight bytes from `DWI_alloc`, with the observed flag value 1024
and original diagnostic label `source/ai_script/flexprop.cpp:700`, then invokes
the constructor. Its complete 36-byte string pool at `0x802a6e04` matches. The
allocation, constructor stores at offsets zero and four, virtual call and original
lookup independently support an eight-byte implementation object containing a
vtable pointer and data pointer. Original field names and access control are not
recovered. No extra allocation-failure check or virtual destructor is introduced.

The serialized data view has a signed four-byte count followed by pointer-sized
entries. The constructor converts the count in place, converts each entry using
the original `ChangeEndian<char *>`, then adds the original buffer base. It keeps
the entry reference across that call and reloads the stored buffer/count for each
loop test. A nonpositive count skips the loop; no bounds validation is added.
`StringTableData` names this variable-length prefix, not a fixed allocation or a
portable host-side parser. The linked lookup returns null for index
zero before reading the object. Otherwise it scales the index relative
to the start of the buffer and loads the pointer past the four-byte count
without checking the bounds. Both the 36-byte function and the 24-byte
virtual table match. The [PowerPC tests](../tests/test_base_destructors.py)
exercise the early return with a null object and three nonzero indices.

The three database methods are static: the index arrives in the first argument
register and the output reference in the second. The private `g_properties`
object is a 16-byte STLport vector at `0x8032cda0`; its iterator is a four-byte
pointer at `0x8032cdb0`. The original load/unload paths corroborate the pointer
array, destruction/reset and end-pointer accesses. The existing attributed
STLport subset reproduces all three methods without a replacement container
layout. `Rewind` selects `begin()`, count uses `size()`, and indexed access stores
the selected format pointer without checking bounds. Both private globals remain
original storage, resolved within the `flexprop.cpp` file record.

The matrix getter is now accepted below.

## Database loading and cleanup

The next pass through the [EA reference leads](research/ea-shared-code.md) adds
four larger methods, independently reconstructed from GR8E69. The existing
attributed STLport implementation supplies their string, map and vector behavior;
no implementation from Rogue Agent or European Assault is substituted.

| Function | GR8E69 address | Code bytes |
| --- | --- | ---: |
| `FlexPropDatabase::LoadClasses(void *, int)` | `0x80125438` | 1,396 |
| `FlexPropDatabase::UnloadClasses()` | `0x801259ac` | 104 |
| `FlexPropDatabase::LoadProperties(void *, void *, int)` | `0x80125a14` | 1,712 |
| `FlexPropDatabase::UnloadProperties()` | `0x801260c4` | 184 |

All four complete compiler objects contain only code: **3,396 executable bytes**,
with no new data or BSS ownership. Inlined STL operations are part of these game
functions, counted once in the reconstructed-game category. Calls to separately
emitted library instances retain those instances' existing ownership.

Together with the earlier query helpers, these cover all seven named
`FlexPropDatabase` methods in the target symbol inventory. The direct-call map
connects the loaders to `PatchUpAllPropertyData` (`0x80120c00`) and the cleanup
methods to `FreePropertyMemory` (`0x80121f30`). The query methods feed trigger
initialization and leaf-trigger checks; static calls do not prove runtime reachability.

The original setup caller first creates the string table, then passes header
fields `+0x40`/`+0x44` as the class buffer/count. It next passes the header base
itself and fields `+0x48`/`+0x4c` to `LoadProperties`. This independently identifies
the relocation base at that call site and the setup order. Those callers are now reconstructed in the
[BPD setup and cleanup extension](BPD.md#property-setup-and-cleanup).

### Record and container evidence

The `ChangeEndian<FlexPropClassFormat *>` calls and STL map symbols recover the
class name `FlexPropClassFormat`. It replaces the descriptive class-view name;
`FlexPropClassView` remains an alias for earlier source. The loader and existing
field/class-name/ancestry queries independently establish this variable prefix:

| Class-record offset | Reconstructed field | Evidence |
| --- | --- | --- |
| `0x00` | `char *name` | Pointer endian conversion, string-index lookup and map key |
| `0x04` | `int recordSize` | Signed-int conversion followed by byte-wise advance to the next record |
| `0x08` | `FlexPropClassFormat *parent` | Pointer conversion, name resolution and parent traversal |
| `0x0c` | `int count` | Signed-int conversion and signed field-loop bounds |
| `0x10` | `FlexPropField fields[]` | Twelve-byte stride; key/type/offset words at 0/4/8 |

The property prefix similarly has `char *name` at zero, the class pointer at
`+4`, a signed record size at `+8`, twelve transform floats at `+0x0c`, and
four-byte payload words starting at `+0x3c`. Existing `GetDataPtr` independently
uses `+0x3c + field.offset`. Field names remain descriptive; these declarations
are variable-length conversion views, not complete allocations or portable parsers.

The private `g_classes` map at `0x8032cd80` and `g_properties_map` at
`0x8032cd90` each occupy sixteen original bytes. Their string keys and pointer
value types come from the original emitted tree-instance names and are supported
by lookup, insertion and cleanup. Both maps, the vector and its iterator remain
original storage, bound to the original `flexprop.cpp` file record. No container
implementation or fabricated layout is added to replace STLport.

### Preserved behavior

`LoadClasses` converts each record's name, size, count and parent in that order.
Within each field it converts type, offset and key, then resolves the class name
through the string table. It retains the original preliminary map lookup even
though that result is overwritten, and stores the record under its name. After
all records are registered, a separate traversal resolves nonzero parent indexes
through string names and the class map. This permits forward parent references.
The intermediate name pointer is stored in the parent field before replacement
with the class-record pointer, as in the original.

`LoadProperties` converts its leading fields, the twelve floats and every payload
word up to the record's converted size. It resolves the name and class, retains
the preliminary property-map lookup, assigns the map entry and appends the record
to the vector. It then visits that class and every ancestor. For each descriptor
whose type is exactly 6, it adds the supplied base address to the four-byte payload
word at the descriptor's offset. No other type is rebased here. The integer
representation and pointer conversions model the original 32-bit target; they
do not establish a portable serialization contract or ownership of the base buffer.
The routine advances by each record's size and finally calls `Rewind`.

Neither loader clears existing containers first. Duplicate names overwrite map
values, while the property vector still receives each processed record. Missing
class/parent names are not checked before dereferencing the map result. Record
sizes, alignment, counts and parent cycles are not validated by these methods;
the reconstruction does not add those checks or change the conversion order.

`UnloadClasses` clears the class map. `UnloadProperties` clears and destroys the
pointer vector, reconstructs it in the same storage to release its capacity,
clears the property map, then sets the iterator to the empty vector's end.
Container storage and string keys are released, but the pointed-to records are
not deleted by these cleanup methods. The original level-buffer lifetime remains
outside this reconstruction.

## Verification

ProDG 3.8.1 with `-O2 -G0 -fno-exceptions -fno-implicit-templates` reproduces every accepted function, diagnostic string and generated constant. No byte patches, inline assembly implementations, discarded functions, clipped sections or fuzzy matches are used. The private comparator and dependencies retain their original symbol binding/file scope. Whole-image verification and the public snapshot checks remain required; runtime behavior has not been emulator-tested.

These declarations and the recipe evidence in [ParticleRecipes.md](ParticleRecipes.md) provide a starting point for applying the [contributed PS2 research](research/README.md). The script/opcode, `.bpd` and music-rule notes record their own GameCube comparisons; they do not add reconstructed source in this batch.

## Matrix reconstruction

`src/flexprop/flexprop.cpp` reconstructs `FlexProp::GetMatrix(CMatrix &) const` at
`0x801266e8`: **240 code bytes**, plus a four-byte float-one constant at
`0x802a6e00`. Codex independently reconstructed the body from GR8E69 using
ProDG 3.8.1 with `-O2 -G0 -fno-exceptions -fno-implicit-templates`. No source from
another game is imported. This is the shared dependency of the now-accepted
[trigger transform queries](TriggerObject.md#transform-queries-and-saveload-events).

The method captures the format pointer, default-constructs four vectors and copies
all twelve transform floats into them **before** changing the destination matrix.
Those groups, at format offsets `+0x0c`, `+0x18`, `+0x24` and `+0x30`, become
right, front, up and position respectively. Each vector's fourth word is 1.0.
It then calls `GetSlot(0)`, followed by `SetRight`, `SetFront`, `SetUp` and `SetPos`
in that order. The setters replace three components per row, so the resulting
homogeneous words remain zero, zero, zero and one. Basis values are copied as-is;
no normalization, orthogonality check or property validation is added.

Local pointer aliases preserve the observed vector-address lifetimes and stores.
Their names and the underlying format member names remain descriptive; the method
adds no new class fields or array stride. Its one four-byte float constant remains
separate from the following string-table allocation diagnostic at `0x802a6e04`. No generated bytes are clipped
or discarded. The complete rebuilt image and all existing fragments are checked;
the host behavior checks are described with the trigger queries, while game
runtime/emulator behavior remains untested.
