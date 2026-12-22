# Gekko skin-matrix pipeline. The direct caller is eagl_skin_upload.s.
# r3 points at the current record, r5 at the palette, r6 at the transform,
# r14 at the FIFO command table. Preserve the record counter in CTR.
# f0..f7 contain four matrix rows in pairs, with the first two output rows
# in f14:f15 and f20:f21. Use a separate accumulator for the last row.

.macro matrixOffset word
  rlwinm \word,\word,6,18,25
.endm

.macro accumulate dest,input,coefficient
  ps_madds0 \dest,\input,\coefficient,\dest
.endm

.macro thirdBone row
  psq_l 22,16*\row(9),0,0
  psq_l 24,16*\row+8(9),0,0
.endm

# Fetch the third column of the transform as the first two rows finish.
# The FIFO writes overlap the computation of the last row. Return three
# pairs of registers and the starting index for the normal matrix upload.
.macro sendPosition
  lwz 12,4(14)
  lwz 4,0(14)
  lfs 10,8(6)
  accumulate 14,6,13
  mulli 11,10,12
  lfs 11,24(6)
  accumulate 20,6,19
  lfs 12,40(6)
  accumulate 15,7,13
  accumulate 21,7,19
  stw 12,0(4)
  stb 11,0(4)
  psq_st 14,0(4),0,0
  ps_muls0 22,0,10
  ps_muls0 23,1,10
  psq_st 15,0(4),0,0
  lfs 13,56(6)
  accumulate 22,2,11
  accumulate 23,3,11
  psq_st 20,0(4),0,0
  accumulate 22,4,12
  accumulate 23,5,12
  mulli 11,10,9
  accumulate 22,6,13
  accumulate 23,7,13
  .irp half,21,22,23
    psq_st \half,0(4),0,0
  .endr
  blr
.endm

.text
.global SkinGenerateMatrices
SkinGenerateMatrices:
  fsub 0,0,0
  lfs 31,0(3)
  lfs 30,4(3)
  lfs 29,8(3)
  fcmpu 1,30,0
  lwz 11,0(3)
  beq 1,.Lsingle

  # Palette offsets are the low byte of each weight shifted by six.
  lwz 12,4(3)
  lwz 4,8(3)
  .irp word,11,12,4
    matrixOffset \word
  .endr
  add 7,5,11
  add 8,5,12
  add 9,5,4

  # Blend row zero and start loading the transform from r6.
  psq_l 8,0(7),0,0
  psq_l 9,8(7),0,0
  lfs 10,0(6)
  ps_muls0 0,8,31
  psq_l 22,0(8),0,0
  psq_l 23,8(8),0,0
  ps_muls0 1,9,31
  accumulate 0,22,30
  lfs 11,16(6)
  thirdBone 0
  accumulate 1,23,30
  accumulate 0,22,29
  lfs 12,32(6)
  accumulate 1,24,29

  # Interleave each row blend with the product for the preceding row.
  psq_l 8,16(7),0,0
  ps_muls0 14,0,10
  psq_l 9,24(7),0,0
  ps_muls0 2,8,31
  lfs 13,48(6)
  ps_muls0 3,9,31
  lfs 16,4(6)
  ps_muls0 15,1,10
  psq_l 22,16(8),0,0
  ps_muls0 20,0,16
  psq_l 23,24(8),0,0
  ps_muls0 21,1,16
  lfs 17,20(6)
  accumulate 2,22,30
  lfs 18,36(6)
  accumulate 3,23,30
  thirdBone 1
  accumulate 2,22,29
  lfs 19,52(6)
  accumulate 3,24,29

  psq_l 8,32(7),0,0
  accumulate 14,2,11
  psq_l 9,40(7),0,0
  ps_muls0 4,8,31
  accumulate 20,2,17
  ps_muls0 5,9,31
  psq_l 22,32(8),0,0
  accumulate 15,3,11
  psq_l 23,40(8),0,0
  accumulate 21,3,17
  accumulate 4,22,30
  accumulate 5,23,30
  thirdBone 2
  accumulate 4,22,29
  accumulate 5,24,29

  psq_l 8,48(7),0,0
  accumulate 14,4,12
  psq_l 9,56(7),0,0
  ps_muls0 6,8,31
  accumulate 15,5,12
  ps_muls0 7,9,31
  psq_l 22,48(8),0,0
  accumulate 20,4,18
  psq_l 23,56(8),0,0
  accumulate 6,22,30
  accumulate 21,5,18
  accumulate 7,23,30
  thirdBone 3
  accumulate 6,22,29
  accumulate 7,24,29
  sendPosition

.Lsingle:
  # The second weight is zero. Use the first matrix directly.
  matrixOffset 11
  add 7,5,11
  psq_l 0,0(7),0,0
  psq_l 1,8(7),0,0
  lfs 10,0(6)
  lfs 11,16(6)
  lfs 12,32(6)
  psq_l 2,16(7),0,0
  ps_muls0 14,0,10
  ps_muls0 15,1,10
  psq_l 3,24(7),0,0
  lfs 13,48(6)
  lfs 16,4(6)
  ps_muls0 20,0,16
  ps_muls0 21,1,16
  lfs 17,20(6)
  lfs 18,36(6)
  lfs 19,52(6)
  accumulate 14,2,11
  psq_l 4,32(7),0,0
  psq_l 5,40(7),0,0
  accumulate 15,3,11
  accumulate 20,2,17
  accumulate 21,3,17
  psq_l 6,48(7),0,0
  accumulate 14,4,12
  psq_l 7,56(7),0,0
  accumulate 15,5,12
  accumulate 20,4,18
  accumulate 21,5,18
  sendPosition
