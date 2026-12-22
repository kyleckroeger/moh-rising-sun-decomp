# Paired-single matrix upload protocol.
# The inner call preserves the record pointer and CTR and returns live rows.
# r3 records, r4 count, r5 bone palette, r6 transform. Each record is 16 bytes.
# f14..15, f20..23 carry the three output rows. f31, f30, f29 hold the weights.

.set vector_frame, 124
.set saved_lr, vector_frame + 4
.set saved_table, vector_frame - 4
.macro retain_floats op
  .set slot,8
  .irp f,14,15,16,17,18,19,20,21,22,23,24,31,30,29
    \op \f,slot(1)
    .set slot,slot+8
  .endr
.endm
.macro normal_row xy,z
  psq_st \xy,0(4),0,0
  stfs \z,0(4)
.endm

.text
.global SkinGeneratePosAndNormalMatrices
SkinGeneratePosAndNormalMatrices:
  mflr 0
  stw 0,4(1)
  stwu 1,-vector_frame(1)
  retain_floats stfd
  stw 14,saved_table(1)
  lis 14,skin_constants@ha
  addi 14,14,skin_constants@l
  li 10,0
  mtctr 4
.Lrecord:
  bl SkinGenerateMatrices
  # The inner routine sent the 3x4 position matrix. It leaves the FIFO in r4
  # and the normal destination offset (9 times the record index) in r11.
  lwz 12,8(14)
  stw 12,0(4)
  stb 11,0(4)
  normal_row 14,15
  normal_row 20,21
  normal_row 22,23
  addi 3,3,16
  addi 10,10,1
  bdnz .Lrecord

  lwz 0,saved_lr(1)
  mtlr 0
  retain_floats lfd
  lwz 14,saved_table(1)
  addi 1,1,vector_frame
  blr
