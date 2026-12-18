#ifndef GAME_OFFSET_PTR_H
#define GAME_OFFSET_PTR_H

// Preserve null offsets when relocating 32-bit pointers. See docs/BPD.md.
template <class T> void offsetPtr(T *&, int);
#endif
