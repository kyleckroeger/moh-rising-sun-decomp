# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# The monitor copies two vector templates, including their zero tails.
# Only the instructions receive source credit. Private labels describe
# observed branches, copy spans and saved register slots.
.macro address reg,symbol
  lis \reg,\symbol@h
  ori \reg,\reg,\symbol@l
.endm
.macro monitor_context
  address 31,(g_hHandle-0x8860)
.endm
.macro save_registers
  .irp r,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30
    stw \r,8*\r(31)
  .endr
  address 1,(g_hHandle-0x8880)
.endm
.macro save_state
  mfcr 5
  stw 5,864(31)
  mfmsr 5
  stw 5,872(31)
  # Private special register and floating-point save helpers in resume.s.
  bl cmdGo+0x5dc
  bl cmdGo+0x41c
.endm

# Temporary slots used with address translation disabled.
.set saved_r31,0xdf8
.set saved_srr0,0xdf4
.set saved_srr1,0xdf0
.set saved_lr,0xdec
.set vector_pc,0xde8

.macro vector_entry
  stw 31,saved_r31(0)
  mfsrr0 31
  stw 31,saved_srr0(0)
.endm
.macro vector_return
  # Resume at the common handler with address translation enabled.
  mfmsr 31
  ori 31,31,0x30
  mtsrr1 31
  address 31,.Lcommon
  mtsrr0 31
  mflr 31
  stw 31,saved_lr(0)
  bl 1f
1:
  mflr 31
  stw 31,vector_pc(0)
  rfi
  .space 16,0
.endm
.macro restore_flags
  mfsprg 31,0
  mtcr 31
  mfsprg 31,1
  mtxer 31
.endm

.text
.Lstandard:
  vector_entry
  mfsrr1 31
  stw 31,saved_srr1(0)
  vector_return

.Lprogram:
  vector_entry
  mfcr 31
  mtsprg 0,31
  mfxer 31
  mtsprg 1,31
  mfsrr1 31
  stw 31,saved_srr1(0)
  rlwinm 31,31,16,26,31
  cmpwi 31,16
  bne .Lhandle
  address 31,SN_FPE
  clrlwi 31,31,4
  lwz 31,0(31)
  cmpwi 31,0
  bne .Lhandle
  restore_flags
  lwz 31,saved_r31(0)
  # The original local BSS label NOA_ProgramExc is 0x158 bytes before
  # g_hHandle. The installer adjusts this branch after moving the template.
  b g_hHandle-0x158
.Lhandle:
  restore_flags
  vector_return

.Lcommon:
  monitor_context
  save_registers
  save_state
  mfmsr 9
  xori 0,9,0x10
  mtmsr 0
  sync
  lwz 4,saved_r31(0)
  lwz 5,saved_lr(0)
  lwz 6,saved_srr0(0)
  lwz 7,saved_srr1(0)
  lwz 8,vector_pc(0)
  srwi 8,8,8
  mtmsr 9
  sync

# Both the copied templates and the storage exception paths arrive
# here with r4..r8 holding r31, LR, SRR0, SRR1 and the vector number.
.Ldispatch:
  address 2,_SDA2_BASE_
  address 13,_SDA_BASE_
  stw 4,248(31)
  stw 5,856(31)
  stw 6,880(31)
  ori 7,7,0x600
  xori 7,7,0x600
  stw 7,888(31)
  stw 8,1408(31)
  lis 4,0xcc00
  lhz 5,0x4010(4)
  stw 5,1736(31)
  li 5,255
  sth 5,0x4010(4)
  li 4,0
  mtspr 1013,4

  cmpwi 8,13
  bne .Lother
  lwz 4,1776(31)
  cmpwi 4,0
  beq .Ltrace
  li 4,0
  stw 4,1776(31)
  lwz 4,1780(31)
  stw 4,1104(31)
  b cmdGo
.Ltrace:
  lwz 4,1728(31)
  cmpwi 4,0
  beq .Lnotify
  lwz 4,1732(31)
  add 5,31,4
  lwz 7,0(5)
  ori 7,7,0x600
  xori 7,7,0x600
  stw 7,0(5)
  li 4,0
  stw 4,1728(31)
  b .Lnotify

.Lother:
  bl CompleteAsync
  lwz 8,1408(31)
  cmpwi 8,7
  bne .Lstorage
  lwz 4,880(31)
  lwz 3,0(4)
  cmpwi 3,95
  bgt checkexternal
  cmpwi 3,80
  bge checkexternal
  cmpwi 3,1
  bne .Lcommands
  li 5,30
  stw 5,1408(31)
  addi 4,4,4
  stw 4,880(31)
  address 3,(SN_ISI+0x12d)
  lwz 4,1744(31)
  cmpwi 4,0
  bne .Ltty
  bl OSReport
  b .Lreported
.Ltty:
  bl proviewtty
.Lreported:
  b checkexternal

.Lcommands:
  # Commands 4 and 3 use the private flush and write paths in resume.s.
  cmpwi 3,4
  beq cmdGo+0x188
  cmpwi 3,3
  beq cmdGo+0xd8
  cmpwi 3,2
  bne .Lfile_command
  addi 4,4,4
  stw 4,880(31)
  lwz 0,1692(31)
  mtlr 0
  blrl
  cmpwi 3,0
  beq cmdGo
  li 4,1
  stw 4,1724(31)
  b .Lnotify
