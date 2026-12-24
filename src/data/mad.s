# AI-assisted GR8E69 MAD video decoder tables.
# madinit reads four words per variable-length code. The third word is
# always zero. A six-bit run precedes the signed ten-bit coefficient.
# Each prefix has two entries, with a sign bit appended on the right.
.macro vlc_pair width:req, run:req, level:req, prefix:req
    .long \width, (\run << 10) + \level, 0, (\prefix << (17 - \width))
    .long \width, (\run << 10) + (1024 - \level), 0, ((2 * \prefix + 1) << (16 - \width))
.endm

.section .rodata.encodetbl1,"a",@progbits
.balign 4
.globl encodetbl1
.type encodetbl1, @object
encodetbl1:
    # End of block (10). madinit starts with the next record.
    .long 2, 0xfe00, 0, (2 << 14)

    # Width including sign, run, magnitude, unsigned prefix.
    vlc_pair  3,  0,  1,  3
    vlc_pair  4,  1,  1,  3
    vlc_pair  5,  0,  2,  4
    vlc_pair  5,  2,  1,  5
    vlc_pair  6,  0,  3,  5
    vlc_pair  6,  3,  1,  7
    vlc_pair  6,  4,  1,  6
    vlc_pair  7,  1,  2,  6
    vlc_pair  7,  5,  1,  7
    vlc_pair  7,  6,  1,  5
    vlc_pair  7,  7,  1,  4
    vlc_pair  8,  0,  4,  6
    vlc_pair  8,  2,  2,  4
    vlc_pair  8,  8,  1,  7
    vlc_pair  8,  9,  1,  5
    vlc_pair  9,  0,  5, 38
    vlc_pair  9,  0,  6, 33
    vlc_pair  9,  1,  3, 37
    vlc_pair  9,  3,  2, 36
    vlc_pair  9, 10,  1, 39
    vlc_pair  9, 11,  1, 35
    vlc_pair  9, 12,  1, 34
    vlc_pair  9, 13,  1, 32
    vlc_pair 11,  0,  7, 10
    vlc_pair 11,  1,  4, 12
    vlc_pair 11,  2,  3, 11
    vlc_pair 11,  4,  2, 15
    vlc_pair 11,  5,  2,  9
    vlc_pair 11, 14,  1, 14
    vlc_pair 11, 15,  1, 13
    vlc_pair 11, 16,  1,  8
    vlc_pair 13,  0,  8, 29
    vlc_pair 13,  0,  9, 24
    vlc_pair 13,  0, 10, 19
    vlc_pair 13,  0, 11, 16
    vlc_pair 13,  1,  5, 27
    vlc_pair 13,  2,  4, 20
    vlc_pair 13,  3,  3, 28
    vlc_pair 13,  4,  3, 18
    vlc_pair 13,  6,  2, 30
    vlc_pair 13,  7,  2, 21
    vlc_pair 13,  8,  2, 17
    vlc_pair 13, 17,  1, 31
    vlc_pair 13, 18,  1, 26
    vlc_pair 13, 19,  1, 25
    vlc_pair 13, 20,  1, 23
    vlc_pair 13, 21,  1, 22
.size encodetbl1, . - encodetbl1

# Long codes omit eight leading zero bits. Within each band the unsigned
# prefix decreases as either magnitude or run increases.
.macro vlc_band width:req, run:req, level:req, prefix:req, count:req, advance_run=0
    .set .Lindex\@, 0
    .rept \count
        .if \advance_run
            vlc_pair \width, (\run+.Lindex\@), \level, (\prefix-.Lindex\@)
        .else
            vlc_pair \width, \run, (\level+.Lindex\@), (\prefix-.Lindex\@)
        .endif
        .set .Lindex\@, .Lindex\@ + 1
    .endr
.endm

.section .rodata.encodetbl2,"a",@progbits
.balign 4
.globl encodetbl2
.type encodetbl2, @object
encodetbl2:
    vlc_band 6,  0, 12, 26, 4
    vlc_band 6,  1,  6, 22, 2
    vlc_pair 6,  2,  5, 20
    vlc_pair 6,  3,  4, 19
    vlc_pair 6,  5,  3, 18
    vlc_band 6,  9,  2, 17, 2, 1
    vlc_band 6, 22,  1, 31, 5, 1
    vlc_band 7,  0, 16, 31, 16
    vlc_band 8,  0, 32, 24, 9
    vlc_band 8,  1,  8, 31, 7
    vlc_band 9,  1, 15, 19, 4
    vlc_pair 9,  6,  3, 20
    vlc_band 9, 11,  2, 26, 6, 1
    vlc_band 9, 27,  1, 31, 5, 1
.size encodetbl2, . - encodetbl2

# Quantization weights indexed by row and column of the 8x8 block.
.section .rodata.quanttbl,"a",@progbits
.balign 4
.globl quanttbl
.type quanttbl, @object
quanttbl:
    .long  8, 16, 19, 22, 26, 27, 29, 34
    .long 16, 16, 22, 24, 27, 29, 34, 37
    .long 19, 22, 26, 27, 29, 34, 34, 38
    .long 22, 22, 26, 27, 29, 34, 37, 40
    .long 22, 26, 27, 29, 32, 35, 40, 48
    .long 26, 27, 29, 32, 35, 40, 48, 58
    .long 26, 27, 29, 34, 38, 46, 56, 69
    .long 27, 29, 35, 38, 46, 56, 69, 83
.size quanttbl, . - quanttbl

# A diagonal has constant row + column. Reverse the row order on odd sums.
.macro diagonal sum:req
    .if \sum < 8
        .set .Llow\@, 0
        .set .Lhigh\@, \sum
    .else
        .set .Llow\@, \sum - 7
        .set .Lhigh\@, 7
    .endif
    .set .Lrow\@, .Llow\@
    .rept .Lhigh\@ - .Llow\@ + 1
        .if \sum & 1
            .long 8 * (\sum - .Lrow\@) + .Lrow\@
        .else
            .long 8 * .Lrow\@ + (\sum - .Lrow\@)
        .endif
        .set .Lrow\@, .Lrow\@ + 1
    .endr
.endm

.section .rodata.zigzag,"a",@progbits
.balign 4
.globl zigzag
.type zigzag, @object
zigzag:
    .irp sum, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14
        diagonal \sum
    .endr
.size zigzag, . - zigzag

# The transform scale is a separable product rounded to 13 fractional
# bits. The one-dimensional factors below use 17 fractional bits.
# g(0) = 1, g(k) = 1 / (sqrt(2) * cos(k*pi/16)) for k = 1..7.
.macro prescale factors:vararg
    .irp x, \factors
        .irp y, \factors
            .long ((\x * \y) + (1 << 20)) >> 21
        .endr
    .endr
.endm

.section .data.idctprescale,"aw",@progbits
.balign 4
.globl idctprescale
.type idctprescale, @object
idctprescale:
    prescale 131072, 94498, 100318, 111468, 131072, 166823, 242189, 475072
.size idctprescale, . - idctprescale
