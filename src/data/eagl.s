# AI-assisted GR8E69 data reconstruction. Each object has a private input
# section so the linker need not supply padding or merge local names.
.macro begin_object label
    .section .data.\label,"aw",@progbits
    .globl \label
    .type \label,@object
\label:
.endm

.macro end_object label
    .size \label,.-\label
.endm

.macro clear_object label, bytes
    begin_object \label
    .zero \bytes
    end_object \label
.endm

clear_object _Q24EAGL21GeoPrimStateExtension.gCurrentState, 60

# Eight generators with four word arrays and one normalization byte each.
clear_object _Q24EAGL12TARExtension.gTexGens, 8*(4*4+1)

# ProfilerRegion before startup populates the region names and sample history.
clear_object _Q24EAGL8Profiler.gProfiler, 296
clear_object _Q24EAGL8Profiler.gUnprofiled, 296

# MemoryPoolManager free-list heads, indexed by channel type or allocation size.
clear_object _Q28EAGLAnim17MemoryPoolManager.gFreeList, 26*4
clear_object _Q28EAGLAnim17MemoryPoolManager.gSizeFreeList, 256*4