.Lfile_command:
  cmpwi 3,16
  blt checkexternal
  cmpwi 3,22
  ble .Lfile
  lwz 4,1740(31)
  cmpwi 4,4
  bne checkexternal
  cmpwi 3,27
  bgt checkexternal
.Lfile:
  andi. 3,3,15
  b snFileserver

.Lstorage:
  cmpwi 8,3
  bne checkexternal
  lwz 5,1088(31)
  rlwinm. 5,5,10,31,31
  beq checkexternal
  # Private access-mask helper in context.s.
  bl snIsSNTDEV+0x29c
  cmpwi 3,0
  beq .Lstop
  lwz 3,888(31)
  ori 3,3,0x400
  stw 3,888(31)
  lwz 3,1104(31)
  stw 3,1780(31)
  li 3,0
  stw 3,1104(31)
  li 3,1
  stw 3,1776(31)
  b cmdGo
.Lstop:
  li 5,31
  stw 5,1408(31)

.global checkexternal
checkexternal:
  li 4,0
  stw 4,1724(31)
.Lnotify:
  address 5,(SN_ISI-8)
  li 4,1
  stw 4,0(5)
  lwz 4,1724(31)
  cmpwi 4,0
  bne SNDebugBoot+0x14
  address 3,(SN_ISI+0xd8)
  li 4,8
  lwz 0,1700(31)
  mtlr 0
  blrl
  b SNDebugBoot+0x14

# r7 and r8 begin one word before the source and destination.
.macro copy_words length
  addi 9,7,\length
1:
  lwzu 4,4(7)
  stwu 4,4(8)
  cmplw 7,9
  blt 1b
.endm
.Linstall:
  mflr 0
  stw 0,4(1)
  stwu 1,-8(1)
  lis 5,0x8000
  stw 4,0x44(5)
  li 0,1
  stw 0,0x40(5)
  rlwinm. 4,3,0,29,29
  beq .Lscan
  # The DSI slot receives a no-op followed by a relative branch.
  address 6,.Ldsi
  address 4,0x80000300
  lis 5,0x6000
  stw 5,0(4)
  addi 5,4,4
  subf 6,5,6
  lis 5,0x4800
  or 6,6,5
  stw 6,4(4)
  rlwinm 3,3,0,30,28
.Lscan:
  address 5,0x80000100
  li 6,1
.Lslot:
  and. 4,3,6
  beq .Lnext
  address 7,(.Lstandard-4)
  addi 8,5,-4
  copy_words 84
.Lnext:
  addi 5,5,0x100
  slwi. 6,6,1
  bne .Lslot

  address 7,(.Lprogram-4)
  address 8,0x800006fc
  copy_words 176
  # Preserve a 260-byte copy at NOA_ProgramExc. Look for li r3,4
  # in that copy and change the immediate to 6.
  address 7,0x800004fc
  address 8,(g_hHandle-0x15c)
  copy_words 260
  address 3,0x38600004
  address 4,(g_hHandle-0x15c)
  addi 5,4,260
.Lfind:
  lwzu 6,4(4)
  cmplw 3,6
  beq .Lfound
  cmplw 4,5
  blt .Lfind
  address 3,(SN_ISI+0x144)
  lwz 4,1744(31)
  cmpwi 4,0
  bne .Lerror
  bl OSReport
  b PPCHalt
.Lerror:
  bl proviewtty
  b PPCHalt
.Lfound:
  addi 4,4,-4
  address 6,0x38600006
  stwu 6,4(4)
  address 3,0x80000700
  lwz 4,92(3)
  address 5,.Lprogram
  subf 5,3,5
  add 4,4,5
  stw 4,92(3)
  address 3,0x80000100
  li 4,8192
  bl DCFlushRange
  address 3,0x80000100
  li 4,8192
  bl ICInvalidateRange
  li 3,0
  li 4,8192
  bl ICInvalidateRange
  addi 1,1,8
  lwz 0,4(1)
  mtlr 0
  blr

.global ISIentry
ISIentry:
  mtsprg 1,31
  li 31,4
  mtsprg 2,31
  monitor_context
  b .Lstorage_entry

.global DSIentry
DSIentry:
.Ldsi:
  mtsprg 1,31
  mfsrr0 31
  mtsprg 0,31
  address 31,.Lcheck_copy
  mtsrr0 31
  rfi
.Lcheck_copy:
  mfcr 31
  mtsprg 3,31
  monitor_context
  lwz 31,1772(31)
  cmplwi 31,0
  beq .Lsave_dsi
  mfsprg 31,3
  mtcr 31
  # A fault during the private transfer helper returns through its
  # failure path, exactly 0x100 bytes before EnableMetroTRKInterrupts.
  address 31,(EnableMetroTRKInterrupts-0x100)
  mtsrr0 31
  mfsprg 31,1
  rfi
.Lsave_dsi:
  mfsprg 31,3
  mtcr 31
  mfsprg 31,0
  mtsrr0 31
  li 31,3
  mtsprg 2,31
  monitor_context
.Lstorage_entry:
  save_registers
  mflr 28
  save_state
  mfsprg 4,1
  mr 5,28
  mfsrr0 6
  mfsrr1 7
  mfsprg 8,2
  b .Ldispatch
