# AI-assisted reconstruction for GR8E69. See docs/Script.md and docs/FlexProp.md.
# The reflected CRC-32 table. GetStringCRC indexes it using the low eight bits of the accumulator.
.section .rodata.crcTable,"a",@progbits
.balign 4
.globl crcTable
.type crcTable,@object
crcTable:
    .set .Lindex, 0
    .rept 256
        .set .Lcrc, .Lindex
        .rept 8
            .if .Lcrc & 1
                .set .Lcrc, (.Lcrc >> 1) ^ 0xedb88320
            .else
                .set .Lcrc, .Lcrc >> 1
            .endif
        .endr
        .long .Lcrc
        .set .Lindex, .Lindex + 1
    .endr
.size crcTable, . - crcTable

# CGcDevice::Reset copies 181 records with the CInputEvent layout in Shell.h.
# Only flags and deadZone have nonzero initial values.
.macro events count, flags, deadZone=0
    .rept \count
        .byte \flags, \deadZone
        .short 0
        .long 0, 0
    .endr
.endm

.section .data.masterEventTable,"aw",@progbits
.balign 4
.globl masterEventTable
.type masterEventTable,@object
masterEventTable:
    events 1, 0x12       # 0
    events 5, 0x02       # 1..5
    events 2, 0x05, 2    # 6..7
    events 2, 0x0d, 2    # 8..9
    events 3, 0x02       # 10..12
    events 1, 0x01       # 13
    events 1, 0x02       # 14
    events 1, 0x01       # 15
    events 2, 0x05, 2    # 16..17
    events 3, 0x02       # 18..20
    events 2, 0x00       # 21..22
    events 6, 0x0d, 2    # 23..28
    events 10, 0x02      # 29..38
    events 12, 0x01, 2   # 39..50
    events 1, 0x02       # 51
    events 3, 0x00       # 52..54
    events 30, 0x02      # 55..84
    events 6, 0x05       # 85..90
    events 9, 0x02       # 91..99
    events 1, 0x00       # 100
    events 28, 0x02      # 101..128
    events 5, 0x05, 2    # 129..133
    events 8, 0x02       # 134..141
    events 4, 0x05, 2    # 142..145
    events 1, 0x02       # 146
    events 3, 0x00       # 147..149
    events 1, 0x02       # 150
    events 2, 0x01       # 151..152
    events 5, 0x02       # 153..157
    events 2, 0x01, 2    # 158..159
    events 7, 0x02       # 160..166
    events 1, 0x01, 2    # 167
    events 10, 0x02      # 168..177
    events 3, 0x00       # 178..180
.size masterEventTable, . - masterEventTable
