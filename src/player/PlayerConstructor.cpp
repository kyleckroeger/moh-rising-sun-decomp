// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#define GAME_PLAYER_CONSTRUCTOR
#include "profile.h"
#include <map>
#include "PlayerObject.h"
#include "ObjCreatePlayerInit.h"

CPlayerObject::CPlayerObject() : constraints(this), flashSprite(0), mountedCrosshair(0) {
    flags.mmgRotateWithMech = 0;
    thrownWeapon = 0;
    mmgBase = 0;
    lookatTrigger = 0;
    flags.mmgFreeDown = 0;
    lookatAngle = 0.0f;
    lookatValue = 0.0f;
    field_d48 = 0;
}
