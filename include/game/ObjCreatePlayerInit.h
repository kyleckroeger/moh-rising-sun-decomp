// Inline constructor of the player's script object. The player constructor and the start-up of
// g_BSGOPlayer both expand it. It is apart from ObjCreatePlayer.h because the destructor unit
// implements that header and would emit a copy the original does not have.
#ifndef GAME_OBJ_CREATE_PLAYER_INIT_H
#define GAME_OBJ_CREATE_PLAYER_INIT_H
#include "ObjCreatePlayer.h"
inline BSGO_Player::BSGO_Player() : sceneNode(0) {}
#endif
