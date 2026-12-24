# EAGL loader reconstruction

The loader fragments reconstruct symbol-pool insertion/removal and lifecycle,
constructor registration, dynamic-loader lifecycle, constructor dispatch, symbol
inspection and lookup iteration. They adapt the public NFS Most Wanted
reconstruction to Rising Sun's older `EAGL` interface. The dynamic loader's
initializer, [resolver](research/loader-resolution.md) and symbol lookup now
match. The project manifest and verified progress snapshot list the accepted ranges.

## Shape registration

The [shape directory routines](../src/eagl_loading/eagl_loader_shapes.cpp) were
reconstructed directly from GR8E69. They read a count at `+8` and relative shape offsets
at `+20 + 8*i`. The rest of the directory remains unknown. `RegisterShapes` uses the
`shape_` prefix with a long name of up to four characters, otherwise it strips trailing
spaces from the four-character directory name. Existing symbols keep their addresses.

`UnRegisterShapes` always uses the directory name and pads trailing nulls or whitespace
with spaces. It removes a key only when the stored address matches the current shape.
The [isolated tests](../tests/test_eagl_models.py) preserve these different name paths
with stubbed name readers and symbol lookups. The two functions share one verified
prefix literal. No complete archive format is assumed.

## Reference and storage evidence

The reference is [dbalatoni13/nfsmw at revision
1f2cdd7996791c81a580b3f7b36b44d4f9f6719c](https://github.com/dbalatoni13/nfsmw/tree/1f2cdd7996791c81a580b3f7b36b44d4f9f6719c/src/Speed/Indep/Src/EAGL4Anim),
specifically the `eagl4supportdlopen`, `eagl4supportsympool` and
`eagl4supportconspool` sources and headers. Attribution and the upstream CC0 text
are preserved in [NOTICE](../src/eagl_loading/NOTICE) and
[LICENSE.nfsmw](../src/eagl_loading/LICENSE.nfsmw). Codex assisted this adaptation.
These are reconstructed game bytes, not restored SDK/library credit. Reference
field names are descriptive, not recovered original member spelling.

Original constructor accesses, deleting destructors and named global extents
independently support the following storage:

| Type | Observed extent and important fields |
| --- | --- |
| `SymbolPool` | 20 bytes; size/length at 0/4, table at 8, unknown word at 12, callback chain at 16 |
| `SymbolEntry` | One address word followed by a variable-length name; allocation is name length plus five bytes |
| `FunctionEntry` | 12 bytes; callback, previous and next pointers |
| Constructor pools | Two 20-byte symbol pools; named globals are 40 bytes |
| `DynamicLoader` | 48 bytes; handle, destructor count/list, runtime destructor list, input data/length/relocations, callback, patch count/capacity/array and resolved flag |
| Runtime destructor entry | 16 bytes; destructor, data, auxiliary argument and next pointer |
| `HashPointer` | 1,072 bytes; list links, string/symbol/section/header references, 256 hash buckets, chain and ownership arrays, loader and callback |

The ELF declarations retain native 32-bit ELF field widths and the independently
accessed 52/40/16-byte header, section and symbol records. The loader's four-byte
boolean storage follows this SN ABI. Original global pools, hash head, callbacks
and unimplemented methods remain external; their bytes earn no source credit.
The earlier texture-loading declarations now use this same shared interface.
`GetAddr`'s return is a boolean in its observed implementation; existing texture
callers ignore it and retain their original generated behavior.

## Preserved behavior and verification

Constructor-pool destruction explicitly destroys both member pools before the
compiler's member cleanup invokes their destructors again. The source preserves
these original calls. Loader destruction passes the patch capacity directly to
the free callback; it does not multiply that argument by pointer size.

`GetSymbol` initializes the returned name/data fields, then clears them again.
The other fields remain uninitialized on early returns. Valid records retain the
0x7f name/type separator and original unsigned internal-reference predicate.
The private `dlsym` diagnoses an out-of-range chain index and continues as the
original does. These are reconstructions, not runtime fixes. The reference's
explicitly described fake `Search` cast was not imported to force a match.

Native ProDG 3.8.1 with `-O2 -G0 -fno-exceptions -fno-implicit-templates`
reproduces the accepted fragments; it does not establish the original release.
Separate fragments preserve the observed inlining while sharing one storage
model. The local `dlsym` and private `hashhead` dependency are bound to the
original `dlopen.cpp` file record. All generated strings, code, symbols and
section boundaries are checked, with complete-image verification required before
publication. No instruction substitutions or clipped constant pools are used.
The game's loading and destructor path has not been exercised in Dolphin.

## Toilet

`Toilet` is the game's file loader, with one global instance, `g_toilet`.
The file record at symbol index 2188 names `toilet.cpp`. It owns the load
callbacks, filename pointers, lock override, prime list and startup functions.
The class, functions and global are named by symbols. The fields in
[`Toilet.h`](../include/game/Toilet.h) are inferred from use. Codex assisted
the loader and allocator work from the pinned GameCube executable.

The initializer registers a 408-byte loader in BSS. Its constructor zeros
the two file tables, the four archive words at +0x184 and six filename pointers.
The three stores at +0x138 through +0x140 address the global even though
the constructor has a receiver. The archive uses placement construction to
preserve the observed startup without an extra global destructor.
`TLT_UnLoadLevelRelocationFile` explicitly releases the archive.
The 20 callback pointers in `g_ToiletLoadStates` and the constructor entry are
verified separately from the executable code. They earn no progress credit.

The language setup builds six paths in order, covering prompt offsets,
strings and aliases followed by the equivalent level files. It preserves a
cached entry when its path is unchanged. A changed path releases the loaded
buffer and the old name separately. System loading mounts the global and
mission archives when their handles are zero. It skips entries with no
name, a populated data pointer or the case-insensitive name `none`.
`TLT_LoadFileNormal` warns when locked unless the override is set. It still
loads the portion after the first colon and ORs 0x400 into the file flags.

`TLT_CloseFile` returns without freeing when the pointer lies inside the level big file or either
of the two other big-file buffers at `+0x120` and `+0x128`, and otherwise passes it to `DWI_free`.
A level-contents entry is 12 bytes: a type, an unknown word and a table of value records at `+8`.
`TLT_FindNextResourceByType` walks these entries from the one after its argument, or from the
start for null. `GetCompartmentNameFromIndex` looks the index up in resource type 0, comparing the
value of table record 1, and formats record 0's value with `"|%s"`. Each compartment has three
consecutive indices: index * 3 is its collision file, + 1 its visual file and + 2 its relocation
file. A missing compartment big file or entry makes the size queries return -1.
`TLT_Async_Load` runs one of 20 state functions from `g_ToiletLoadStates` and adds its result to
the state. Its progress denominator is 21 for missions 2 through 4 and 22 for the others.

The load states read the relocation file, the level big file, the pause big file, the animation
bank and the optional MVD file through the asynchronous file calls. The animation bank and MVD are
copied up to `VMStartLoc`; the bank then advances it by the size rounded past the next 32-byte
boundary. `+0x194` indexes the sound banks while they load and also feeds the progress percentage.
`TLT_Sound_GetCurrentAbk` returns null past the second bank. `TLT_Load_InitContent` checks version 2
and checksum 0xa5658, then rebases the entries and name tables of resource types 0 and 4; the types'
meanings are inferred. `TLT_InitCompartment` and `TLT_Load_StartAnimation`
emit the same 20-byte literal pool as `toilet_load_level`. All three outputs
are checked at the same address. `TLT_Load_StartPause` chooses the
shell, multiplayer pause or normal pause file in that order. Its four-byte
format pool at `0x802b7bac` is shared with `TLT_LoadFileNormal`. Separating
the preceding lock diagnostic into its own read-only section allows both
units to check the entire shared pool with one owner.
The extension search walks the level big file with `BIG_locateentry` and
compares each entry name's tail case-insensitively.

`CRtcFile::GetRelocationTable` uses the [existing STLport lower bound](GameContainers.md)
over 12-byte records after the 24-byte archive header. The first word is a
signed search key. The second is the pointer rebased by `Dearchive`. The
third word is copied but its meaning is unknown. If the archive is absent
the method returns before clearing the output. The wrapper supplies the key
and returns the pointer without checking the success flag.

### File repository comparisons

The tables at +0x16c and +0x178 each contain a base pointer, capacity and
used count. Insertion stores the file address as both key and value.
Collisions advance by one eight-byte entry and wrap at the end. The two
insertions, both file lookups and `TLT_Load_InitRepository` link exactly.
`TLT_FindNextResourceByTypeAndVal` also matches all 104 bytes.
It ignores its fourth argument and always starts with a null previous
entry. The loop stops at a matching field value or the end of the list.

The initializer picks a prime at least one larger than the archive
entry count, capped at the final list element. It sets empty keys to -1 and
both outer sentinels to -2.

[`test_loader_runtime.py`](../tests/test_loader_runtime.py) compares isolated
PowerPC runs for both tables, capacity boundaries, relocation keys, resource
values, language changes, file loading and small-object pools. External
file operations and allocation calls are stubbed. Disc I/O and the full
game have not been exercised.

## Small-object pools and the DWI allocator

The original `sys_memory.cpp` puts pools of fixed-size elements in front of the general allocator:
`g_smallPool` has `g_numSmallPools` 24-byte records, each with its memory, a word per 32 elements of
free bits, its element count, the free-word count, a used count and the element size in words.
`DWI_alloc` tries the pools for sizes up to `g_maxSmallSize` before `MEM_allocalign` with 64-byte
alignment and fills the result with zero. Sizes above 256 add flag 0x100 unless the caller's flag
0x80 is set; that bit is removed before the call. `DWI_realloc` copies the smaller of the two sizes.
The member names and flag meanings are inferred. `allocSmall` checks the
maximum size, scans eligible pools and clears the lowest free bit in the
first available word. If a pool is full the search continues with the next
eligible pool. `freeSmall` uses the half-open memory range, converts the pointer to
an element index, restores its bit and decrements the used count.

`BitBuffer` is a 2048-byte store written least significant bit first. The reader and writer are
file statics; `Load` sign-extends results of 2 to 31 bits.

## Background thread

`Thread`, from the allocation labels' `thread.cpp`, runs jobs on one worker. `Init` allocates the job
records and a stack filled with 0xbad4c0de, queues every record as free and starts the worker at
priority -3. The worker pops a pending job, runs its priority, then its `begin`, `run` and `end`
callbacks in that order, restores the priority and returns the record to the free queue. A mutex
at the object's start guards both queues. The queues are `_STL::queue<ThreadJob *>`; that header is
not in this tree, so the fragment declares the adapter. Verified: the code. Inferred: member names.

## Lua state scripts

The original `mohlua.cpp` opens one Lua state and registers nine functions the state scripts call:
`SetStateChoice` and queries on the current object. `LUAEvaluateState` sets that object, clears the
choice, runs a buffer and returns the choice. `GetStateVariable` calls `GetValue` through the
object's table at `+0x38`. `BeginHurtling` reports `StartScriptDeath`'s argument message, as in the
image. Verified: the code. Inferred: the script data's member names at `+0x8c` to `+0x9c`, and the
meanings of the event numbers `StartScriptDeath` sends.

## Locale files

The original `locale.cpp` reads little-endian string files: a table of per-language offsets at
`+0x10`, each language holding offsets to its strings at `+0x10` with a count at `+0xc`. With bit 0 of
the flags at `+8`, `LOCALE_getstr` first turns the id into an index through a sorted id table found at
the offset at `+4`. `LOCALE_create` byte-swaps each string's 16-bit characters when asked. Verified:
the code. Inferred: all member names.

## Disc drive checks

`drivecheck.cpp` maps `DVDGetDriveStatus` to a state, 0 for no message and 1 for busy, and shows the
message for any higher state from a table per language, with English as the fallback. Disk number 1
in `CheckDiscDriveStatus` and 0 in `CheckDiscChangeStatus` distinguish the two door states; a busy
drive keeps the last of those states. Status -1 spins forever. Verified: the code. Inferred: the
state names.

`DVDSafeRead` waits for a clean drive, reads asynchronously at priority 2, and cancels and repeats the read if the
drive reported an error during it. The error messages are drawn with the ROM font through `InitRomFont`, `DrawFontChar`,
`RFPuts`, `GetRFTextWidth` and `DrawMessage`, the SDK's `DEMOPuts` code with the z coordinate dropped. `LoadSheet` now matches, including the cached sheet check and the separately
placed scale literal. `SwapDiscs` chooses the other disc number and selects
GR8F, GR8D, GR8P or the default GR8E from the SKU. It polls reset requests
while retrying the asynchronous change. Mode 1 also accepts cancellation
from any error-free controller with button mask `0x200`.

## File device reads

`filedev.cpp` reads a disc file through a bounce buffer on its read thread. The request record holds the destination
and file positions with their 32-byte aligned bounds, and a state: 1 for a short read, 2 for a misaligned head, 3 for a
run read in place, 4 for a chunk of at most 16 KB, 5 for finished. Verified: `QEndOp` and `AyncDVDRead`. Inferred: the
record's member names and the state meanings. Not reconstructed yet: `StartNonAlignedAyncRead`, `AyncDVDCallback`,
`ReadFileThreadFunc`, `readfile`, `initfiledev`.

## Movie subtitles

`RCMP::AV_SUBTITLE_ARRAY` holds the parsed subtitles, 52 bytes each, and `RCMP::VD_SUBTITLE` draws them with one `TAR` per
shape in the subtitle shape file. The display's loops are unreduced, so its fragments build with `-fno-strength-reduce`;
that describes the code, not necessarily the original setting. The array's construction, destruction, lookup and
frame search match, as do the default subtitle settings, setters, display initialization, TAR management and
accessors. The [shared declarations](../include/game/RcmpSubtitle.h) use inferred member names.
The five script helpers match. The parser entry point is a comparison.
[Movie playback and subtitle drawing](research/movie-playback.md) now match,
including the subtitle lookup, private viewport and player callback loop.

### RCMP playback and subtitle parsing

This AI-assisted reconstruction uses the [RCMP profile](#rcmp-flags). The
[parser](../src/ea/subtitle_parser.cpp) reads a writable tab-separated
buffer. It recognizes 13 column names by a case-sensitive search and compares
alignment values without regard to case. The search can cross a newline,
so a preamble can be treated as the header. The newline count controls the
array allocation. Each newline copies the current entry to the next slot,
clamped to the last slot. Empty or unrecognized values can inherit settings
from the previous row. `ReadNumber` reduces the remaining byte count after
`strtol` without advancing the caller's pointer. It compares the delimiter
index against that reduced count before putting the delimiter back.

`AV_SUBTITLE_ARRAY::Init` matches all 2,528 bytes. With the five helpers,
the verified unit contains 3,616 bytes of code and 224 bytes of read-only
data. Declaring the row counters before the column indices and advancing
the input separately on the newline and ordinary character paths restores
the register allocation and loop comparison order. The field names are
inferred from setters, accesses and the command table.

[Player initialization](../src/ea/avplayer_init.cpp) selects a separate
audio stream or a tap on the video stream. It can queue files, queue memory
or defer queuing until the asynchronous reads finish. The
[first-frame path](../src/ea/avplayer_first_frame.cpp) finishes those reads,
sets up the decoder, fetches frame zero and initializes the audio clock.
[Frame retrieval](../src/ea/avplayer_get_frame.cpp) stores the float time and
requests the truncated unsigned frame index. The [system constructor](../src/ea/rcmpbase_system.cpp)
leaves the third word untouched. [Codec selection](../src/ea/rcmpbase_choose.cpp)
sets both pointers before calling the codec initialization slot.

[Chunk retrieval](../src/ea/avplayer_get_chunk.cpp) is a comparison sharing
the empty allocation label at `0x802b8520` with the first-frame unit. The
tag is big-endian and the size is little-endian. Rejected chunks return
to the stream. The original writes a terminated tag to the stack on rejection.
No consumer is established. The only observed nonzero kind is 2, although
the code also has a path that skips an eight-byte header. The compiler
places some allocation address calculations inside the loop and saves fewer
registers, leaving 117 differing bytes in 436 (94.853210% objdiff).

[PowerPC fixtures](../tests/test_rcmp_playback.py) compare the original and
compiled code with controlled services, including disabled audio, both
stream layouts, all three load modes, failed codec selection, subtitle
inheritance and delimiter restoration. Live decoding and audio timing
remain untested.

### Subtitle text and wrapping

This AI-assisted pass adds **19 matching functions and 6,408 executable bytes**.
It builds on the font code already in this project, which used Frontline as
a semantic reference. The GameCube symbols, instructions, pools and branch
targets were checked against GR8E69.

| Fragment | Entry | Functions added | Matching code bytes |
| --- | --- | ---: | ---: |
| [Font drawing and measurement](../src/ea/font_text.cpp) | `0x80293ebc` | 4 | 4,208 |
| [Install driver extensions](../src/ea/fontdriver.cpp) | `0x802062f4` | 1 | 48 |
| [Width tests, lengths and wrappers](../src/ea/wordwrap.cpp) | `0x801b4960` | 6 | 280 |
| [Wrapping templates](../src/ea/wordwrap_text.cpp) | `0x80291ca0` | 6 | 1,656 |
| [Frame search](../src/ea/subtitle_find.cpp) | `0x801b1350` | 1 | 148 |
| [Coordinate helper](../src/ea/subtitle_coord.cpp) | `0x801b341c` | 1 | 68 |

The old `fontdraw.cpp` fragment emitted the four entry points and `FONT_switchcase`.
The drawing and measurement templates now have explicit instantiations for both
unsigned character widths. The entry points forward to void templates and
the known callers consume no return value. Their return declarations are
inferred. The unchanged entry-point bytes receive no additional credit.

The [font view](../include/game/Font.h) combines the glyph count at +10,
flags at +12, line height bytes at +18 and +19, and table offset at +20
with the existing scale, color and depth fields. Flag `0x40000` selects
16-byte glyphs with a signed halfword advance at +14. Otherwise the stride
is 12 and the advance is a signed byte at +8. Both text widths use the
same two layouts. Slot lookup uses the original signed comparison against
`code - 32` and then falls back to binary search. A missing newline resets
horizontal position and kerning. Other misses try the opposite case and
then character 127. The selected code carries into the next kerning call.
The bounding box retains the target's unordered floating-point branches.

The [driver views](../include/game/FontDriver.h) describe 20 bytes of callbacks
and 28 bytes of extension storage. Installation copies the size supplied in
the first word. The batched path sends up to 128 entries at a time and the
user callback receives a first-batch flag. The font units use the existing
`-G8 -fno-strength-reduce` profile. The complete 64-byte pool at `0x802bf2a8`
matches, as do calls to the file-local case helper.

Both RCMP wrappers require the width limit to be **strictly greater** than
the measured width. A fitting string is borrowed unchanged. Otherwise the
routine works on a stack copy, records space positions and replaces selected
spaces with newlines. It inserts a line break inside a word when needed and
advances the remaining space pointers after moving the suffix. The final copy
uses the RCMP allocation callback. Its 24-byte label pool at `0x802b865c`
matches. These fragments share the RCMP `-G0 -fno-strength-reduce` profile.
The two length helpers preserve their local binding in `wordwrap.cpp`.

`FindSubtitle` returns null for an empty array. Otherwise it finds the first
frame greater than or equal to the query, then takes the preceding index,
clamped to the available entries. A query at the exact start of the second
subtitle therefore still selects the first. `Coord` returns four floats.
The choice of `COORD4` follows the return storage and does not establish a
historical type name.

[CreateWrappedStrings](../src/ea/subtitle_wrap.cpp) now matches all 496
code bytes at `0x801b36a4` and the 16-byte constant pool at `0x802b85d8`.
The shape index selects a texture. The code converts the unsigned subtitle
width before the shape test. A pair of hotspots replaces that width with
the signed difference between their horizontal coordinates.

The inferred rectangle helper follows the field order used by
[Draw](../src/ea/subtitle_draw.cpp). Converting signed positions before
unsigned dimensions preserves the order of the two conversion constants.
The compiler drops the unused coordinates and height from the wrapping
path. The helper's historical name and interface are unknown.

A valid locale index selects the narrow or wide wrapper according to the
display mode. The record keeps the texture at +40, borrowed text at +44
and only an owned result at +48.

[Isolated PowerPC tests](../tests/test_font_and_conversions.py) cover
glyph fallback, newline spacing, 128+1 batching, frame boundaries, both
text widths, wrapping and ownership. They check negative hotspot widths,
the unsigned fallback width, missing shapes and an out-of-range texture
index. The tests use stubbed locale, shape and text services and do not
exercise the in-game renderer.

## MAD movie codec

`rcmp_mad_codec.cpp` is whole: one unit, in the original's order, with the codec's table. It hands out frames from a free
list to a used list, through a link inside each frame; `DecodeChunk` reads a chunk's header on the first chunk, makes the
decoder's frames and then decodes each 16x16 macroblock against the held frame. `rcmp_mad_codec_chunk_types.cpp` holds the
three chunk tags and the test for them. Both files' `.rodata` start with the empty allocation label of the codec's
`operator new`. Verified: all of both files' code. Inferred: member, local and helper names, and what the chunk tags mean.
`CODEC` is declared with plain virtuals so that its table stays outside these units; the original's slots are pure.

## MAD macroblock decoder

`maddec.cpp` builds its code tables on first use and decodes a macroblock at a time: six blocks (four luma and two chroma)
each come from the previous frame (`mode` set), a DC value, or the inverse transform. `maddeca.cpp` reads one block's
coefficients through the run-length tables, and `madidct.cpp` holds the transform, with `fixedmult` the 16.16 multiply. These
units use small data for the bit reader's three words, so they build with `-G8 -fno-strength-reduce`; their loops are
unreduced. Verified: all of `maddec.cpp` and `maddeca.cpp`, `idctcompute` and `fixedmult`. Inferred: parameter, local and
helper names, and the mode bit meanings. The [MAD tables](InitializedData.md#mad-video-decoder)
now link as standalone data. The verified driver defines the 64-word
input and 64-word local workspace at `0x80448eac` and `0x80448fac`.

The [MAD transform](../src/ea/madidct.cpp) links `IdctColumn` (416 bytes),
`IdctRow` (308 bytes) and the existing `idctcompute` driver (356 bytes)
as one 1,080-byte unit beginning at `0x802746c4`. The next file marker
is `fixdmult.cpp` at `0x80274afc`. Its multiply remains separate.
The column shortcut copies the DC term when the other seven inputs are zero.
The shared butterfly computes the sum of inputs 1 and 7 before their
difference. Reusing the odd accumulators and then the two spent sums for
the even differences reproduces both instruction schedules.

[Isolated tests](../tests/test_runtime_completion.py) check each step on
zero, DC-only, basis and mixed-sign vectors. Full 8×8 blocks exercise
both stages through the driver with row strides of 8 and 13. The tests
compare input, workspace, output and untouched gaps against the original.
They use the original multiply. Overflow behavior and movie playback
remain untested.

## RCMP flags

`-fno-strength-reduce` holds for the RCMP library's code: `GetFrame` and `DecodeChunk` here and the subtitle display show
unreduced loops, and every other RCMP unit (`audioplayer`, the `AV_PLAYER` fragments, `DECODER`, `GCHW_VD`, `rcmp2real`)
compiles identically with or without it, so they all pass it. `rcmpplayer.cpp` is the game's `CMoviePlayer`, not part of the
library, and keeps the game's flags. The flag describes the code,
not necessarily the original setting.

## MohLoader

`MohLoader` and `MohLoaderGc` hold the console-side start-up state. `g_pPersistent` points to a
block that survives a module reload: game data magic `0xc0de0101` at `+0`, returning magic
`0xc0de0bac` at `+4`, a reset button flag at `+8` and the game settings at `+0xc`. Without the
returning magic, `InstanceGc` clears the game data magic and reset flag first. The constructor
clears the game settings unless the game data magic is valid.

`LoadModule(const void *, unsigned long)` copies a loaded module's sections from its section table,
zeroes each section first, flushes instruction and data caches, and jumps to the entry point at
`+0x18`.

Not reconstructed: `CheckForControllerReset` (function-local statics), the path `LoadModule`, and
the two compiler-placed destructors, which are declared but emitted far from these units.

`LevelExistsOnCurrentDisc` (`drivecheck.cpp`) asks DVD for `data/%d/%d_%d/comp.viv`, and
`GetLoadscreenId` (`LoadImage.cpp`) picks a load screen from its flags. From `Moh3.cpp`,
`RestoreCheats` reapplies the option cheats when game data is valid and the profile byte at
`+0x31664` is 1, and `OnePassScanTask::Execute` records that the scan ran. `ShutdownCORE`, `InitCORE` and `RestartGame` are private to the file and
need `main` in the same unit, because an unreferenced private function is not emitted.

## CMemoryCard

`CMemoryCard` (a `EALA::Resource`, with the table pointer at `+4`) loads two localization files at
construction and creates locale data from each. The small reconstructed accessors read file globals.
The destructor, `Display` and the rest of the class remain original.

## Dynamic loader initialization and lookup

[Initialize](../src/eagl_loading/DynamicLoaderInitialize.cpp) matches all
2,752 code bytes under the existing `eagl_loading_dynamic_loader_symbol.json`
ProDG profile. The reconstruction retains the NFS attribution and ELF
declarations described above.

`GetAddr` distinguishes the name and optional `0x7f`-prefixed type, returns either
an absolute symbol or section-relative address, and falls back to the user callback.
A failed callback can still set the output pointer. All 476 bytes match
with the ELF hash inlined beside the four-byte bucket lookup. The original
out-of-range-index diagnostic continues through the chain.

`Initialize` swaps the ELF header, section and symbol fields in place, resolves
section offsets through `ELFAddr`, rewrites `__type:::name` strings into
`name\0\x7ftype`, builds the hash chains and original-section flags, and inserts
the handle into the global doubly-linked list. Unsupported section diagnostics
continue as in the target; this is not a general-purpose validated ELF parser.
Both contiguous and separate relocation storage are exercised. `_4EAGL.hashhead`
retains its original private `dlopen.cpp` file scope.

Both passes walk the section headers by index. The second pass saves the
section index for the lookup and diagnostic and restores the counter before
the loop increments it. Restoring it is redundant in C++. Without that
assignment, the compiler advances the section earlier and changes the
generated loop. The temporary and the precise loop spelling are inferred.

Both complete pools match, 80 bytes at `0x802be900` and 456 bytes at
`0x802be738`. [The PowerPC tests](../tests/test_shortlist_partials.py)
compare the loader on 14 additional-section types with contiguous and split
storage, including the two hash diagnostics and four special section IDs.
[The batch verification notes](research/shortlist-partials.md) record the original checks.

## Symbol lookup and model loading

`SymbolPool::Search` now matches all 280 bytes at `0x801eb418` under the same
ProDG profile. The probe tracks a byte offset alongside its slot index and
resets both at the table boundary. Each candidate re-reads the slot after
`strcmp`, and a miss preserves the original `count > mTableLength` stopping
condition. The table length must be nonzero when storage is present.
The exact unit emits no allocated data. Its original/native checks now
exercise the linked source build.

See [memory loading and relocation](research/loader-resolution.md) and
[level and model setup](research/level-setup.md) for the callers that use
these tables during level initialization.

## Serializable partition nodes

The AI-assisted reconstruction at `0x8027b794..0x8027c25c` covers 12 functions.
The class-name literals, size methods and three registration tables identify
`PartitionNode` (72 bytes), `BranchNode` and `LeafNode` (80 bytes each).
The shared `RegisterSerializable` template also restores character operations.
Each placement construction preserves existing fields and installs the
appropriate class table.

All three stream 17 four-byte fields in order. Their individual meanings
remain unknown. The branch follows with two serializable references. The
leaf streams a pointer to a counted table of group pointers, then a final
word. Each group has a signed count and five words per record. Each pointer
callback can skip its block. The code reloads the slot after stream callbacks
and passes the current pointer to `finish`. Both levels use four-byte
alignment. Table and group names describe the observed access pattern.

PowerPC fixtures compare field order, skipped and nested blocks, both
branch references, object sizes, names and restoration against GR8E69.
The external stream and reference operations are stubs.
