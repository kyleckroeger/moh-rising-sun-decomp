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

# Matrices used by CMatrix::InitClass and EAGL viewport code.
.macro identity_matrix label
    begin_object \label
    .float 1,0,0,0
    .float 0,1,0,0
    .float 0,0,1,0
    .float 0,0,0,1
    end_object \label
.endm
identity_matrix _Mat_Data
identity_matrix fidentity

# Pointer, token, callback. The queue head wraps at 128.
clear_object _Q212EAGLInternal20RenderContextPrivate.gMessageQueue, 32
clear_object _Q212EAGLInternal20RenderContextPrivate.gMessages, 4
clear_object _Q212EAGLInternal20RenderContextPrivate.gGPBreaklist, 128*12

# One base pointer and one stride per vertex attribute.
clear_object _Q24EAGL12RenderMethod.gVertexArrays, 26*4
clear_object _Q24EAGL12RenderMethod.gVertexStrides, 26
clear_object _Q24EAGL21GeoPrimStateExtension.gCurrentState, 60

# Eight generators with four word arrays and one normalization byte each.
clear_object _Q24EAGL12TARExtension.gTexGens, 8*(4*4+1)

# ProfilerRegion before startup populates the region names and sample history.
clear_object _Q24EAGL8Profiler.gProfiler, 296
clear_object _Q24EAGL8Profiler.gUnprofiled, 296

# MemoryPoolManager free-list heads, indexed by channel type or allocation size.
clear_object _Q28EAGLAnim17MemoryPoolManager.gFreeList, 26*4
clear_object _Q28EAGLAnim17MemoryPoolManager.gSizeFreeList, 256*4
