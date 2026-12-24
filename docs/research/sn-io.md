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
The remaining low-level transfer functions and aligned DVD buffer stay in
original context. The scoped externals in each manifest identify the dependencies.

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

## DVD breakpoint and exception entry

Three additional functions restore **248 bytes** using the same compiler
profile. The [breakpoint helpers](../../src/sn/sndvd_breakpoint.c) at
`0x801b07e4` and `0x801b0804` disable the data address breakpoint or set it
to watch writes to the disc interface control register. Their PowerPC
interface loads a memory operand into r3, writes DABR and synchronizes.
The compiler emits the frame and materializes each value in a stack slot.
The assembly operand spelling is inferred from both routines.

The [exception entry](../../src/sn/sndvd_exception.c) starts at
`0x801b0994`. The ProDG `naked` attribute preserves the interrupted stack
and link register. The assembly uses the OS exception convention to save
the remaining GPRs and GQR1–7. DSISR bit `0x00400000` selects the DVD
handler, with DSISR and DAR as its last two arguments. Otherwise the local
`NotDvdDsi` label restores the saved machine state and branches to
`DSIentry`. Neither branch falls through. The final unreachable C call to
`DSIHandler` is present in the original 180 bytes and compiled with the rest
of the function. The source form of that reference is uncertain.

[Isolated tests](../../tests/test_vm_vectors.py) model DABR, check the
synchronization order and stop at each handoff. These tests do not trigger
a hardware watchpoint, exercise the debugger or transfer disc data.

## DVD command dispatch

[`DSIHandler`](../../src/sn/sndvd_dispatch.c) now matches and links 628
bytes at `0x801b0a48` and its 24-byte diagnostic string pool at
`0x802b8418`. The handler decodes a register
store from the saved instruction at context offset 408. It snapshots ten
disc interface registers for commands at `0xcc00601c`. Read commands
convert word offsets to bytes and use the existing asynchronous transfer
entry and completion callback. Other stores use the effective address
formed from the saved base register and signed displacement. The view
describes only the fields needed along these paths.

The unknown-command path calls `OSReport` with the full command word,
then reaches `0x00000001` at `0x801b0c64`. The only other aligned
instance in the DVD executable's `.text` follows the explicit
[render-token breakpoint message](device-and-queue.md#render-context-token)
at `0x801dc998`. Both sites use the [same debugger operation](../../include/game/SNDebugBreak.h).
The compiler's standard trap produces a different instruction. The
inline assembly emits only the breakpoint, leaving the compiler to
generate both diagnostics and the code that follows. The original
macro name and the debugger's response are unknown.

The read command computes its resume address before joining the final
context restore. This preserves separate calls to `ForceDvdDeIrq` for
read errors and unknown commands. Every path advances the saved program
counter by one instruction before calling `OSLoadContext`. The local
variable and the placement of the join are inferred.

[Isolated tests](../../tests/test_sdk_low_level.py) cover the eight
recognized commands, zero and nonzero lengths, invalid seek, transfer
failure, error readback, audio pass-through and an unrelated store
with a negative displacement. The unknown-command case records the
diagnostic and breakpoint in both images and simulates resumption.
The handler sets error `0x52000`, signals the error interrupt and
advances the saved instruction pointer by four. The tests stub hardware
and context services and do not exercise trap entry or real disc access.
