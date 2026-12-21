# EA shape chunks and allocation

GR8E69 uses a linked sequence of image, palette and metadata chunks. The
AI-assisted C++ in `src/ea` and [header view](../../include/game/EAShape.h)
were reconstructed from the original instructions, symbol table, call sites
and data references. No external library sources were imported. The
descriptive field names cover only the observed operations.

| Range, end exclusive | Functions | Code bytes | Status |
| --- | ---: | ---: | --- |
| `802064fc–80206744` | 4 | 584 | Linked |
| `80206744–802069a8` | 1 | 612 | Comparison |
| `802069a8–8020701c` | 15 | 1,652 | Linked |

The linked units reconstruct 2,236 code bytes using existing ProDG 3.8.1
profiles. The `creates.cpp` fragments use the profile with strength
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

The guarded `SHAPE_createat` body compares at its original size. One
instruction differs by one byte. The compiler adds the initial image
length to `r31` while the original uses the same pointer saved to `r29`.
Both versions then advance `r31` to build subsequent chunks. The original
implementation remains in the linked build. The manifest resolves both
file-local helpers to their exact addresses in `ea_creates`.

[Isolated PowerPC tests](../../tests/test_ea_shape.py) cover image sizes,
tile rounding, palette traversal, and construction of a four-chunk buffer
with a sentinel after the expected extent. They use a synthetic allocation
and stub the memory fill in the constructor test.

## Packed image length

The [guarded RefPack helper](../../src/ea/refsize.cpp) follows the
`sizerefpack` symbol at `0x8020caf4`, the `refsize.cpp` record at index
2892 and the existing `SHAPE_size` call. Its profile comes from the
adjacent `ea_filedev` unit. Both bodies occupy 204 bytes. The final
subtraction and store at offsets `0xbc` and `0xc0` use r9 where GR8E69
uses r0. This changes four bytes across two instructions and measures
99.80% in objdiff. The comparison contributes no matching code bytes.

The low bit of the first header byte controls the optional three-byte packed length.
The helper returns the next three bytes as a big-endian decoded length.
When a packed length is requested, it walks the commands to the terminating
literal run and returns the consumed byte count through the second argument.
The original assumes a complete stream. The PowerPC fixtures cover a null
input, both header forms, all three copy widths, a literal run, the final
tail and a null output pointer.
