// AI-assisted reconstruction from GR8E69; see docs/Targeting.md.
// Every AI object class. Each class has its own header.
#ifndef GAME_AI_TARGETING_H
#define GAME_AI_TARGETING_H
#include "AIMovement.h"
#include "AISplinePath.h"
#include "CAIDoodad.h"
#include "CAIObject.h"
#include "CAIPlayerObject.h"
#include "CAISoldierObject.h"
#include "CAITankObject.h"

enum EGrenadeThrow { GrenadeThrowUnknown = 0 };
int SetUpGrenadeShot(EGrenadeThrow, ISceneNode *);
#endif
