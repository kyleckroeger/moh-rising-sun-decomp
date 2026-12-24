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

# The renderers each own a file-local StaticData record. The labels below
# distinguish the repeated staticdata.* names used by the compiler.
.macro material_storage name
    clear_object \name\()_StaticData, 116
.endm

# Widths in the same order as each renderer's FieldNames vector, excluding
# its trailing null pointer. Texture state is an 88-byte TAR. Animation
# matrices occupy 64 bytes each. See EAGLMaterial.h and TARExtension.h.
.macro cpt name, uv_count, textures
    begin_object Moh3_Cpt_\name\()_FieldSizes
    .long 16,64,64,16,6,4             # Parameters, matrices, lights, XYZ, colour
    .if \uv_count
        .long 3                       # Normal
        .rept \uv_count
            .long 4
        .endr
    .endif
    .long 60                          # State
    .rept \textures
        .long 88
    .endr
    .long 16                          # Offset
    .if \uv_count
        .long 16                      # Render flags
    .endif
    .long 16                          # Active lights
    .rept \uv_count
        .long 64
    .endr
    .long 4                           # Computation index
    end_object Moh3_Cpt_\name\()_FieldSizes
    clear_object Moh3_Cpt_\name\()_DefaultPCode, 2
    material_storage Moh3_Cpt_\name
.endm

cpt Color, 0, 0
cpt Texture1, 1, 1
cpt Texture1Lightmap, 2, 2
cpt Texture1Envmap, 1, 2
cpt Texture2, 2, 2
cpt Texture2Lightmap, 3, 3
cpt Texture2Envmap, 2, 2
cpt Falloff_Texture1, 1, 1
cpt Falloff_Texture2, 2, 2
cpt Falloff_Texture1Envmap, 1, 1

# ProcessPCode command 4 marks one texture slot dirty.
.macro mesh name, textures
    begin_object Moh3_Msh_\name\()_FieldSizes
    .long 16,64,64,112,6,4            # Parameters, matrices, light sources, XYZ, colour
    .if \textures
        .long 3
        .rept \textures
            .long 4
        .endr
    .endif
    .long 60
    .rept \textures
        .long 88
    .endr
    .if \textures
        .long 16                      # Render flags
    .endif
    .long 4                           # Computation index
    .rept \textures
        .long 64
    .endr
    end_object Moh3_Msh_\name\()_FieldSizes
    begin_object Moh3_Msh_\name\()_DefaultPCode
    .if \textures > 0
        .byte 4,0
    .endif
    .if \textures > 1
        .byte 4,1
    .endif
    .if \textures > 2
        .byte 4,2
    .endif
    .byte 0,0
    end_object Moh3_Msh_\name\()_DefaultPCode
    material_storage Moh3_Msh_\name
.endm

mesh Color, 0
mesh Texture1, 1
mesh Texture1Lightmap, 2
mesh Texture2, 2
mesh Texture2Lightmap, 3
mesh Texture1Envmap, 1
mesh Texture2Envmap, 1
mesh Falloff_Texture1, 1
mesh Falloff_Texture2, 2
mesh Falloff_Texture1Envmap, 1

.macro skin name
    begin_object \name\()_FieldSizes
    .long 16,4,16,64,64,112,6,3,4,88,60
    end_object \name\()_FieldSizes
    begin_object \name\()_DefaultPCode
    .byte 4,0
    .byte 5,0,1,0,0,0,0,0,0
    end_object \name\()_DefaultPCode
    material_storage \name
.endm
skin Moh3_Skin_LitTextureObjectFog
skin Moh3_PlayerSkin_LitTextureObjectFog

# Command 3 uploads (parameter, stride) pairs. The texture variant
# also dirties slot zero and adds an eight-byte UV stream.
.macro single_draw name, texture
    begin_object \name\()_FieldSizes
    .long 16,64,12,4
    .if \texture
        .long 8,88
    .endif
    .long 60
    end_object \name\()_FieldSizes
    begin_object \name\()_DefaultPCode
    .if \texture
        .byte 4,0
    .endif
    .byte 3, 2,12, 3,4
    .if \texture
        .byte 4,8
    .endif
    .byte 255,255, 0,0
    end_object \name\()_DefaultPCode
    material_storage \name
.endm
single_draw SingleDrawGouraud, 0
single_draw SingleDrawTexture, 1

begin_object Particle_FieldSizes
    .long 16,64,64,12,6,8,88,60
end_object Particle_FieldSizes
begin_object Particle_DefaultPCode
    .byte 4,0, 0,0
end_object Particle_DefaultPCode
material_storage Particle
