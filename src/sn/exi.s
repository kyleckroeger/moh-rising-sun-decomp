# AI-assisted reconstruction from GR8E69. See docs/research/sn-runtime-layout.md.
# SN monitor communications and DVD transfers on EXI channel 2.
# The private helpers have tighter register contracts than C calls.
# SNRead32, SNSync and SNDeselect in particular preserve r5 and r6.
.set io_base,0xcc00
.set exi_status,0x6828
.set dma_address,0x682c
.set dma_length,0x6830
.set exi_control,0x6834
.set exi_data,0x6838

.macro address reg, symbol
  lis \reg,\symbol@h
  ori \reg,\reg,\symbol@l
.endm

# These four locations have no names. The two neighboring symbols are
# only layout anchors. Neither object contains the storage used here.
.macro callback reg
  address \reg,(g_nRWasyncPhase-16)
.endm
.macro pending reg
  address \reg,(g_nRWasyncPhase-8)
.endm
.macro read_geometry reg
  address \reg,(g_hHandle-32)
.endm

.macro save_link reg
  mflr \reg
  stw \reg,4(1)
  stwu 1,-8(1)
.endm
.macro restore_link reg
  lwz \reg,12(1)
  addi 1,1,8
  mtlr \reg
  blr
.endm

.macro wait_cycles count
  li 3,\count
  mtctr 3
1:
  bdnz 1b
.endm

# Wait for a nonzero response. Pulse select before each subsequent
# byte until the device stops sending 0xff, then pulse once more.
.macro handshake select
  bl \select
1:
  bl SNRead8
  cmpwi 3,0
  beq 1b
2:
  bl SNWiggleSelect
  bl SNRead8
  cmpwi 3,255
  beq 2b
  bl SNWiggleSelect
.endm

.macro write_byte value
  li 3,\value
  bl SNWrite8
.endm
.macro write_header
  write_byte 3
  srwi 3,31,8
  bl SNWrite8
  mr 3,31
  bl SNWrite8
.endm
.macro end_transfer
  wait_cycles 15
  bl SNDeselect
.endm

.text
.global SNInitComm
SNInitComm:
  mflr 0
  stw 0,4(1)
  stwu 1,-16(1)
  stw 31,8(1)
  stw 30,12(1)
  addi 31,4,0
  addi 30,3,0
  bl OSDisableInterrupts
  pending 0
  address 4,(g_nRWasyncPhase-12)
  stw 0,0(4)
  stw 4,0(30)
  addi 30,3,0
  callback 3
  stw 31,0(3)
  address 3,0x18000
  bl __OSMaskInterrupts
  li 0,0
  lis 3,io_base
  stw 0,exi_status(3)
.Lprobe:
  handshake SNSelect
  write_byte 0
  write_byte 0
  write_byte 4
  write_byte 128
  write_byte 0
  handshake SNWiggleSelect
  bl SNRead32
  mr 5,3
  bl SNRead32
  mr 6,3
  end_transfer
  address 4,0x534e444c
  subf 5,4,5
  cmpwi 5,0
  bne .Lprobe

  # The SNDL response supplies a shift. Cache it with the block size,
  # remainder mask and whole-word portion of that mask.
  read_geometry 3
  stw 6,0(3)
  li 5,1
  slw 5,5,6
  stw 5,4(3)
  li 5,-1
  subfic 4,6,32
  srw 5,5,4
  clrrwi 4,5,2
  stw 5,8(3)
  stw 4,12(3)
  mr 3,30
  bl OSRestoreInterrupts
  lwz 31,8(1)
  lwz 30,12(1)
  lwz 0,20(1)
  addi 1,1,16
  mtlr 0
  blr

.global SNInitInterrupts
SNInitInterrupts:
  save_link 0
  address 3,0x18000
  bl __OSMaskInterrupts
  li 3,64
  bl __OSMaskInterrupts
  address 4,SNHandler
  li 3,25
  bl __OSSetInterruptHandler
  li 3,64
  bl __OSUnmaskInterrupts
  restore_link 0

.global SNQueryData
SNQueryData:
  save_link 0
  handshake SNSelect
  write_byte 1
  handshake SNWiggleSelect
  bl SNRead32
  mr 5,3
  end_transfer
  mr 3,5
  restore_link 0

# Streams transfer full blocks, then a multiple of 32 bytes by DMA.
# The last 0..31 bytes travel through the immediate registers.
.macro stream_begin cache_op
  mflr 0
  stw 0,4(1)
  stwu 1,-24(1)
  stw 31,8(1)
  stw 30,12(1)
  stw 29,16(1)
  stw 28,20(1)
  mr 31,4
  mr 30,3
  bl \cache_op
  handshake SNSelect
.endm
.macro stream_end
  end_transfer
  li 3,0
  lwz 31,8(1)
  lwz 30,12(1)
  lwz 29,16(1)
  lwz 28,20(1)
  lwz 0,28(1)
  addi 1,1,24
  mtlr 0
  blr
.endm
.macro dma base,length,control
  lis \base,io_base
  stw 30,dma_address(\base)
  .if \length == 512
    li 5,512
    stw 5,dma_length(\base)
  .else
    stw \length,dma_length(\base)
  .endif
  li 3,\control
  stw 3,exi_control(\base)
.endm
.macro advance_block loop
  bl SNSync
  add 30,30,5
  addi 28,28,-1
  cmpwi 28,0
  bne \loop
.endm
.macro dma_tail control
  beq 3f
  dma 28,29,\control
  add 30,30,29
  andi. 29,29,31
  bl SNSync
