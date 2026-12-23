# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# SN runtime entry, transport setup and command dispatch. The monitor
# keeps its saved machine state and callbacks in a common r31-relative
# area. Command handlers generally keep LR in r30 instead of on the stack.
# The names of private labels and slots describe observed use only.

.set callbacks,1684
.set poll,1692
.set receive,1696
.set send,1700
.set remaining,1716
.set chunk,1720
.set pending,1724
.set transport,1740
.set use_tty,1744
.set copying,1772
.set packet,1792
.set length_field,1794
.set argument,1796
.set payload,1800

.macro address reg,symbol
  lis \reg,\symbol@h
  ori \reg,\reg,\symbol@l
.endm
.macro monitor_context
  address 31,(g_hHandle-0x8860)
.endm
.macro invoke offset
  lwz 0,\offset(31)
  mtlr 0
  blrl
.endm
.macro frame
  mflr 0
  stw 0,4(1)
  stwu 1,-16(1)
  stw 31,8(1)
.endm
.macro unframe
  addi 1,1,16
  lwz 0,4(1)
  mtlr 0
  blr
.endm

# A data storage exception can resume at .Lcopy_failed via vectors.s.
# The word and byte loops both advance at least once.
.macro copy_loop step,load,store
  addi 3,3,-\step
  addi 4,4,-\step
  add 5,5,4
1:
  \load 6,\step(4)
  \store 6,\step(3)
  cmplw 4,5
  blt 1b
  li 6,0
  stw 6,copying(31)
  li 3,1
  blr
.endm
.text
.Lcopy:
  li 6,1
  stw 6,copying(31)
  .irp r,3,4,5
    andi. 6,\r,3
    bne .Lbytes
  .endr
  copy_loop 4,lwzu,stwu
.Lbytes:
  copy_loop 1,lbzu,stbu
.Lcopy_failed:
  li 6,0
  stw 6,copying(31)
  li 3,0
  blr

DBcallback:
.Lcallback:
  frame
  stw 4,12(1)
  address 6,(SN_ISI-8)
  lwz 5,0(6)
  cmpwi 5,0
  bne .Lcallback_done
  address 3,g_nRWasyncPhase
  lwz 3,0(3)
  cmpwi 3,0
  beq .Lquery
  bl PCrwAsyncNextPh
  b .Lcallback_done
.Lquery:
  monitor_context
  lwz 3,transport(31)
  cmpwi 3,2
  beq .Ltrace
  cmpwi 3,3
  beq .Ltrace
  invoke poll
  cmpwi 3,0
  beq .Lcallback_done
.Ltrace:
  lwz 4,12(1)
  lwz 5,412(4)
  ori 5,5,0x400
  stw 5,412(4)
  li 5,1
  stw 5,pending(31)
  lwz 10,408(4)
  address 7,__RAS_OSDisableInterrupts_begin
  cmplw 10,7
  blt .Linspect
  address 8,__RAS_OSDisableInterrupts_end
  cmplw 10,8
  bgt .Linspect
  stw 7,408(4)
  mr 10,7
.Linspect:
  # For mfmsr record the destination GPR slot and interrupted PC.
  lwz 7,0(10)
  rlwinm 9,7,0,11,5
  address 8,0x7c0000a6
  cmpw 9,8
  bne .Lcallback_done
  rlwinm 7,7,14,24,28
  stw 7,1732(31)
  stw 10,1728(31)
.Lcallback_done:
  lwz 31,8(1)
  lwz 0,20(1)
  addi 1,1,16
  mtlr 0
  blr

.global EnableMetroTRKInterrupts
EnableMetroTRKInterrupts:
  frame
  monitor_context
  li 5,0
  stw 5,pending(31)
  invoke 1688
  mr 4,3
  address 3,(SN_ISI+0xe0)
  bl OSReport
  lwz 3,transport(31)
  cmpwi 3,4
  bne .Linterrupts_done
  bl SNInitEXI2TCHandler
  bl SNDVDEmuInitDSIHandler
.Linterrupts_done:
  lwz 31,8(1)
  unframe

.macro vector_option flag,bit
  address 5,\flag
  lwz 5,0(5)
  cmpwi 5,0
  beq 1f
  ori 3,3,\bit
  ori 4,4,\bit
1:
.endm
.macro refresh op
  .irp name,WriteUARTN,InitializeUART,PCinit,PPCHalt
    address 3,\name
    li 4,256
    bl \op
  .endr
.endm

