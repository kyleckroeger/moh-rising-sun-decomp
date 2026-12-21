// AI-assisted partial reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "AIBot.h"

int CBotObject::CoverPointHasVisibility(const CVector3 &position) {
    CVector3 target(cover.positions[3]);
    CVector3 origin(position);
    CVector3 height;
    height.x = 0.0f;
    height.y = 0.0f;
    height.z = 1.0f;
    target -= cover.positions[2];
    target.Set(-target.y, target.x, target.z);
    target += origin;
    target += height;
    origin += height;
    return IsPointVisible(&origin, &target);
}
#endif
