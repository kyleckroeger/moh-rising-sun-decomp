// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
// What an AimModifier asks for its target; CSoldierObject's nested clients implement it, and the names are their methods'.
// A header of its own because no file of the original kept this class's own table.
#ifndef GAME_AIM_MODIFIER_CLIENT_H
#define GAME_AIM_MODIFIER_CLIENT_H
#pragma interface
#include "AimModifier.h"

class EALA::Character::AimModifier::Client {
  public:
    virtual void GetTMLocalToWorld(EAGL::Transform &) const = 0;
    virtual void GetTarget(COORD3 &) const = 0;
};
#endif
