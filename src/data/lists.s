# GR8E69 SN runtime list boundaries. The 134 intervening .ctors entries
# are emitted by their original initialization units.
.section .ctors.ctor_count,"aw",@progbits
.globl ctor_count
.type ctor_count,@object
ctor_count:
    .long -1
.size ctor_count, . - ctor_count

.section .ctors.ctor_end,"aw",@progbits
.globl ctor_end
.type ctor_end,@object
ctor_end:
    .long 0
.size ctor_end, . - ctor_end

.section .dtors.dtor_list,"a",@progbits
.globl dtor_list
.type dtor_list,@object
dtor_list:
    .long -1, 0
.size dtor_list, . - dtor_list
