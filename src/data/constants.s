# AI-assisted definitions of named read-only objects from GR8E69.
.macro constant label
    .section .rodata.\label,"a",@progbits
    .globl \label
    .type \label,@object
\label:
.endm

.macro finish label
    .size \label,.-\label
.endm

.macro word label, value
    constant \label
    .long \value
    finish \label
.endm

.macro scalar label, value
    constant \label
    .float \value
    finish \label
.endm

.macro text label, value
    constant \label
    .asciz "\value"
    finish \label
.endm

text s_DefaultPrefix, LISTBOX_
text gRuntimeAllocType, "RUNTIME_ALLOC::"
text _Q24EAGL13DynamicLoader.ModelType, Model
text _Q24EAGL13DynamicLoader.ShapeType, SHAPE
text _Q24EAGL13DynamicLoader.SkeletonType, Skeleton
text _Q24EAGL13DynamicLoader.BoneType, Bone

word BUFSTART_PADSIZE, 16
word BUFEND_PADSIZE, 0
word numPadFlags, 9
scalar DEFAULT_FOV, 35.0
scalar _7CCamera.ASPECT_4x3, 0.75
scalar COLLISION_TOLERANCE, 0.01

constant identitymatrix4
    .float 1,0,0,0
    .float 0,1,0,0
    .float 0,0,1,0
    .float 0,0,0,1
finish identitymatrix4

constant FEKeyTypeSize
    .long 4,4,4,8,12,16,16
finish FEKeyTypeSize

# Hash bucket counts indexed by the lower-bound search in toilet_init_repository.cpp.
constant _3dwi.dwi_prime_list
    .long 53,97,193,389,769,1543,3079,6151,12289
    .long 24593,49157,98317,196613,393241,786433,1572869,3145739
    .long 6291469,12582917,25165843,50331653,100663319,201326611
    .long 402653189,805306457,1610612741,3221225473
finish _3dwi.dwi_prime_list

# ASCII classes, using the flag definitions in include/newlib/ctype.h.
# Callers index from _ctype_ + 1, reserving the first entry for EOF.
.set .Lupper, 1
.set .Llower, 2
.set .Ldigit, 4
.set .Lspace, 8
.set .Lpunct, 16
.set .Lcontrol, 32
.set .Lhex, 64
.set .Lblank, 128

constant _ctype_
    .byte 0
    .set .Lc, 0
    .rept 128
        .if (.Lc >= 9) && (.Lc <= 13)
            .byte .Lcontrol | .Lspace
        .elseif (.Lc < 32) || (.Lc == 127)
            .byte .Lcontrol
        .elseif .Lc == 32
            .byte .Lspace | .Lblank
        .elseif (.Lc >= '0) && (.Lc <= '9)
            .byte .Ldigit
        .elseif (.Lc >= 'A) && (.Lc <= 'Z)
            .byte .Lupper | (.Lhex & (.Lc <= 'F))
        .elseif (.Lc >= 'a) && (.Lc <= 'z)
            .byte .Llower | (.Lhex & (.Lc <= 'f))
        .else
            .byte .Lpunct
        .endif
        .set .Lc, .Lc + 1
    .endr
    .zero 128
finish _ctype_