.global SNDebugInit
SNDebugInit:
  frame
  monitor_context
  stw 3,transport(31)
  li 5,0
  stw 5,use_tty(31)
  # Three consecutive tables of seven transport callbacks.
  address 4,(SN_ISI+0x18)
  cmpwi 3,2
  beq .Lsetup
  address 4,(SN_ISI+0x34)
  cmpwi 3,3
  beq .Lsetup
  address 4,(SN_ISI+0x50)
  cmpwi 3,4
  bne .Lunknown
  li 5,1
  stw 5,use_tty(31)

  # This transport writes two-instruction UART stubs at runtime.
  address 3,WriteUARTN
  li 5,3
  stw 5,0(3)
  address 5,0x4e800020
  stw 5,4(3)
  address 3,InitializeUART
  lis 5,0x3860
  stw 5,0(3)
  address 5,0x4e800020
  stw 5,4(3)
  address 3,0x800000f4
  lwz 3,0(3)
  addi 3,3,-4
  lwz 3,0(3)
  bl SNDVDEmuInit
  b .Lsetup
.Lunknown:
  li 3,1
  unframe
.Lsetup:
  addi 3,31,callbacks
  li 5,28
  bl .Lcopy
  li 5,0
  stw 5,pending(31)
  addi 3,31,1712
  stw 5,0(3)
  address 4,.Lcallback
  invoke callbacks
  invoke 1704

  address 3,0x41040
  li 4,0x1440
  vector_option SN_DSI,4
  vector_option SN_ISI,8
  vector_option SN_ALIGNMENT,32
  bl checkexternal+0x40
  li 3,0
  stw 3,1672(31)
  stw 3,1676(31)
  stw 3,1680(31)

  # Compare PPCHalt against the expected sequence before replacing its
  # fourth word with command 1. A mismatch skips that replacement.
  address 5,PPCHalt
  address 3,(SN_ISI+0x6c)
.Lmatch_halt:
  lwz 4,0(3)
  cmpwi 4,-1
  beq .Lmatched
  lwz 6,0(5)
  cmplw 6,4
  bne .Lfiles
  addi 3,3,4
  addi 5,5,4
  b .Lmatch_halt
.Lmatched:
  address 3,PPCHalt
  li 31,1
  stw 31,12(3)
.Lfiles:
  bl snInitFileserver
  refresh DCFlushRange
  refresh ICInvalidateRange
  lwz 31,8(1)
  unframe

.global SNDebugBoot
SNDebugBoot:
  address 3,(g_hHandle-0x8860)
  li 4,1
  stw 4,1748(3)
  blr

.macro report_error message
  address 3,(SN_ISI+\message)
  lwz 4,use_tty(31)
  cmpwi 4,0
  bne 1f
  bl OSReport
  b .Lnext
1:
  bl proviewtty
  b .Lnext
.endm

# Exception dispatch in vectors.s enters this poll loop at SNDebugBoot+20.
.Lpoll:
  li 3,0
  stw 3,remaining(31)
.Lwait:
  invoke poll
  cmpwi 3,0
  beq .Lwait
  stw 3,remaining(31)
  cmplwi 3,0x8008
  ble .Lreceive
  address 3,0x8008
.Lreceive:
  mr 4,3
  stw 4,chunk(31)
  addi 3,31,packet
  invoke receive
  cmpwi 3,0
  beq .Lreceived
  report_error 0xf4
.Lreceived:
  lwz 3,remaining(31)
  lwz 4,chunk(31)
  subf 3,4,3
  stw 3,remaining(31)
  lbz 3,packet(31)
  cmplwi 3,20
  blt .Ldispatch
  report_error 0x10d
.Ldispatch:
  address 4,bConnected
  li 5,1
  stw 5,0(4)
  slwi 3,3,2
  address 4,(SN_ISI+0x88)
  lwzx 5,3,4
  mtlr 5
  blrl
.Lnext:
  lwz 5,pending(31)
  cmpwi 5,0
  beq .Lpoll
  b cmdGo

.Lsend_error:
  address 3,(SN_ISI+0x16a)
  lwz 4,use_tty(31)
  cmpwi 4,0
  bne .Ltty
  bl OSReport
  b .Lsent
.Ltty:
  bl proviewtty
.Lsent:
  mtlr 30
  blr

.macro send_reply
  invoke send
  cmpwi 3,0
  bne .Lsend_error
  mtlr 30
  blr
