#ifndef GAME_MOVIE_PLAYER_ALLOC_H
#define GAME_MOVIE_PLAYER_ALLOC_H
#include "MoviePlayer.h"

// The allocator receives the same empty debug name for the subtitle table and player.
static const char rcmpLabel[4] __attribute__((section(".rodata.rcmpLabel"))) = "";
inline void *operator new(unsigned int size, RCMP::RCMP_SYSTEM &system) {
    return system.allocate(rcmpLabel, size, 0, 0, (int)system.field8);
}
#endif
