# Static mesh initialization

The AI-assisted [reconstruction](../../src/staticmesh/mesh_init.cpp) follows the original GR8E69 `Init__11CStaticMesh` at `0x8019d3d8`. It reuses the project's stream, EALA resource, EAGL model and [STLport](../STLport.md) interfaces. The field names and local views describe accesses in this function. They do not establish a complete file format.

The comparison builds 5,280 bytes against 5,264 original bytes with the shared ProDG 3.8.1 profile from `ai_AnimationBank.json`. Native objdiff is 95.13%. The 68 bytes of allocation and material-name literals at `0x802b5d5c` match. Stack layout, register allocation, size rounding, per-part mode stores and the modifiable-variable test still differ. This function remains comparison-only.

## Stream and binding evidence

- The stream starts an 80-byte header plus 80 bytes per node using the count at `+0x30`. It reads the shape directory and two model buffers with lengths rounded up to 128 bytes. Each pointer callback can skip its block. Model sizes passed to the loader retain the original unrounded values.
- A material table at `+0x40` contains a count followed by pointers. Each nested start specifies 68 bytes, but its loop transfers ten words followed by seven words per entry. The node loop transfers only the first 18 words of each 20-word record. The final pass calls `CMatrix::Orthonormalize` on each node.
- The local map at `0x803e8a20` is keyed by the mesh pointer. Its insertion symbol identifies a vector of `AnimShape` objects. The loop advances by 60 bytes per shape. It uses `SHAPE_SYMBOLPREFIX` at `0x802c5d20`, a file-local symbol with namesakes elsewhere. The original expects a valid shape vector before inspecting its size, including when the name block is absent.
- Each populated model buffer uses its own relocation key, retains the returned loader, searches for a model symbol and releases the dynamic loader. An empty part clears its model pointer. Each animated shape registers the matching texture references from both parts.
- Material bindings use the model group name and material index. The vector receives a null pointer if the variable is absent or cannot be modified.

[PowerPC checks](../../tests/test_static_mesh_init.py) compare call traces, stored pointers and selected object bytes against the original. They cover skipped blocks, two nodes, rounded buffer sizes, an existing map entry, texture registration, loader ownership and writable, read-only and missing variables. The fixtures use already resolved pointers and stub the stream, allocations, loader and rendering services. They do not exercise first insertion into the shape map or file loading in game.

## Shape map and texture registration

The AI-assisted follow-up matches `InitAnimatedTexturesOnly`, registration
and unregistration at `0x8019e868..0x8019eb0b` plus `InitClass` at
`0x8019ef90`. The map at `0x803e8a20` associates a mesh pointer with a
vector of animated shapes. A missed lookup leaves the old pointer intact.
Both class setup and unregistration clear the map. The paired file scans
use the same extension search and four-character name after the six-byte
symbol prefix. The loader registers missing entries and unregisters present
ones. The shared 36-byte string pool starts at `0x802b5da0`. Registration
is covered by `tests/test_level_setup.py`.
