// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "AIFilterGlobal.h"
#include "CVector3.h"

void FixTeleportLocation(CVector3 &point) {
    CVector3 below(point);
    CVector3 *b = &below;
    b->z -= 100.0f;
    float distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(point, below, 0, 100.0f);
    if (distance != -1.0f)
        point.z = point.z - distance + 0.5f;
}
