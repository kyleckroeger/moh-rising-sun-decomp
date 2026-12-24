# Initialized data in GR8E69

Both US discs share the DVD executable. The [progress command](Progress.md)
counts initialized bytes in its six allocated, non-executable file sections.
At the first standalone data checkpoint the build supplies 263,362 of
368,188 bytes. The remaining 104,826 bytes come from the pinned original.
This measurement excludes BSS, executable sections, debug information,
disc assets and padding between sections.

| Section | Total bytes | Built from source | From original |
| --- | ---: | ---: | ---: |
| `.ctors` | 544 | 544 | 0 |
| `.dtors` | 8 | 8 | 0 |
| `.rodata` | 178,834 | 158,120 | 20,714 |
| `.data` | 181,880 | 98,608 | 83,272 |
| `.sdata` | 3,308 | 2,630 | 678 |
| `.sdata2` | 3,614 | 3,452 | 162 |

Code units already emit 139,515 initialized bytes. Their shared pools
count once. Ten [data sources](../src/data/) supply another 123,847 bytes,
including 66,928 read-only bytes, 56,903 writable bytes and the sixteen
boundary bytes of the constructor and destructor lists. The names of
these groups describe their purpose. The historical file boundaries
and source spelling remain unknown. AI assisted with analysis, source,
compiler checks, tests and documentation.

## Placement and verification

The [manifest](../config/GR8E69/initialized_data.json) groups input sections
by source basename. Each entry gives the destination address and size.
The input section starts with the target section and ends in a unique
assembler label. An optional third field names the original object when
it differs from the assembler label. A null field marks a range without
a sized symbol. The verifier only permits this for the list boundaries
and four-byte-aligned literal runs with no overlapping objects.

The [build checks](../tools/initialized_data.py) use the pinned PowerPC
GNU assembler and linker. Every allocated input and output section must
have one complete object, the expected flags and the declared size.
The standalone labels are global to make each object independently
addressable, including those with local symbols in the original.
The original ELF supplies verification evidence. The linker obtains
addresses from the manifests. Only the script and virtual method slots
accept relocations, each a zero-addend `R_PPC_ADDR32` to a verified
global function. A literal address cannot stand in for a relocation.

Each output must match the original at its declared extent. The image
link rejects overlap and excludes that extent from the original input.
[A relink test](../tests/test_initialized_data.py) overwrites all 123,847
standalone bytes in a temporary copy and requires the resulting DOL
to match the unchanged reference. Snapshot capture rechecks object
and linked hashes, labels, relocations, linked bytes and the individual
blobs used for the image. Public CI checks the inventory and totals.
The code report sent to decomp.dev is unchanged.

## Literal pools and runtime lists

The [literal macros](../src/data/literals.s) define recurring allocation
diagnostics, file and line strings, render parameters, animation names
and related identifiers. A run consists of consecutive, null-terminated
strings with zero fill to the next four-byte boundary. There are 376
independently placed runs totaling 61,292 bytes. Common sequences such as
the three morph names use shared definitions. Identical text still occupies
separate storage at every occurrence. The addresses identify observed
ranges without assigning them to particular compilation units.

The [runtime lists](../src/data/lists.s) start with a signed -1 marker
and end with a null pointer. The 134 intervening constructor pointers
come from the existing initialization units. The destructor list is empty.
[Named constants](../src/data/constants.s) include the 27 hash bucket
counts, camera and loader constants, an identity matrix and the 257-byte
character classification table.

## ProDG virtual tables

The pinned GR8E69 DVD executable contains 407 global `_vt.` objects.
Existing compiled units already supply 214 tables. The remaining 193
occupy 35,496 bytes of writable initialized data. The reconstruction
uses named assembler records for these tables so each method address
comes from a function symbol in the verified build. The macros share
slot order and name the implementing classes where entries differ.
This records dispatch layout without asserting full class definitions
or historical translation unit boundaries.

