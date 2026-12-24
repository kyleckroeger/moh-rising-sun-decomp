# AI-assisted GR8E69 gameplay defaults.
.macro begin_table label
    .section .data.\label,"aw",@progbits
    .globl \label
    .type \label,@object
\label:
.endm

.macro result_mask name, indices:vararg
    .set \name, 0
    .ifnb \indices
        .irp i, \indices
            .set \name, (\name | (1 << \i))
        .endr
    .endif
.endm

# CollisionTableEntry(a,b) reads row max(a,b), column min(a,b).
# Give the nonzero columns for each response. All other pairs yield 0.
.macro collision_row id, ones="", twos="", threes=""
    .if (. - g_theCollisionTable) != (\id * (\id+1) / 2)
        .error "collision rows must be in ID order"
    .endif
    result_mask .Lones, \ones
    result_mask .Ltwos, \twos
    result_mask .Lthrees, \threes
    .set .Llow, .Lones | .Lthrees
    .set .Lhigh, .Ltwos | .Lthrees
    .rept \id+1
        .byte (.Llow & 1) | ((.Lhigh & 1) << 1)
        .set .Llow, .Llow >> 1
        .set .Lhigh, .Lhigh >> 1
    .endr
    .if .Llow | .Lhigh
        .error "collision column outside row"
    .endif
.endm

begin_table g_theCollisionTable
    collision_row 0
    collision_row 1, "0 1"
    collision_row 2, "", "0 2", "1"
    collision_row 3, "0 2"
    collision_row 4, "0 1"
    collision_row 5, "3 4", "0 2 5", "1"
    collision_row 6, "0 2"
    collision_row 7, "4 6", "0 2 5 7", "1"
    collision_row 8, "4 6"
    collision_row 9, "0 2 9"
    collision_row 10, "0 1"
    collision_row 11, "0 2"
    collision_row 12, "3 9"
    collision_row 13, "3 6 9 11", "0 2 5 7 13", "1"
    collision_row 14, "1"
    collision_row 15, "1 9 10 11"
    collision_row 16, "3 4 6 9 10 11"
    collision_row 17, "1"
    collision_row 18, "0 3 4 6 9 11"
    collision_row 19, "1 3 9"
    collision_row 20, "0"
    collision_row 21, "4 10"
    collision_row 22, "4 10 11"
    collision_row 23, "1 3 4 6 9 10 11", "2 5 7 13"
    collision_row 24, "0 1 3 4 5 6 9 10 11", "", "2 13"
    collision_row 25, "", "0"
    collision_row 26, "1"
    collision_row 27, "4 10"
    collision_row 28, "3"
    collision_row 29, "3 9"
    collision_row 30, "0"
    .irp odd, 31,33,35,37,39,41,43
        collision_row \odd, "0 1 4 10 14 22", "3 9"
        collision_row (\odd+1), "0 8 22 29"
    .endr
.size g_theCollisionTable,.-g_theCollisionTable

# Bot_Object.cpp. Samples are spaced by 0.2 from zero through four.
begin_table Aim_Response
    .float 0.0, 1.000, 0.2, 0.906, 0.4, 0.772, 0.6, 0.480, 0.8, 0.171
    .float 1.0,-0.184, 1.2,-0.394, 1.4,-0.500, 1.6,-0.353, 1.8,-0.200
    .float 2.0, 0.000, 2.2, 0.119, 2.4, 0.000, 2.6,-0.100, 2.8, 0.000
    .float 3.0, 0.084, 3.2, 0.000, 3.4,-0.100, 3.6, 0.000, 3.8, 0.072
    .float 4.0,-0.044
.size Aim_Response,.-Aim_Response

# BPDLight records have no initial positional offset. The final word
# has not been given a type in the corresponding BPD storage view.
.macro default_light kind, y, z, grey
    .long \kind
    .float 0,0,0
    .float 0,\y,\z
    .float \grey,\grey,\grey
    .float 1
    .zero 4
.endm
begin_table g_DefaultLights
    default_light 1,0,0,16
    default_light 2,0,0,0
    default_light 2,0,1,64
    default_light 2,1,0,128
.size g_DefaultLights,.-g_DefaultLights

# The two handlers use the same cheat and team columns. Each bot
# menu skin number is one higher than its online-options counterpart.
.macro skin_locks handler, base
    begin_table \handler\()_skinLock
    .long 12, 14+\base, 0
    .long 13,  5+\base, 0
    .long 14,  3+\base, 0
    .long 15, 12+\base, 0
    .long 16,  6+\base, 1
    .long 18,  9+\base, 0
    .long 19,  8+\base, 0
    .long 20,  1+\base, 1
    .long 31,  2+\base, 0
    .size \handler\()_skinLock,.-\handler\()_skinLock
    begin_table \handler\()_NumLockSkins
    .long 9
    .size \handler\()_NumLockSkins,.-\handler\()_NumLockSkins
.endm
skin_locks handlerMPBots, 1
skin_locks handlerOnlineOptions, 0

# The first matching pad entry wins. Keep the second occurrence of 120.
.macro pad key, mask
    .short 0,\key
    .long \mask
.endm
begin_table padFlags
    pad 114,0x001
    pad 115,0x002
    pad 116,0x004
    pad 117,0x008
    pad 118,0x020
    pad 120,0x400
    pad 119,0x010
    pad 120,0x200
    pad 126,0x010
.size padFlags,.-padFlags

# SAnalogEquivalence pairs an analog identifier with its digital mask.
begin_table analogEquivalence
    .short 10,0x0800, 8,0x0200, 9,0x0400, 7,0x0100
    .short  0,0x0040, 1,0x0020, 6,0x0010,13,0x0001, 14,0x0002
.size analogEquivalence,.-analogEquivalence

# MemoryPoolManager::NewBlockByIdxAux reads a block size by free list index.
begin_table _Q28EAGLAnim17MemoryPoolManager.gFreeListSize
    .short 20,24,20,28,44,20,160,32,128,92
    .short 36,36,36,36,28,28,20
    .short 48,64,48,48,48,24,24,24
.size _Q28EAGLAnim17MemoryPoolManager.gFreeListSize,.-_Q28EAGLAnim17MemoryPoolManager.gFreeListSize
