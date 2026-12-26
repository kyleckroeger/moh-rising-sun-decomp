// AI-assisted reconstruction from GR8E69. What the level loop resets when a level restarts. See docs/GameLoop.md.
#ifndef GAME_LEVEL_PLAYER_H
#define GAME_LEVEL_PLAYER_H
#include "GameSettings.h"
#include "PlayerObject.h"

// Only these words are cleared for each node in Gameloop_Restart.
struct NodeLinks {
    unsigned char unknown_0[24];
    int field18, field1c;
    void ResetLinks() { field18 = 0; field1c = 0; }
};
static inline void ResetNodeLinks(ISceneNode *node) { ((NodeLinks *)node)->ResetLinks(); }

extern BSGO_Player g_BSGOPlayer;
#endif
