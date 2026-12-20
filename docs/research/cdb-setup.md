# Collision database setup

The AI-assisted GR8E69 reconstruction of [`CCDBObject::Init`](../../src/geometry/cdbobject_init.cpp)
uses the same [Frontline reference and attribution](frontline-gameplay.md) as
the earlier comparison. It now reproduces all 796 bytes at `0x80073064` and
both single-precision constants at `0x8029ae4c` under the existing
`cdbobject_head` profile. The constants earn no code credit.

The database at object offset 4 supplies the relocation base. The five
pointer fields at database offsets 36 through 52 are rebased first.
Triangle groups advance by 20 bytes plus four per triangle pointer. Leaves
advance by 68 bytes plus four per group pointer. Each branch occupies 28
bytes and its two children can name either kind of node. The existing
`offsetPtr` helpers preserve null pointers.

The box at database offset 56 contains three full lengths, three vectors
and a center. Writing each factor of one half directly in the projection
expressions let ProDG schedule the absolute values and half lengths in the
original order. The compiler reuses the three scaled dimensions and emits
a multiply followed by two single-precision fused multiply-adds for each
axis. With no leaves, or with a null database, only the first three
components of each extent are cleared.

[Isolated PowerPC tests](../../tests/test_cdb_setup.py) exercise both empty
paths, differently sized groups and leaves, nested branches, shared vertices,
null pointers and signed projection rows. A halfway rounding case distinguishes
the fused projection from separate single-precision multiply and add operations.
The test compares object and database bytes with GR8E69. It does not load a
level or validate malformed data.