.endm
.macro header
  addi 3,31,packet
  li 4,8
  invoke send
.endm
.macro get_length
  li 6,length_field
  lhbrx 5,6,31
.endm

.global cmdNop
cmdNop:
  blr
.Lacknowledge:
  mflr 30
  header
  address 3,(SN_ISI+0xd8)
  li 4,8
  invoke send
  li 5,0
  stw 5,pending(31)
  mtlr 30
  blr

.Lwrite_context:
  mflr 30
  li 6,argument
  lwbrx 3,6,31
  addi 4,31,0
  add 3,3,4
  addi 4,31,payload
  get_length
  bl .Lcopy
  header
  mtlr 30
  blr
.Lread_context:
  mflr 30
  li 6,argument
  lwbrx 4,6,31
  addi 5,31,0
  add 4,4,5
  addi 3,31,payload
  get_length
  mr 29,5
  bl .Lcopy
  addi 3,31,packet
  mr 4,29
  addi 4,4,8
  send_reply

.macro empty_reply next
  li 6,length_field
  li 4,0
  sthbrx 4,6,31
  addi 3,31,packet
  li 4,8
  b \next
.endm
.macro outside_locked_cache next
  lis 7,0xe000
  cmplw 4,7
  blt \next
  ori 7,7,0x3fff
  cmplw 4,7
  bgt \next
.endm

.global cmdRecvMem
cmdRecvMem:
  mflr 30
  li 6,argument
  lwbrx 3,6,31
  addi 4,31,payload
  get_length
  lwz 7,912(31)
  andis. 7,7,0x1000
  bne .Lcopy_in
  outside_locked_cache .Lcopy_in
  empty_reply .Lreceive_done
.Lcopy_in:
  mr 28,3
  mr 29,5
  bl .Lcopy
  cmplwi 3,1
  beq .Lflush
.Lflush:
  mr 3,28
  mr 4,29
  bl DCFlushRange
  mr 3,28
  mr 4,29
  bl ICInvalidateRange
  addi 3,31,packet
.Lreceive_done:
  li 4,8
  invoke send
  mtlr 30
  blr

.global cmdSendMem
cmdSendMem:
  mflr 30
  li 6,length_field
  address 3,0x8000
  lhbrx 5,6,31
  cmplw 5,3
  ble .Lbounded
  mr 5,3
  stwbrx 5,6,31
.Lbounded:
  mr 29,5
  addi 3,31,payload
  li 6,argument
  lwbrx 4,6,31
  lwz 7,912(31)
  andis. 7,7,0x1000
  bne .Lcache_enabled
  outside_locked_cache .Lcopy_out
  empty_reply .Lsend
.Lcopy_out:
  bl .Lcopy
  cmplwi 3,1
  beq .Lready
  addi 6,31,payload
  mr 3,29
  li 5,0xaa
.Lfill:
  addi 3,3,-1
  stbx 5,3,6
  cmpwi 3,0
  bgt .Lfill
  b .Lready
.Lcache_enabled:
  mr 28,4
  bl .Lcopy
  lis 7,0xe000
  cmplw 4,7
  blt .Lflush_out
  ori 7,7,0x3fff
  cmplw 4,7
  ble .Lready
.Lflush_out:
  mr 3,28
  mr 4,29
  bl DCFlushRange
.Lready:
  addi 3,31,packet
  mr 4,29
  addi 4,4,8
.Lsend:
  send_reply

.Lstatus:
  mflr 30
  lwz 3,pending(31)
  stw 3,payload(31)
  lwz 5,1748(31)
  li 6,argument
  stwbrx 5,6,31
  li 4,4
  li 6,length_field
  sthbrx 4,6,31
  addi 3,31,packet
  addi 4,4,8
  send_reply

# Both lists begin with a count and stop after at most 64 records.
.macro list_head location,done
  li 4,0
  addi 5,31,payload+4
  lis 6,0x8000
  lwz 6,\location(6)
  cmpwi 6,0
  beq \done
  li 7,0
  li 8,4
  li 9,8
  li 10,12
.endm
.macro list_field offset,index
  lwz 3,\offset(6)
  stwbrx 3,\index,5
.endm
.macro next_record link,done,loop
  cmpwi 4,64
  beq \done
  lwz 6,\link(6)
  cmpwi 6,0
  bne \loop
.endm
.macro send_list store
  addi 3,31,payload
  li 6,0
  stwbrx 4,6,3
  li 6,length_field
  subf 4,3,5
  \store 4,6,31
  addi 4,4,8
  addi 3,31,packet
  send_reply
