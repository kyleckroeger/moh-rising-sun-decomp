// The console's low memory as far as the game's own code reads it. OS_BUS_CLOCK of dolphin/os.h is the same word, but its
// macro makes one absolute address, and the original loads the base and reads at an offset. Names are inferred.
#ifndef GAME_OS_LOW_MEM_H
#define GAME_OS_LOW_MEM_H
struct OSLOWMEM {
    unsigned char unknown00[0xf8];
    unsigned int busclock; // +0xf8; __OSBusClock. A timer tick is four bus cycles.
};
#endif
