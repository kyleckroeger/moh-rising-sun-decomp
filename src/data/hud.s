# AI-assisted GR8E69 input defaults.
.macro start_table label
    .section .data.\label,"aw",@progbits
    .globl \label
    .type \label,@object
\label:
.endm

.macro finish_table label
    .size \label,.-\label
.endm

# KEYMAP is a pair of unsigned halfwords. Each map has 40 bindings,
# a terminator and space for 23 more entries. The four player maps
# have the same initial values as the shared map.
.macro keymap
    .short 0,0x0d00
    .short 6,18, 7,17, 8,15, 9,16
    .short 10,0x0800, 11,0x0200, 12,0x0100, 13,1
    .short 14,0x0100, 15,0, 16,16, 17,15
    .short 18,0x0400, 19,1, 20,0xffff, 21,0xffff, 22,16
    .short 112,0x1000, 113,2, 114,8, 115,4, 116,1, 117,2
    .short 118,0x0200, 119,0x0100, 120,0x0400, 121,0x0800
    .short 122,0x0040, 123,0x0020
    .short 124,0xffff, 125,0xffff, 126,0xffff, 127,0xffff
    .short 128,16, 129,17, 130,18, 131,15, 132,16, 133,20
    .short 0xffff,0xffff
    .zero (64-41)*4
.endm

start_table g_keymap
    keymap
finish_table g_keymap
start_table g_config_keymap
    .rept 4
        keymap
    .endr
finish_table g_config_keymap
