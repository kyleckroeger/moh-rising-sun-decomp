# Base destructors and callback lifetimes

AI-assisted GR8E69 reconstruction. The 10 destructors below contribute
524 verified code bytes. The seven newly owned tables contribute 360
data bytes. The class names and function boundaries come from the ELF.
The header divisions isolate compiler output and do not identify the
original filenames.

| Destructor | Entry | Table installed before deletion | Offset |
| --- | --- | --- | ---: |
| FEObjectCallback | `0x80277ee4` | FEObjectCallback | 0 |
| CMemoryCard::ScanTask | `0x80278e04` | ScanTask | 0 |
| MohLoader | `0x80278e38` | MohLoader | 96 |
| MohLoaderGc | `0x80278e6c` | MohLoader | 96 |
| Serialize::Any | `0x8027b3c4` | Any | 0 |
| IGameObject | `0x8028178c` | IGameObject | 4 |
| CPlayerObject::CCameraShake | `0x8028356c` | CCameraShake | 32 |
| CUIObject | `0x8028c940` | CUIObject | 0 |
| HandlerProfileSelect | `0x8028df54` | HandlerProfileSelect and ScanTask | 76 and 80 |
| Serialize::In | `0x80291af0` | Any | 0 |

The scan task, callback, loader base, stream classes, IGameObject and
CUIObject emit their complete tables under the existing ProDG profile.
Their entries identify pure virtual slots in ScanTask and CUIObject and
the recycle slot in IGameObject. Serialize::In uses the compiler's weak
destructor. Its six methods agree with the input stream implementation.
The separately emitted FEObjectCallback constructor is discarded and earns
no credit. The loader implementation already owns the derived loader table.
Camera shake and profile selection still refer to external tables.

[Isolated PowerPC tests](../../tests/test_base_destructors.py) check the
table at deletion and all four low-bit combinations of the mode.
HandlerProfileSelect delegates to the PackageHandler destructor after
restoring both tables. The test records its arguments at that boundary.

## Empty callbacks

The local archive deallocator at `0x800c3d30` in `world_object.cpp` returns
immediately. The streaming code passes it with a borrowed buffer.
`ShrinkAreaMesh` at `0x8009fc84` reserves and releases a 224-byte frame.
The complete 12-byte function matches. Its only store saves the incoming
stack pointer at the bottom of the frame. The [storage model](../Build.md#stack-frames-with-unknown-locals)
preserves this write without assigning a purpose to the other bytes.
The [test](../../tests/test_base_destructors.py) checks the backchain and
restored stack pointer, and verifies that the archive callback leaves
the stack unchanged.
