# AI-assisted numeric initializers for the audio mixer.
# These are dimensionless gains and scale factors. No samples are stored.
.altmacro

# Gain in Q15, in steps of 1/400 dB attenuation. The decrement is
# round(2^36 * (1 - 10^(-1/8000))). Round the intermediate Q36 product,
# then truncate once when converting to an unsigned 16-bit coefficient.
.set .Ldecrement, 19776209
.set .Llevel, (1 << 36)
.macro level step
    .set .Lgain\step, .Llevel >> 21
    .set .Llevel, .Llevel - ((.Llevel * .Ldecrement + (1 << 35)) >> 36)
.endm
.set .Lstep, 0
.rept 1601
    level %.Lstep
    .set .Lstep, .Lstep + 1
.endr

.macro sample step
    .short .Lgain\step
.endm

# Each ramp has 160 samples, excluding the start and including the end.
# Rows 0..10 reach 4 dB. Rows 11..20 release 0.4 dB each.
.macro ramp start, increment
    .set .Lstep, \start
    .rept 160
        .set .Lstep, .Lstep + \increment
        sample %.Lstep
    .endr
.endm

.section .data.__AXCompressorTable,"aw",@progbits
.globl __AXCompressorTable
.type __AXCompressorTable,@object
__AXCompressorTable:
    .set .Lrow, 0
    .rept 11
        ramp (.Lrow*160), (10-.Lrow)
        .set .Lrow, .Lrow + 1
    .endr
    .set .Lrow, 1
    .rept 10
        ramp (.Lrow*160), -1
        .set .Lrow, .Lrow + 1
    .endr
.size __AXCompressorTable,.-__AXCompressorTable

# iSNDdetunetolinear adds 256 to the one-byte fractional part.
# Advance one 256th of an octave per bucket in Q30.
# round(2^30 * (2^(1/256) - 1)) = 2911209.
.section .data.sndcents,"aw",@progbits
.globl sndcents
.type sndcents,@object
sndcents:
    .set .Lpitch, 1 << 30
    .rept 255
        .set .Lpitch, .Lpitch + ((.Lpitch * 2911209 + (1 << 29)) >> 30)
        .byte (.Lpitch >> 22) - 256
    .endr
    .byte 255  # saturate the octave boundary
.size sndcents,.-sndcents
