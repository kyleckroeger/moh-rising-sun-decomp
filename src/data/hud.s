# AI-assisted GR8E69 HUD geometry and input defaults.
.macro start_table label
    .section .data.\label,"aw",@progbits
    .globl \label
    .type \label,@object
\label:
.endm

.macro finish_table label
    .size \label,.-\label
.endm

# _spritepolyvert stores two texture coordinates, XYZ and RGBA.
.macro vertex u, v, x, y
    .float \u,\v, \x,\y,0
    .byte 128,128,128,255
.endm

.macro rectangle left, top, right, bottom
    vertex 0,0, \left,\top
    vertex 1,0, \right,\top
    vertex 1,1, \right,\bottom
    vertex 0,1, \left,\bottom
.endm

.macro quad label, left, top, right, bottom
    start_table \label
    rectangle \left,\top,\right,\bottom
    finish_table \label
.endm

start_table LetterBoxVerts
    rectangle 0,0,640,83
    rectangle 0,364,640,448
finish_table LetterBoxVerts

# Compass and hit triangles share a 128-pixel square around (72,384).
# Spell out each textured point once and walk the perimeter clockwise.
.macro dial_center
    vertex 0.5,0.5, 72,384
.endm
.macro dial_n
    vertex 0.5,0, 72,320
.endm
.macro dial_ne
    vertex 1,0, 136,320
.endm
.macro dial_e
    vertex 1,0.5, 136,384
.endm
.macro dial_se
    vertex 1,1, 136,448
.endm
.macro dial_s
    vertex 0.5,1, 72,448
.endm
.macro dial_sw
    vertex 0,1, 8,448
.endm
.macro dial_w
    vertex 0,0.5, 8,384
.endm
.macro dial_nw
    vertex 0,0, 8,320
.endm

.macro triangle from, to
    dial_center
    dial_\from
    dial_\to
.endm

start_table CompassVerts
    triangle n,ne
    triangle ne,e
    triangle e,se
    triangle se,s
    triangle s,sw
    triangle sw,w
    triangle w,nw
    triangle nw,n
finish_table CompassVerts

quad standardCenteredVerts, -0.5,-0.5,0.5,0.5
quad standardTopLeftVerts, 0,0,1,1
quad DotSpriteVerts, -4,-4,4,4
quad AmmoSpriteVerts, 506,380,554,428
quad GrenadeSpriteVerts, 360,380,408,428

start_table HitSpriteVerts
    triangle nw,ne
    triangle ne,se
    triangle se,sw
    triangle sw,nw
finish_table HitSpriteVerts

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
