# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# Resume execution from the monitor's r31-relative register state.
# SN_ISI anchors an unnamed word eight bytes before the symbol.
.macro address reg,symbol
  lis \reg,\symbol@h
  ori \reg,\reg,\symbol@l
.endm

.text
.global cmdGo
cmdGo:
  lwz 4,1740(31)
  cmpwi 4,3
  bne .Lresume
  lis 5,0xcc00
  li 4,0x1000
  stw 4,0x3000(5)
.Lresume:
  li 5,0
  stw 5,1724(31)
  bl .Lrestore_special
  bl .Lrestore_fp
  lwz 5,864(31)
  mtcr 5
  lwz 5,856(31)
  mtlr 5
  lwz 5,1736(31)
  lis 4,0xcc00
  sth 5,0x4010(4)
  address 5,(SN_ISI-8)
  li 4,0
  stw 4,0(5)
  .irp r,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,2,3,1,0,31
    lwz \r,8*\r(31)
  .endr
  rfi

.macro flush_tty
  lbz 5,1752(31)
  cmpwi 5,0
  beq 1f
  addi 4,31,1753
  bl .Lsend
  li 5,0
  stb 5,1752(31)
1:
.endm
.macro next_pc
  lwz 3,880(31)
  addi 3,3,4
  stw 3,880(31)
.endm

# Gather isolated characters in a 16-byte buffer. Newline, carriage
# return and longer writes flush pending characters first.
.Lwrite_tty:
  lwz 5,32(31)
  cmpwi 5,0
  beq .Ldone
  address 3,SN_BUFFERED_TTY
  lwz 3,0(3)
  cmpwi 3,0
  beq .Lunbuffered
  cmpwi 5,1
  bne .Lunbuffered
  lwz 3,24(31)
  lbz 3,0(3)
  cmpwi 3,10
  beq .Lunbuffered
  cmpwi 3,13
  beq .Lunbuffered
  lbz 5,1752(31)
  add 4,5,31
  stb 3,1753(4)
  addi 5,5,1
  stb 5,1752(31)
  cmpwi 5,16
  bne .Ldone
  addi 4,31,1753
  bl .Lsend
  li 5,0
  stb 5,1752(31)
  b .Ldone
.Lunbuffered:
  flush_tty
  lwz 4,24(31)
  lwz 5,32(31)
  bl .Lsend
.Ldone:
  next_pc
  li 3,0
  stw 3,24(31)
  b cmdGo
.Lflush_tty:
  flush_tty
  next_pc
  b cmdGo

.global proviewtty
proviewtty:
  mr 5,3
  lbz 0,0(5)
  cmpwi 0,0
  beq .Llength
.Lscan:
  lbzu 0,1(5)
  cmpwi 0,0
  bne .Lscan
.Llength:
  subf 5,3,5
  mr 4,3
.Lsend:
  addi 3,31,1800
  mr 28,5
  mflr 29
  # Private copy helper at the first nonzero instruction of the monitor.
  bl EnableMetroTRKInterrupts-0x178
  mr 4,28
  addi 3,31,1792
  li 6,13
  stb 6,0(3)
  li 6,2
  sthbrx 4,6,3
  addi 4,4,8
  lwz 0,1700(31)
  mtlr 0
  blrl
  mtlr 29
  blr

.Lrestore_special:
  lwz 5,912(31)
  mtspr 920,5
  lwz 5,904(31)
  mtspr 1009,5
  lwz 5,896(31)
  mtspr 1008,5
  lwz 5,1104(31)
  mtspr 1013,5
  lwz 5,848(31)
  mtctr 5
  lwz 5,840(31)
  mtxer 5
  lwz 5,880(31)
  mtsrr0 5
  lwz 5,888(31)
  mtsrr1 5
  blr

.macro enable_fp
  mfmsr 5
  ori 5,5,0x900
  xori 5,5,0x900
  ori 5,5,0x2000
  mtmsr 5
  isync
.endm
.macro paired_mode branch
  mfspr 5,920
  isync
  rlwinm. 5,5,3,31,31
  beq \branch
.endm
.macro pairs op
  li 5,0
  mtspr 912,5
  isync
  .irp f,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    \op \f,584+8*\f(31),0,0
  .endr
.endm
.macro doubles op
  .irp f,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    \op \f,256+8*\f(31)
  .endr
.endm

# Private register transfer entries in context.s. Force a restore for
# this call only, then put back the saved flag.
.macro restore_context
  mr 3,30
  lhz 30,418(3)
  ori 4,30,1
  sth 4,418(3)
  bl snIsSNTDEV+0x10
  sth 30,418(3)
.endm
.Lrestore_fp:
  enable_fp
  lfd 0,512(31)
  mtfsf 255,0
  paired_mode .Ldoubles
  pairs psq_l
  .irp i,0,1,2,3,4,5,6,7
    lwz 5,520+8*\i(31)
    mtspr 912+\i,5
  .endr
.Ldoubles:
  doubles lfd
  lis 5,0x8000
  lwz 3,0xd4(5)
  lwz 30,0xd8(5)
  cmpw 3,30
  beq .Lreturn
  mflr 29
  bl snIsSNTDEV+0x138
  cmpwi 30,0
  beq .Lrestored
  restore_context
.Lrestored:
  mtlr 29
.Lreturn:
  blr

.Lsave_fp:
  enable_fp
  lis 5,0x8000
  lwz 30,0xd4(5)
  lwz 3,0xd8(5)
  cmpw 3,30
  beq .Lsave_registers
  mflr 29
  cmpwi 3,0
  beq .Lswitch
  bl snIsSNTDEV+0x138
.Lswitch:
  restore_context
  mtlr 29
.Lsave_registers:
  doubles stfd
  paired_mode .Lstatus
  .irp i,0,1,2,3,4,5,6,7
    mfspr 5,912+\i
    stw 5,520+8*\i(31)
  .endr
  pairs psq_st
.Lstatus:
  mffs 0
  stfd 0,512(31)
  blr

# Snapshot special registers into slots eight bytes apart. The hardware
# register numbers need not follow the order of the saved fields.
.macro capture spr,where
  mfspr 5,\spr
  stw 5,\where(31)
.endm
.Lsave_special:
  capture 1,840
  capture 9,848
  capture 1008,896
  capture 1009,904
  .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    capture 528+\i,920+8*\i
  .endr
  .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    mfsr 5,\i
    stw 5,1280+8*\i(31)
  .endr
  .set slot,1048
  .irp spr,272,273,274,275,19,18,282,1013,284,285,1017,22,1010
    capture \spr,slot
    .set slot,slot+8
  .endr
  .irp spr,953,954,957,958,955,952,956,1020,1021,1022,1019,25,287
    capture \spr,slot
    .set slot,slot+8
  .endr
  capture 923,1264
  capture 922,1256
  capture 921,1272
  capture 920,912
  blr
