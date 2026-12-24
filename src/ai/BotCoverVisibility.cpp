// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

int CBotObject::CoverPointHasVisibility(const CVector3 &position) {
    CVector3 target(cover.positions[3]);
    CVector3 origin(position);
    CVector3 height;
    CVector3 &up = height;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 1.0f;
    target -= cover.positions[2];
    const CVector3 &offset = target;
    target.Set(-target.y, target.x, offset.z);
    target += origin;
    target += height;
    origin += height;
    return IsPointVisible(&origin, &target);
}
