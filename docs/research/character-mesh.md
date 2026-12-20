# Character meshes

AI-assisted reconstruction of the eight GR8E69 `Mesh.cpp` methods from
`0x80081568` through `0x80082008` (exclusive). The matching group covers
2,720 bytes. The private field names and the division into source fragments
are descriptive. All fragments use the character task profile.

The factory requests 52 bytes. The constructor retains the loader at +8
and registers its dynamic loader for release with the animation object
factory. The first symbol of type `Model` supplies the model at +12.
The model's word at +0xa0 points to the group names. Group index *i*
uses visibility record *i + 1* in the table at +0xc4.

The constructor creates two STLport maps. Existing tree operations in
[the container reconstruction](../GameContainers.md) provide independent
evidence for the two key and value pairs.

- The map at +16 associates a shape address with a 20-byte texture list.
  Binding reads each eight-byte directory entry, builds a terminated
  four-character name and looks it up on the model. The iterator constructor
  at `0x8027b3f8` stores five words. The stride and mask labels are inferred.
- The map at +32 uses the same case-insensitive name comparison as the
  corresponding tree in the container reconstruction. Each 12-byte value
  holds a group pointer, a draw pass selector and a hidden flag.

Names prefixed by an asterisk lose that prefix and join the second pass.
The first such name clears the mesh flag at +48 which normally suppresses
the second draw command. This agrees with `CAnimObject::Draw`. Hidden groups
stay disabled in either pass. The texture loop swaps a shape only when the
current one differs. The matrix argument is taken from the draw context
at +0xc0.

The PowerPC checks in `tests/test_character_mesh.py` run original and compiled
code for loader registration, name lookup, draw routing and visibility.
The tests use stubs for heap, loader and rendering services.
