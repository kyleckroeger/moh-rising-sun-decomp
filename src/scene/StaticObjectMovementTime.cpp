// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"

float CStaticObject::CalculateMovementTime(const CVector3 &velocity, const CVector3 &distance) {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (velocity.x && distance.x)
        x = distance.x / velocity.x;
    if (velocity.y && distance.y)
        y = distance.y / velocity.y;
    if (velocity.z && distance.z)
        z = distance.z / velocity.z;
    float t = ((!(x >= y) && x > 0.0f) || !y) ? x : y;
    return ((!(t >= z) && t > 0.0f) || !z) ? t : z;
}
