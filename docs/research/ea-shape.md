# EA shape chunks and allocation

GR8E69 uses a linked sequence of image, palette and metadata chunks. The
AI-assisted C++ in `src/ea` and [header view](../../include/game/EAShape.h)
were reconstructed from the original instructions, symbol table, call sites
and data references. No external library sources were imported. The
descriptive field names cover only the observed operations.

| Range, end exclusive | Functions | Code bytes | Status |
| --- | ---: | ---: | --- |
| `802064fc–802069a8` | 5 | 1,196 | Linked |
| `802069a8–8020701c` | 15 | 1,652 | Linked |

The linked units reconstruct 2,848 code bytes using existing ProDG 3.8.1
profiles. The `creates.cpp` unit uses the profile with strength
reduction disabled. `SHAPE_name` is grouped with `shpsubs.cpp` based on its
position between the size and type helpers. This part of the original
source boundary remains inferred.

The high byte of a chunk's first word gives its type. The signed low
24 bits give a relative offset to the next chunk, with zero marking the
end. Image headers hold dimensions and flags, including a four-bit
mipmap count. Allocation rounds the start of each additional image
level to a 32-byte boundary. The swizzled size helpers count whole tiles.
Indexed images can carry a palette, followed by optional chunks with
types 111 and 105. Other helpers recognize hotspots and long names.

[`SHAPE_createat`](../../src/ea/creates.cpp) keeps a reference to the
first image header and uses a separate pointer for the current chunk.
This reproduces the original use of the saved image address in `r29`
when computing the end of the pixel data in `r31`. The reference is an
inferred source choice. All five functions in the unit now match together,
including the private size and palette helpers.

[Isolated PowerPC tests](../../tests/test_ea_shape.py) cover image sizes,
tile rounding, palette traversal, the default 32-bit image, 15-bit palette
storage and construction of a four-chunk buffer. They use synthetic
allocations with sentinels and stub the memory fill operation.

## Packed image length

The [linked RefPack helper](../../src/ea/refsize.cpp) follows the
`sizerefpack` symbol at `0x8020caf4`, the `refsize.cpp` record at index
2892 and the existing `SHAPE_size` call. Its profile comes from the
adjacent `ea_filedev` unit. The same variable holds the trailing
literal count and then the number of bytes consumed. That choice reproduces
the subtraction and store through `r0`. All 204 bytes match, bringing the
total for these shape and RefPack routines to 3,052 linked code bytes.

The low bit of the first header byte controls the optional three-byte packed length.
The helper returns the next three bytes as a big-endian decoded length.
When a packed length is requested, it walks the commands to the terminating
literal run and returns the consumed byte count through the second argument.
The original assumes a complete stream. The PowerPC fixtures cover a null
input, both header forms, all three copy widths, a literal run, the final
tail and a null output pointer.
