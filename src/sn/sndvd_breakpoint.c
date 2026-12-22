// AI-assisted reconstruction of the GameCube DVD data breakpoint. See docs/research/sn-io.md.
typedef unsigned int u32;

static inline void SetDataBreakpoint(u32 address) {
    // Load the data breakpoint operand from its stack slot before writing DABR.
    __asm__ volatile ("lwz 3,%0\n\tmtspr 1013,3\n\tisync"
                      : : "m"(address) : "r3", "memory");
}

static void DisDvdBP(void) {
    SetDataBreakpoint(0);
}

static void EnaDvdBP(void) {
    // Watch writes to the disc interface control register.
    SetDataBreakpoint(0xcc00601c | 2);
}
