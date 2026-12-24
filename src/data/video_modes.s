# Timing descriptors for GXInit. Origins center the framebuffer in the
# television mode's active area. Rendering uses two interlaced fields.
.macro interlaced name, format, height, lines
    .section .data.\name,"aw",@progbits
    .globl \name
    .type \name,@object
\name:
    .long \format << 2
    .short 640, \height, \height
    .short (720-640)/2, (\lines-\height)/2
    .short 640, \height
    .balign 4
    .long 1
    .byte 0, 0
    .rept 12
        .byte 6, 6
    .endr
    # Symmetric vertical filter, normalized to 64.
    .set .Ltap, -3
    .rept 7
        .if (.Ltap <= -2) || (.Ltap >= 2)
            .byte 8
        .elseif .Ltap == 0
            .byte 12
        .else
            .byte 10
        .endif
        .set .Ltap, .Ltap + 1
    .endr
    .balign 4
    .size \name,.-\name
.endm

interlaced GXNtsc480IntDf, 0, 480, 480
interlaced GXMpal480IntDf, 2, 480, 480
interlaced GXPal528IntDf, 1, 528, 574
interlaced GXEurgb60Hz480IntDf, 5, 480, 480