3:
.endm

.macro immediate_tail write
  andi. 28,31,28
  beq 4f
  li 29,0
3:
  .if \write
    lwzx 3,30,29
    bl SNWrite32
  .else
    bl SNRead32
    stwx 3,30,29
  .endif
  addi 29,29,4
  cmpw 29,28
  blt 3b
  add 30,30,29
4:
  andi. 28,31,3
  beq 6f
  li 29,0
5:
  .if \write
    lbzx 3,30,29
    bl SNWrite8
  .else
    bl SNRead8
    stbx 3,30,29
  .endif
  addi 29,29,1
  cmpw 29,28
  blt 5b
6:
.endm

.global SNRead
SNRead:
  stream_begin DCInvalidateRange
  write_byte 2
  read_geometry 3
  lwz 4,0(3)
  srw 28,31,4
  cmpwi 28,0
  bne .Lread_block
  lwz 4,8(3)
  and. 28,31,4
  beq .Lread_done
  b .Lread_tail
.Lread_block:
  handshake SNWiggleSelect
  read_geometry 5
  lwz 5,4(5)
  dma 29,5,3
  advance_block .Lread_block
  read_geometry 5
  lwz 5,8(5)
  and. 28,31,5
  beq .Lread_done
.Lread_tail:
  handshake SNWiggleSelect
  read_geometry 5
  lwz 5,12(5)
  and 29,31,5
  andi. 29,29,0xffe0
  dma_tail 3
  immediate_tail 0
.Lread_done:
  stream_end

.global SNWrite
SNWrite:
  stream_begin DCFlushRange
  write_header
  srwi 28,31,9
  cmpwi 28,0
  bne .Lwrite_block
  andi. 28,31,511
  beq .Lwrite_done
  b .Lwrite_tail
.Lwrite_block:
  handshake SNWiggleSelect
  dma 29,512,7
  advance_block .Lwrite_block
  andi. 28,31,511
  beq .Lwrite_done
.Lwrite_tail:
  handshake SNWiggleSelect
  andi. 29,31,480
  dma_tail 7
  immediate_tail 1
.Lwrite_done:
  stream_end

.global SNOpen
SNOpen:
  blr
.global SNClose
SNClose:
  blr

SNHandler:
  save_link 0
  li 0,0x1000
  lis 5,io_base
  stw 0,0x3000(5)
  callback 5
  lwz 5,0(5)
  cmpwi 5,0
  beq .Lack
  mtlr 5
  pending 5
  li 0,1
  stb 0,0(5)
  blrl
.Lack:
  restore_link 0

SNSelect:
  lis 4,io_base
  lwz 3,exi_status(4)
  andi. 3,3,5
  ori 3,3,0xd0
  stw 3,exi_status(4)
  blr
SNDeselect:
  lis 4,io_base
  lwz 3,exi_status(4)
  andi. 3,3,5
  stw 3,exi_status(4)
  blr
SNWiggleSelect:
  lis 4,io_base
  lwz 5,exi_status(4)
  andi. 5,5,5
  stw 5,exi_status(4)
  wait_cycles 6
  ori 5,5,0xd0
  stw 5,exi_status(4)
  blr
SNSync:
  lis 4,io_base
.Lbusy:
  lwz 3,exi_control(4)
  clrlwi. 3,3,31
  bne .Lbusy
  blr

.macro immediate control
  lis 4,io_base
  .if (\control & 4) == 0
    li 3,0
  .endif
  stw 3,exi_data(4)
  li 3,\control
  stw 3,exi_control(4)
  bl SNSync
.endm
SNRead8:
  save_link 4
  immediate 1
  lis 4,io_base
  lwz 3,exi_data(4)
  srwi 3,3,24
  restore_link 4
SNWrite8:
  save_link 4
  slwi 3,3,24
  immediate 5
  restore_link 4
SNRead32:
  save_link 4
  immediate 49
  lis 4,io_base
  lwz 3,exi_data(4)
  restore_link 4
SNWrite32:
  save_link 4
  immediate 53
  addi 1,1,8
  lwz 4,4(1)
  mtlr 4
  blr

# All seven DVD entries save r28..r31, even the parameterless read
# initializer. Their polling protocol matches the stream paths above.
.macro dvd_entry name
  .global \name
\name:
  mflr 0
  stwu 1,-24(1)
  stw 0,28(1)
  stmw 28,8(1)
.endm
.macro dvd_return
  lwz 0,28(1)
  mtlr 0
  lmw 28,8(1)
  addi 1,1,24
  blr
.endm
.macro dvd_next name
  dvd_entry \name
  mr 31,4
  mr 30,3
  handshake SNWiggleSelect
.endm
.macro dvd_dma name, control, async
  dvd_next \name
  dma 29,31,\control
  .if \async
    lwz 3,exi_status(29)
    ori 3,3,12
    stw 3,exi_status(29)
  .else
    bl SNSync
  .endif
  dvd_return
.endm

dvd_entry SNDVDRead_init
  handshake SNSelect
  write_byte 2
  dvd_return

dvd_dma SNDVDReadAsync_next,3,1
dvd_dma SNDVDReadSync_next,3,0

dvd_entry SNDVDWrite_init
  mr 31,3
  handshake SNSelect
  write_header
  dvd_return

dvd_dma SNDVDWriteAsync_next,7,1
dvd_dma SNDVDWriteSync_next,7,0

dvd_next SNDVDWriteNoDMA_next
  immediate_tail 1
  end_transfer
  dvd_return
