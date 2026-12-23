# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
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
