# SN asynchronous transfers and DVD callbacks

These AI-assisted C fragments reconstruct the GR8E69 `FSasync.c` and
`sndvd.c` symbol groups from their original instructions and references.
They use the existing ProDG 3.8.1 `-O2 -G0` profile. No external SN
source files were imported. The descriptive local types and signatures
stand for the observed parts of the transfer protocol.

| Unit | Address | Functions | Code bytes |
| --- | --- | ---: | ---: |
| FSasync | `0x801affb4` | 12 | 2,096 |
| sndvd_io | `0x801b0828` | 4 | 364 |
| sndvd_control | `0x801b0cbc` | 3 | 344 |

The 2,804 executable bytes count as restored library code. `FSasync`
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
The local `DoFSReadHeader` zeroes a 24-byte request, selects operation 9
or 11 from the ACK flag and sends the handle, offset and length. The
[byte-level tests](../../tests/test_runtime_completion.py) check both
requests including reserved bytes with the DVD writes stubbed.
The low-level transfer functions, exception
entry, breakpoint operations and aligned DVD buffer stay in original
context. The scoped externals in each manifest identify the dependencies.

[Isolated PowerPC tests](../../tests/test_sn_io.py) cover valid and
misaligned reads, transfer count boundaries, callback outcomes and
control state. They use stubbed hardware calls. No physical console,
disc transfer or game runtime test is implied.

## Descriptor and serial bridge

Eight further functions contribute 324 bytes under the same SN profile.
`PCwriteAsyncInit` at `0x801affac` returns -1. The serial routine at
`0x80272dcc` clears its four-byte first-call flag before requesting UART
initialization with argument zero. It returns the requested length even
if either UART routine fails. The flag belongs to the original `dummy.c`
scope at `0x802e0f40`.

`_write` routes descriptors 1 and 2 to serial output, rejects descriptor
zero and forwards everything else to PCwrite. The five entries beginning
at `0x80272e78` cover write, close, fstat, lseek and read. Only the word
at offset four of the status buffer is known to be written. It receives
the character-device mode. The [isolated tests](../../tests/test_sn_io.py)
stub the underlying calls, check argument forwarding and verify the one-time
initialization and status-buffer bounds. No device I/O is performed.
