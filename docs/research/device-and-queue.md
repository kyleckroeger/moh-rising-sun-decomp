# Device setup, draw tokens and thread job queues

These AI-assisted sources use the pinned GR8E69 ELF. The manifests reuse
ProDG 3.8.1 with `-O2 -G0 -fno-exceptions -fno-implicit-templates` from the
neighboring thread, device and render-context units.

## Thread job queue

The 200-byte destructor at `0x80290288` names the STLport queue adaptor,
its deque of `ThreadJob *` and the pointer allocator. Both queues in
[Thread.h](../../include/game/Thread.h) use that type. An empty destructor
specialization lets C++ destroy the embedded deque, including its STLport
iterator cleanup and the call to the deque base destructor at `0x8027902c`
with mode 2. The low bit of the queue's own mode controls the final
`__builtin_delete`. The entire function matches and links.

## Device initialization

The file record for `device.cpp` (2608) starts at the `gcc2_compiled.`
marker at `0x801daea0`. The next file, `device_cmn.cpp` (2612), starts at
`0x801db234`. This places the device destructor, file initializer, constructor
and member functions together. The comparison includes the first three
exact bodies in address order to reproduce the shared 260-byte literal pool
at `0x802bbeec`. The destructor still owns the pool. The initializer uses
the device include order, and both its independent code and the wrapper's
entry at `0x80295b74` verify unchanged.

`Device::Init` at `0x801db080` sets the initialized flag at +16, initializes
the symbol pool, publishes the current device, and saves the render-method
list head before registering the four constructor/destructor pairs. TAR and
Model use the ordinary pool. GeoPrimState and TAR use the runtime allocation
pool. Each list node provides its name at +12 and successor at +16. The
loader registers the node itself under that name.

There is a hardware step between setting the flag and calling `SymbolInit`.
At `0x801db09c` through `0x801db0c8` the original loads four paired
quantization values into r3 and writes them to GQR2 through GQR5 in order.
The values are `0x00040004`, `0x00050005`, `0x00060006` and `0x00070007`.
See the register numbers and quantization types in
[PPCArch.h](../../include/dolphin-sdk/dolphin/base/PPCArch.h).
The guarded comparison omits those 48 bytes. It cannot set up fast casts
on the console. Some address loads also move around the first registration.

## Render-context token

`SendDebugToken` at `0x801dc914` resets a token of `0xdfff` to `0x8000`
before incrementing, so the next token sent is `0x8001`. The volatile
halfword declaration preserves the observed reloads, including the one
after `GXSetDrawSync`. A match decrements a signed counter. At zero or below,
the target prints the diagnostic from `0x802bc1fc` and executes the debugger
word `0x00000001` at `0x801dc998`. The comparison prints the same diagnostic
and returns without executing the breakpoint.

Both hardware routines stay behind `DECOMP_COMPARE`. The linked image keeps
their original instructions. Native measurements from `tools/comparisons.py`
include any size difference in the differing-byte column.

| Routine | Target bytes | Native bytes | Differing bytes | objdiff |
| --- | ---: | ---: | ---: | ---: |
| Device::Init | 284 | 236 | 248 | 73.423% |
| RenderContextExtension::SendDebugToken | 156 | 152 | 23 | 97.436% |

[Isolated PowerPC checks](../../tests/test_device_and_queue.py) cover all
four queue destruction modes, the constructor-table pointer and verbosity
settings, zero and three render methods, registration order and callback
arguments, token wrap, post-sync token changes and countdown expiry. The
fixture records the original register operands and breakpoint word and
resumes execution after each hardware operation. It compares the surrounding
software with external services stubbed. It cannot verify hardware state
or debugger behavior.
