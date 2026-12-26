#ifndef GAME_MOVIE_PLAYER_ALLOC_H
#define GAME_MOVIE_PLAYER_ALLOC_H
#include "Rcmp.h"
#include "MoviePlayer.h"

// The allocator receives the same empty debug name for the subtitle table and player.
inline void *operator new(unsigned int size, RCMP::RCMP_SYSTEM &system) {
    return system.allocate("", size, 0, 0, (int)system.field8);
}
#endif
