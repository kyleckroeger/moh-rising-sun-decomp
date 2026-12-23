# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# Monitor file dispatch. r31 addresses the saved context and transport
# callbacks. These entries resume execution via cmdGo, not a normal return.
.macro address reg,symbol
  lis \reg,\symbol@h
  ori \reg,\reg,\symbol@l
.endm
.macro invoke offset
  lwz 0,\offset(31)
  mtlr 0
  blrl
.endm
.macro arguments
  lwz 3,24(31)
  lwz 4,32(31)
  lwz 5,40(31)
.endm
.macro complete
  stw 3,24(31)
  lwz 3,880(31)
  addi 3,3,4
  stw 3,880(31)
.endm
.macro stopped value
  li 4,\value
  address 3,(g_nRWasyncPhase-152)
  stw 4,0(3)
.endm

.text
.global snFileserver
snFileserver:
  cmpwi 3,7
  bge .Lasync
  slwi 7,3,2
  address 6,(g_nRWasyncPhase-304)
  arguments
  lwzx 6,7,6
  address 7,(g_nRWasyncPhase-176)
  stb 6,8(7)
  li 8,16
  li 6,2
  sthbrx 8,6,7
  stw 3,12(7)
  stw 4,16(7)
  stw 5,20(7)
  mr 3,7
  li 4,24
  invoke 1700
  stopped 0

.Lnext:
  li 3,0
  stw 3,1716(31)
.Lpoll:
  invoke 1692
  cmpwi 3,0
  beq .Lpoll
  stw 3,1716(31)
  cmplwi 3,0x8008
  ble .Lreceive
  address 3,0x8008
.Lreceive:
  mr 4,3
  stw 4,1720(31)
  addi 3,31,1792
  invoke 1696
  cmpwi 3,0
  beq .Ldispatch
  address 3,(g_nRWasyncPhase-148)
.Lreport:
  lwz 4,1744(31)
  cmpwi 4,0
  bne .Ltty
  bl OSReport
  b .Lnext
.Ltty:
  bl proviewtty
  b .Lnext
.Ldispatch:
  lbz 3,1792(31)
  cmplwi 3,20
  blt .Lvalid
  address 3,(g_nRWasyncPhase-120)
  b .Lreport
.Lvalid:
  slwi 3,3,2
  address 4,(g_nRWasyncPhase-276)
  lwzx 5,3,4
  mtlr 5
  blrl
  b .Lnext

cmdFS_ACK:
  li 4,0
  sth 4,1794(31)
  addi 3,31,1792
  li 4,8
  invoke 1700
  lwz 3,1800(31)
FS_Continue:
  complete
  address 3,(g_nRWasyncPhase-152)
  lwz 3,0(3)
  cmpwi 3,0
  beq cmdGo
  lwz 3,888(31)
  ori 3,3,0x400
  stw 3,888(31)
  b cmdGo
cmdFS_STOP:
  stopped 1
  b .Lnext
cmdFS_HostDisconnect:
  stopped 1
  address 3,0xffffffff
  b FS_Continue

.Lasync:
  mr 30,3
  arguments
  lwz 6,48(31)
  li 7,-1
  li 8,0
  cmpwi 30,7
  beq .Lfinish
  cmpwi 30,10
  beq .Lread
  cmpwi 30,11
  beq .Lwrite
  li 8,1
  cmpwi 30,8
  bne .Lwrite
.Lread:
  bl PCreadAsyncInit
  b .Ldone
.Lwrite:
  bl PCwriteAsyncInit
  b .Ldone
.Lfinish:
  bl CompleteAsync
.Ldone:
  complete
  b cmdGo

# The debugger overwrites the first instruction of each stub with a
# distinct command word. Preserve the return in the second word.
.macro install slot,command
  li 3,\command
  address 4,\slot
  stw 3,0(4)
.endm
.global snInitFileserver
snInitFileserver:
  install PCinit,16
  install PCcreat,17
  install PCopen,18
  install PCclose,19
  install PCread,20
  install PCwrite,21
  install PClseek,22
  install PCsync,23
  install PCreadAsync,24
  install PCwriteAsync,25
  install PCreadAsync2,26
  install PCwriteAsync2,27
  blr

.Lunavailable:
  mflr 0
  stw 0,4(1)
  stwu 1,-8(1)
  address 3,(g_nRWasyncPhase-95)
  bl OSReport
  li 3,-1
  addi 1,1,8
  lwz 0,4(1)
  mtlr 0
  blr

.macro stub name
\name:
  b .Lunavailable
  blr
.endm
.global PCinit,PCcreat,PCopen,PCclose,PCread,PCwrite,PClseek
.global PCreadAsync,PCwriteAsync,PCreadAsync2,PCwriteAsync2
  stub PCinit
  stub PCcreat
  stub PCopen
  stub PCclose
  stub PCread
  stub PCwrite
  stub PClseek
  stub PCsync
  stub PCreadAsync
  stub PCwriteAsync
  stub PCreadAsync2
  stub PCwriteAsync2
