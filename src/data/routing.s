# Mixer routing for one through six channels. Slots are numbered from
# one in remap(). A zero marks an unused slot. The last output in a
# six-channel layout has a dedicated input except in the mono case.
# Layouts are inferred from the two indexing schemes and checked together.
.macro route inputs, outputs, slot
    .set .Ldest, \slot
    .if (\inputs > \outputs) || (\slot > \inputs)
        .set .Ldest, 0
    .elseif (\inputs == 2) && (\slot == 2)
        .if \outputs > 4
            .set .Ldest, 4
        .elseif \outputs > 2
            .set .Ldest, 3
        .endif
    .elseif (\inputs == 3) && (\outputs == 4) && (\slot == 2)
        .set .Ldest, 0
    .elseif (\inputs == 3) && (\outputs > 4)
        .if \slot == 3
            .set .Ldest, 4
        .else
            .set .Ldest, 3 - \slot
        .endif
    .elseif (\inputs == 4) && (\outputs > 4) && (\slot > 1)
        .set .Ldest, \slot + 1
    .endif
.endm

.section .data.mapchannel,"aw",@progbits
.globl mapchannel
.type mapchannel,@object
mapchannel:
    .irp inputs,1,2,3,4,5,6
        .irp outputs,1,2,3,4,5,6
            .irp slot,1,2,3,4,5,6
                route \inputs, \outputs, \slot
                .byte .Ldest
            .endr
        .endr
    .endr
.size mapchannel,.-mapchannel

# SNDMIXI_modlapifxadd processes each active destination once. Copy to
# the unused slots following it until the next active destination.
# Here destinations are zero-based and unused entries are -1.
.macro copies inputs, outputs
    .set .Lactive, 0
    .irp slot,1,2,3,4,5,6
        route \inputs, \outputs, \slot
        .if .Ldest
            .set .Lactive, .Lactive | (1 << (.Ldest - 1))
        .endif
    .endr
    .set .Llimit, \outputs
    .if (\outputs == 6) && (\inputs > 1)
        .set .Llimit, 5
    .endif
    .irp src,0,1,2,3,4,5
        .set .Lcount, 0
        .set .Lcopy, .Lactive & (1 << \src)
        .irp dst,1,2,3,4,5
            .if (.Lcopy != 0) && (\dst > \src) && (\dst < .Llimit)
                .if .Lactive & (1 << \dst)
                    .set .Lcopy, 0
                .else
                    .byte \dst
                    .set .Lcount, .Lcount + 1
                .endif
            .endif
        .endr
        .fill 6 - .Lcount, 1, -1
    .endr
.endm

.section .data.tablecopyto,"aw",@progbits
.globl tablecopyto
.type tablecopyto,@object
tablecopyto:
    .irp inputs,1,2,3,4,5,6
        .irp outputs,1,2,3,4,5,6
            copies \inputs, \outputs
        .endr
    .endr
.size tablecopyto,.-tablecopyto
