// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#ifndef GAME_EAGL_FRAME_CYCLES_H
#define GAME_EAGL_FRAME_CYCLES_H
// The original reads the low time base inline. The SDK routine performs the
// same read out of line. Its call overhead keeps these units comparison-only.
extern "C" unsigned int OSGetTick();
namespace EAGLInternal {
inline unsigned int FrameCycles() { return OSGetTick() * 12u; }
}
#endif
