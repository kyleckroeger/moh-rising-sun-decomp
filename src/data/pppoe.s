# AI-assisted GR8E69 initial state for IPPPPoE.c's local Conf.
# The member names are corroborated by Cuyler36/dolsocketlibrary
# at e02356692695e64429dd70dc421a4a71a493e9c8, IPPPPoE.c and
# IPPPPoE.h. See docs/Network.md and src/dolphin/NETWORK_NOTICE.
.section .data.pppoe_conf,"aw",@progbits
.globl pppoe_conf
.type pppoe_conf,@object
pppoe_conf:
    .byte 0,0                        # Code and alignment
    .short 0xffff,0xffff             # Session and last session
    .zero 0x628-6
.size pppoe_conf,.-pppoe_conf
