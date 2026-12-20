# SN asynchronous transfers and DVD callbacks

These AI-assisted C fragments reconstruct the GR8E69 `FSasync.c` and
`sndvd.c` symbol groups from their original instructions and references.
They use the existing ProDG 3.8.1 `-O2 -G0` profile. No external SN
source files were imported. The descriptive local types and signatures
stand for the observed parts of the transfer protocol.

| Unit | Address | Functions | Code bytes |
| --- | --- | ---: | ---: |
| FSasync | `0x801b0040` | 11 | 1,956 |
| sndvd_io | `0x801b0828` | 4 | 364 |
| sndvd_control | `0x801b0cbc` | 3 | 344 |

The 2,664 executable bytes count as restored library code. `FSasync`
rejects unaligned buffers and lengths, groups reads in batches of at most
127 blocks of 1,024 bytes, and handles the remainder separately. Its
shared counters are reloaded across interrupt and polling paths. The
12-byte response object at `0x803feea0` has an eight-byte header, a
status word at offset eight and a 32-byte-aligned base. The phase,
callback and two debug counters are in initialized storage. The other
transfer state is checked by BSS symbol, size and address.

The DVD completion callback rounds byte counts to a 32-byte boundary
and updates both the current offset and error state. The control path
recognizes handle `-32768` and returns packed state and lid flags.
The original SN header writer, low-level transfer functions, exception
entry, breakpoint operations and aligned DVD buffer stay in original
context. The scoped externals in each manifest identify the dependencies.

[Isolated PowerPC tests](../../tests/test_sn_io.py) cover valid and
misaligned reads, transfer count boundaries, callback outcomes and
control state. They use stubbed hardware calls. No physical console,
disc transfer or game runtime test is implied.
