# The structure and field order follow the project's 32-bit Newlib
# declarations in include/newlib/sys/reent.h. Pointers are native
# relocations, including references to streams inside the same object.
.section .rodata.pool_802bfeb0,"a",@progbits
.globl pool_802bfeb0
.type pool_802bfeb0,@object
pool_802bfeb0:
    .asciz "C"
    .balign 4
.size pool_802bfeb0,.-pool_802bfeb0

.section .data.impure_data,"aw",@progbits
.globl impure_data
.type impure_data,@object
impure_data:
    .long 0
    .set .Lfile_size, 96
    .irp index,0,1,2
        .long impure_data + (.Lfiles - impure_data) + \index * .Lfile_size
    .endr
    .long 0
    .zero 25
    .balign 4
    .long 0
    .long pool_802bfeb0
    .zero 8 * 4
    .long 1               # initial random seed
    .zero 484 - (. - impure_data)
.Lfiles:
    .zero 3 * .Lfile_size
.size impure_data,.-impure_data

.section .sdata._impure_ptr,"aw",@progbits
.globl _impure_ptr
.type _impure_ptr,@object
_impure_ptr:
    .long impure_data
.size _impure_ptr,.-_impure_ptr