Each table is an eight-byte-aligned object in its own writable data
section. Its first record holds a signed 16-bit adjustment, a zero
halfword and a zero word. Each method record has a signed adjustment
at +0, a zero halfword at +2 and a function pointer at +4. A final
eight-byte zero record falls within the object's symbol size.
Thirty-three headers and 80 method records have nonzero adjustments.
For example the `11CAnimObject` table for the
`ChoreographerClient` interface adjusts the first eight method
receivers by -56. Several inherited entries require no adjustment,
so the header alone cannot supply every method's delta.

The native object contains 4,051 `R_PPC_ADDR32` relocations with zero
addends to 1,327 distinct verified global functions. All 193 table
extents, labels and contents match after linking with PowerPC GNU
binutils. Each table contributes to initialized data only.

An independent local check linked the same object against the layout
of `MOH3RDC.ELF` for the 160 tables with matching names, sizes and
available method symbols. All 12,048 bytes matched that layout, even
though 621 of the 623 referenced functions moved. Three bot tables are
missing in the companion, the allocator pool uses a different generated
name and 29 scene tables are 16 bytes shorter. This check gives no
coverage credit outside the shared DVD executable.

## Script, input and rendering

The [script registrations](Script.md#scheduled-checks-and-gameplay-messages)
use 583 function names and calculate their uppercase identifiers at
assembly time. The [controller defaults](research/gameplay-linking.md)
cover all 181 records. Independent [checks](../tests/test_script_tables.py)
also relink the callbacks at the companion executable's addresses.

The [EAGL records](../src/data/eagl.s) include the 128-entry graphics
break queue, free lists, profiler regions, material field sizes and
command sequences. The 25 private 116-byte material buffers retain
separate addresses and original object names. The [HUD templates](../src/data/hud.s)
use 24-byte vertices. The hit and compass triangles share a dial center
and the four player keymaps start with the same bindings as the shared map.

[Gameplay defaults](../src/data/gameplay.s) include the 45 lower-triangular
collision rows, 21 aim-response pairs and four [lighting records](LightVolumes.md).
Together with the [network initializer](Network.md), these four files
supply 109 objects. Of these, 107 also match the companion layout.
The companion collision table has 31 rows and its symbols omit
`Aim_Response`.

## MAD video decoder

The five MAD coefficient tables occupy 4,336 initialized bytes.
`madinit` in `maddec.cpp` reads four words per variable-length code.
A six-bit run and signed ten-bit level share the second word. The
decoder uses a two-bit end-of-block code followed by 111 sign-paired
coefficients in the two codebooks. The second codebook omits eight
leading zero bits. The assembler builds both signs from each prefix
and expands the regular bands of increasing levels or runs.

The 64 entries in `quanttbl` are an 8×8 matrix of quantization weights.
`madvlcdecode` uses `zigzag` to scatter coefficients into this grid.
Each diagonal has a fixed row-plus-column sum and the traversal reverses
direction on alternating diagonals. The transform matrix `idctprescale`
matches the rounded product `8192 * g(x) * g(y)`, with `g(0) = 1` and
`g(k) = 1 / (sqrt(2) * cos(k*pi/16))` otherwise. The assembler computes
the product from eight factors with 17 fractional bits. This is one
exact reconstruction of the values. The original generation method is
unknown.

All five tables assembled and linked byte-exactly at the original
addresses in both `MOH3RDVD.ELF` and `MOH3RDC.ELF`. The standalone
object exposes global labels so the linker can place each section.
The four read-only symbols are local in the original, while the writable
`idctprescale` is global.

## Remaining original data

The original imports in `build/reconstruction/context.s` name
`MOH3RDVD.ELF` and give the input file offset and length. These still
include unique literal pools, sound and runtime tables, DSP code stored
in the data section and embedded graphics such as the two 16,464-byte
`failed_shape` objects. Keep original assets and private dumps out of
the repository. These intervals receive no source credit.
