// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifndef GAME_EAGL_FRAME_CYCLES_H
#define GAME_EAGL_FRAME_CYCLES_H
// GR8E69 samples the low half of the PowerPC time base and converts ticks
// to CPU cycles. The unsigned product and elapsed differences wrap at 32 bits.
namespace EAGLInternal {
inline unsigned int FrameCycles() {
    unsigned int ticks;
    __asm__ volatile ("mftb %0" : "=r"(ticks));
    return ticks * 12u;
}
}
#endif
