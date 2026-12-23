# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# SN entry sequence in the .init section. Private labels describe control
# flow only. __start and the two aliases at the end come from the ELF.
.macro address reg, symbol
  lis \reg,\symbol@h
  ori \reg,\reg,\symbol@l
.endm

.macro clear_storage first, end
  address 3,\first
  li 4,0
  address 5,\end
  subf 5,3,5
  bl memset
.endm

.macro fill_fprs move
  .irp f,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    \move \f,0
  .endr
.endm

.section .init,"awx"
.align 2
.global __start
__start:
  address 1,_stack_addr
  address 2,_SDA2_BASE_
  address 13,_SDA_BASE_
  bl .Lreset_gqrs
  bl .Lreset_fprs
  bl __init_hardware

  # Install the sentinel frame before making ordinary calls.
  li 0,-1
  stwu 1,-8(1)
  stw 0,4(1)
  stw 0,0(1)
  clear_storage __bss_start,__bss_end
  clear_storage __sbss_start,__sbss_end
  li 4,0
  lis 5,0x8000
  stw 4,0x44(5)

  li 29,0
  address 6,0x800000f4
  lwz 6,0(6)
  cmpwi 6,0
  beq .Lboot
  lwz 3,12(6)
  cmplwi 3,2
  blt .Lboot
  bl SNDebugInit
  li 29,1

.Lboot:
  bl .Larguments
  mr 30,3
  mr 31,4
  bl DBInit
  bl OSInit
  lis 4,0x8000
  lhz 3,0x30e6(4)
  andi. 4,3,0x8000
  beq .Lcheck_reset
  andi. 3,3,0x7fff
  cmplwi 3,1
  bne .Luser
.Lcheck_reset:
  bl .Lreset_chord
.Luser:
  bl __init_vm
  mr 3,30
  mr 4,31
  bl __premain
  bl __init_user
  cmpwi 29,0
  beq .Lrun

  # The version format and debugger prompt precede the version word by
  # 36 and 68 bytes in each image. The strings have no symbol of their own.
  address 3,(__SN_Libsn_version-36)
  address 4,__SN_Libsn_version
  lwz 4,0(4)
  bl OSReport
  address 3,(__SN_Libsn_version-68)
  bl OSReport

  # Mask external interrupts while staging return with single step set.
  mfmsr 5
  ori 4,5,0x8000
  xori 4,4,0x8000
  mtmsr 4
  sync
  ori 5,5,0x200
  mtsrr1 5
  address 4,.Lrun
  mtsrr0 4
  rfi
.Lrun:
  mr 3,30
  mr 4,31
  bl main
  b exit

# Return argc and argv in r3 and r4. Convert offsets to pointers in place.
.Larguments:
  address 6,0x800000f4
  lwz 5,0(6)
  cmpwi 5,0
  bne .Lboot_info
.Lempty:
  li 3,0
  li 4,0
  blr
.Lboot_info:
  lwz 6,8(5)
  cmpwi 6,0
  beq .Lempty
  add 6,5,6
  lwz 3,0(6)
  cmpwi 3,0
  beq .Lempty
  addi 4,6,4
  mtctr 3
.Lfix_pointer:
  addi 6,6,4
  lwz 7,0(6)
  add 7,7,5
  stw 7,0(6)
  bdnz .Lfix_pointer
  address 5,0x80000034
  clrrwi 7,4,5
  stw 7,0(5)
  blr

.Lreset_chord:
  mflr 0
  stw 0,4(1)
  stwu 1,-8(1)
  lis 3,0x8000
  lhz 0,0x30e4(3)
  andi. 0,0,0x0eef
  cmpwi 0,0x0eef
  bne .Lreturn
  li 3,0
  li 4,0
  li 5,0
  bl OSResetSystem
.Lreturn:
  lwz 0,12(1)
  addi 1,1,8
  mtlr 0
  blr

.Lreset_gqrs:
  li 3,0
  .irp gqr,912,913,914,915,916,917,918,919
    mtspr \gqr,3
  .endr
  blr

# Overlapping loads. lfd reads the first eight bytes, psq_l the last eight.
.Ldouble_zero:
  .float 0.0
.Lpair_zero:
  .float 0.0,0.0

.Lreset_fprs:
  mfmsr 3
  ori 3,3,0x2000
  mtmsr 3
  mfspr 3,920
  rlwinm. 3,3,3,31,31
  beq .Lscalar
  address 3,.Lpair_zero
  psq_l 0,0(3),0,0
  fill_fprs ps_mr
.Lscalar:
  address 3,.Ldouble_zero
  lfd 0,0(3)
  fill_fprs fmr
  mtfsf 255,0
  blr

.global __init_vm
.global __premain
__init_vm:
__premain:
  blr
