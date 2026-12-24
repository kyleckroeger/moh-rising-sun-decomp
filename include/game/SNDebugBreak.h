// Software breakpoint used after diagnostics in the GR8E69 SN and EAGL
// code. The debugger may resume at the following instruction. The regular
// PowerPC trap encodes differently. See docs/research/sn-io.md.
#ifndef GAME_SN_DEBUG_BREAK_H
#define GAME_SN_DEBUG_BREAK_H

static inline void SNDebugBreak(void) {
    __asm__ volatile (".long 1");
}

#endif
