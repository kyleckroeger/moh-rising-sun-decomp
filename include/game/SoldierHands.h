// AI-assisted reconstruction from GR8E69. CSoldierObject's inline for the item in the right hand.
#ifndef GAME_SOLDIER_HANDS_H
#define GAME_SOLDIER_HANDS_H
#include "SceneObjects.h"

// Inlined by the player's and the bots' mounted-gun code, which hide the held weapon while the gun is in use.
// The name is inferred.
inline void ShowRightHandItem(CSoldierObject *soldier, int show) {
    soldier->attachSlots[soldier->GetAttachPoint("rt_hand")].active = show;
}

#endif
