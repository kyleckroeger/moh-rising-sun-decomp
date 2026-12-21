// AI-assisted construction view. The later fields are shared with the gameplay
// view in CameraShake.h. See docs/research/animation-render-tails.md.
#ifndef GAME_ANIMATED_PLAYER_CONSTRUCTION_H
#define GAME_ANIMATED_PLAYER_CONSTRUCTION_H
#pragma interface
#include "SoldierConstruction.h"

class CAnimatedPlayer : public CSoldierObject {
  public:
    CAnimatedPlayer();
    virtual ~CAnimatedPlayer();
    virtual float GetValue(const char *);
    unsigned char unknown_1604[0x1610 - sizeof(CSoldierObject)];
    CPlayerObject *player;
    float flocoHeading, flocoRate;
    int flocoCount;
    ActorTransform transform_1620; // field_1620 in CameraShake.h.
};
#endif
