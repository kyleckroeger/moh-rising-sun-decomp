# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# SN monitor status, floating-point context and data-access masks.
# The ELF names only the first entry. The other entries are local call
# targets. g_hHandle is a layout anchor for the anonymous monitor data.
.text
.global snIsSNTDEV
snIsSNTDEV:
  lis 3,(g_hHandle-0x8860)@h
  ori 3,3,(g_hHandle-0x8860)@l
  lwz 3,1744(3)
  blr

# Preserve both halves on paired-single hardware and ordinary double
# precision state on all targets. Each image has 32 slots of eight bytes.
.macro fprs op,reg,offset,paired
  .irp f,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    .if \paired
      \op \f,\offset+8*\f(\reg),0,0
    .else
      \op \f,\offset+8*\f(\reg)
    .endif
  .endr
.endm
.Lrestore:
  mr 4,3
  lhz 5,418(4)
  clrlwi. 5,5,31
  beq .Lrestore_done
  lfd 0,400(4)
  mtfsf 255,0
  mfspr 5,920
  rlwinm. 5,5,3,31,31
  beq .Ldouble
  fprs psq_l,4,456,1
.Ldouble:
  fprs lfd,4,144,0
.Lrestore_done:
  blr

.Lsave:
  mr 5,3
  lhz 3,418(5)
  ori 3,3,1
  sth 3,418(5)
  fprs stfd,5,144,0
  mffs 0
  stfd 0,400(5)
  lfd 0,144(5)
  mfspr 3,920
  rlwinm. 3,3,3,31,31
  beq .Lsave_done
  fprs psq_st,5,456,1
.Lsave_done:
  blr

# The quantization type in r10 selects a full and half width. The W bit
# of the instruction in r4 picks the mask to return in r12.
.Lpaired_mask:
  li 12,0xff
  li 0,0xf0
  cmpwi 10,0
  beq .Lwidth
  li 12,0xf0
  li 0,0xc0
  andi. 10,10,1
  bne .Lwidth
  li 12,0xc0
  li 0,0x80
.Lwidth:
  rlwinm. 10,4,17,31,31
  beq .Lmask_done
  mr 12,0
.Lmask_done:
  blr

# Check the primary opcode in r5 or the extended opcode in r6.
.macro test_op reg,op,dest
  cmpwi \reg,\op
  beq \dest
.endm
.macro paired reg,load,load_update,store,store_update
  rlwinm 9,4,20,29,31
  slwi 9,9,3
  addi 9,9,520
  lwzx 9,9,31
  rlwinm 10,9,16,29,31
  bl .Lpaired_mask
  test_op \reg,\load,.Lcheck
  test_op \reg,\load_update,.Lcheck
  clrlwi 11,9,29
  bl .Lpaired_mask
  test_op \reg,\store,.Lcheck
  test_op \reg,\store_update,.Lcheck
  b .Lno
.endm

# r31 points to the monitor register save area, r30 keeps the return
# address through the private mask calls. r8 holds the effective address.
.Laccess:
  mflr 30
  lbz 3,1252(31)
  cmpwi 3,0
  beq .Lno
  xori 3,3,255
  lwz 4,880(31)
  lwz 4,0(4)
  srwi 5,4,26
  rlwinm 6,4,31,22,31
  lwz 11,1080(31)
  lwz 8,1104(31)
  clrrwi 8,8,3
  subf 7,8,11
  rlwinm. 9,4,16,27,31
  bne .Lbase
  li 9,0
  b .Lindex
.Lbase:
  slwi 9,9,3
  lwzx 9,9,31
.Lindex:
  rlwinm 10,4,21,27,31
  slwi 10,10,3
  lwzx 10,10,31
  test_op 5,4,.Lpaired_index
  test_op 5,31,.Lindexed

  extsh 8,4
  add 8,8,9
  .irp op,34,35,38,39
    test_op 5,\op,.Lbyte
  .endr
  .irp op,42,43,40,41,44,45
    test_op 5,\op,.Lhalf
  .endr
  .irp op,32,33,36,37,48,49,52,53
    test_op 5,\op,.Lword
  .endr
  .irp op,50,51,54,55
    test_op 5,\op,.Ldoubleword
  .endr
  test_op 5,46,.Lmultiple
  test_op 5,47,.Lmultiple
  slwi 8,4,20
  srawi 8,8,20
  add 8,8,9
  paired 5,56,57,60,61
.Lpaired_index:
  add 8,9,10
  paired 6,6,38,7,39
.Lindexed:
  add 8,9,10
  .irp op,119,87,247,215
    test_op 6,\op,.Lbyte
  .endr
  .irp op,375,343,311,279,439,407,790,918
    test_op 6,\op,.Lhalf
  .endr
  .irp op,55,23,183,151,534,662,567,535,695,663,983,20,150
    test_op 6,\op,.Lword
  .endr
  .irp op,631,599,759,727
    test_op 6,\op,.Ldoubleword
  .endr
  test_op 6,533,.Lstring_index
  test_op 6,661,.Lstring_index
  mr 8,9
  test_op 6,597,.Lstring
  test_op 6,725,.Lstring
  b .Lno
.Lstring:
  rlwinm. 4,4,21,27,31
  bne .Lstring_size
  li 4,32
  b .Lstring_size
.Lstring_index:
  lwz 4,840(31)
  clrlwi 5,4,25
.Lstring_size:
  subf. 5,8,11
  beq .Lstring_mask
  subf 4,5,4
  mr 8,11
.Lstring_mask:
  li 12,0xff
  cmpwi 4,8
  bge .Lcheck
  li 5,8
  subf 4,4,5
  slw 12,12,4
  andi. 12,12,0xff
  b .Lcheck
.Lmultiple:
  subf. 5,8,11
  beq .Ldoubleword
  mr 8,11
  rlwinm 6,4,11,27,31
  li 4,32
  subf 4,6,4
  slwi 4,4,2
  subf 4,5,4
  cmpwi 4,4
  beq .Lword
  b .Ldoubleword
.Lbyte:
  li 12,0x80
  b .Lcheck
.Lhalf:
  li 12,0xc0
  b .Lcheck
.Lword:
  li 12,0xf0
  b .Lcheck
.Ldoubleword:
  li 12,0xff
.Lcheck:
  subf 8,8,11
  slw 4,12,8
  srw 4,4,7
  and. 3,3,4
  bne .Lno
  li 3,1
  mtlr 30
  blr
.Lno:
  li 3,0
  mtlr 30
  blr
