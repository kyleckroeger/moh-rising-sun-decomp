#ifndef GAME_OFFSET_PTR_H
#define GAME_OFFSET_PTR_H

// Rebase a 32-bit pointer that a file stores as an offset. A null offset stays null. See docs/BPD.md.
template <class T> void offsetPtr(T *&pointer, int base) {
    if (pointer)
        pointer = (T *)((int)pointer + base);
}
#endif