.endm

.Lmodules:
  mflr 30
  list_head 0x30c8,.Lmodules_done
.Lmodule:
  addi 4,4,1
  stwbrx 6,7,5
  list_field 0,8
  list_field 20,9
  list_field 24,10
  addi 5,5,16
  next_record 4,.Lmodules_done,.Lmodule
.Lmodules_done:
  send_list stwbrx

.macro sublist link,index
1:
  cmpwi 3,0
  beq 2f
  stwbrx 3,18,17
  addi 18,18,4
  lwz 3,\link(3)
  b 1b
2:
  add 17,17,18
  srwi 18,18,2
  stwbrx 18,\index,5
.endm
# Dispatch table entry 12 starts one instruction before the local label.
.Lthreads:
  mflr 30
cmdThreadList:
  list_head 0xdc,.Lthreads_done
  li 11,16
  li 12,20
  li 14,24
  li 15,28
  li 16,32
.Lthread:
  addi 4,4,1
  stwbrx 6,7,5
  list_field 712,8
  list_field 716,9
  list_field 720,10
  list_field 724,11
  list_field 728,12
  list_field 752,14
  li 18,0
  lwz 3,744(6)
  addi 17,5,36
  sublist 736,15
  li 18,0
  lwz 3,756(6)
  sublist 16,16
  mr 5,17
  next_record 764,.Lthreads_done,.Lthread
.Lthreads_done:
  send_list sthbrx

.global cmdReset
cmdReset:
  lis 5,0xcc00
  li 3,0x4cc8
  li 4,3
  stw 4,0x3024(5)
  stw 3,0x3024(5)
  nop
  b cmdReset

.Ldisconnect:
  address 4,bConnected
  li 5,0
  stw 5,0(4)
  blr
.Ltuner:
  mflr 30
  lbz 3,argument+3(31)
  address 4,argument
  lhbrx 4,4,31
  lwz 5,payload(31)
  cmplwi 3,255
  beq tunerprotocol
.global tunerprotocol
tunerprotocol:
  mtlr 30
  blr

# The first helper returns the condition flags from andi. to its caller.
.Ldrive_status:
  address 3,0xcc006000
  lwz 4,0(3)
  andi. 4,4,0x14
  li 4,0
  blr
.Ldrive_wait:
  lwz 4,0(3)
  andi. 4,4,0x14
  beq .Ldrive_wait
  stw 4,0(3)
  blr
.Ldrive:
  mflr 30
  bl .Ldrive_status
  bne .Ldrive_reply
  address 3,(g_hHandle-64)
  li 4,32
  bl DCInvalidateRange
  address 3,0xcc006000
  li 4,20
  stw 4,0(3)
  lis 4,0x1200
  stw 4,8(3)
  li 4,0
  stw 4,12(3)
  stw 4,16(3)
  address 4,(g_hHandle-64)
  stw 4,20(3)
  li 4,32
  stw 4,24(3)
  li 4,3
  stw 4,28(3)
  bl .Ldrive_wait
.Ldrive_reply:
  addi 3,31,payload
  stw 4,0(3)
  address 4,0x80000024
  .rept 2
    lwzu 5,4(4)
    stwu 5,4(3)
  .endr
  addi 3,3,4
  address 4,(g_hHandle-64)
  li 5,32
  bl .Lcopy
  li 4,44
  li 5,length_field
  sthbrx 4,5,31
  addi 3,31,packet
  addi 4,4,8
  send_reply

.Ldisc:
  mflr 30
  lbz 3,packet+1(31)
  bl SNDVDEmuControl
  sth 3,payload(31)
  clrrwi. 3,3,31
  beq .Ldisc_reply
  mfspr 4,1013
  stw 4,1104(31)
  li 3,0
  mtspr 1013,3
.Ldisc_reply:
  li 4,2
  li 5,length_field
  sthbrx 4,5,31
  addi 3,31,packet
  addi 4,4,8
  send_reply

# Dispatch entry 14 falls through into cmdGo at the start of resume.s.
.Lresume_at:
  li 6,argument
  lwbrx 3,6,31
  stw 3,880(31)
  mfmsr 3
  rlwinm 3,3,0,17,15
  mtmsr 3
  lis 5,0xcc00
  li 4,0
  stw 4,0x3004(5)
  li 4,0
  lis 3,0xcc00
  sth 4,0x2002(3)
