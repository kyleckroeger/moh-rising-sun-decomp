// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

extern "C" float sqrtf(float);

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline void Reverse(CVector3 &result, const CVector3 &v) {
    result.x = -v.x;
    result.y = -v.y;
    result.z = -v.z;
}

bool CAIAreaPathFinding::SetupAStarPathWalkForPatrol(const CVector3 &point) {
    StopAStarPathWalk();
    locomotion->SetArbitraryWalkMPType((EMovePointType)9);
    locomotion->arbitraryPosition = point;
    locomotion->UpdateArbitraryPoint();
    CVector3 direction;
    Subtract(direction, locomotion->arbitraryPosition, physics->position);
    float length = sqrtf(direction.LengthSquared());
    if (length != 0.0f)
        direction *= 1.0f / length;
    CVector3 reverse;
    Reverse(reverse, direction);
    if (!SetupAStarPathWalk(direction, reverse, true, AStarDestinationUnknown))
        return false;
    return true;
}
