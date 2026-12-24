# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# The unsigned conversion and the libgcc entry veneers share the SN ABI.
# The first half of the range fits a signed integer. Above that boundary,
# subtract 2^31 before truncation, then put the high bit back in the result.
.section .rodata
.balign 8
.Lunsigned_split:
    .double 2147483648.0

.text
.global __cvt_fp2unsigned
__cvt_fp2unsigned:
    stwu 1,-16(1)
    lis 9,.Lunsigned_split@ha
    addi 9,9,.Lunsigned_split@l
    lfd 0,0(9)
    fcmpu 0,1,0
    cror 3,2,1
    bso .Lupper_half
    fctiwz 0,1
    stfd 0,8(1)
    lwz 3,12(1)
    b .Ldone
.Lupper_half:
    fsub 0,1,0
    fctiwz 13,0
    stfd 13,8(1)
    lwz 3,12(1)
    xoris 3,3,0x8000
.Ldone:
    addi 1,1,16
    blr

# Entry veneers preserve LR and tail-branch into the matching libgcc
# helper. Argument and result registers pass through unchanged.
.macro veneer name,target
  .global \name
\name:
  b \target
.endm

.text
  veneer __shr2u,__lshrdi3
  veneer __div2i,__divdi3
  veneer __shl2i,__ashldi3
  veneer __mod2i,__moddi3
  veneer __shr2i,__ashrdi3
  veneer __div2u,__udivdi3
  veneer __mod2u,__umoddi3
