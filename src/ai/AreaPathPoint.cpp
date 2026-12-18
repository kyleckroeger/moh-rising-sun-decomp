// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

extern int g_bInMultiplayerMode;
extern "C" float sqrtf(float);

static inline void SetHeight(CVector3 &v, float z) { v.z = z; }

int CAIAreaPathFinding::StartAStarPathWalk(EAStarDestinationInfo info) {
    locomotion->StopWalkByType((AIOBJECT_PATH_WALK_TYPE)1);
    StopAStarPathWalk();
    if (locomotion->scriptPosition) {
        CVector3 point;
        point.x = locomotion->scriptPosition->x;
        point.y = locomotion->scriptPosition->y;
        SetHeight(point, locomotion->scriptPosition->z);
        locomotion->arbitraryPosition = point;
    }
    locomotion->UpdateArbitraryPoint();
    CVector3 direction;
    direction.Zero();
    CVector3 reverse;
    Subtract(reverse, physics->position, locomotion->arbitraryPosition);
    float length = sqrtf(reverse.LengthSquared());
    if (length != 0.0f)
        reverse *= 1.0f / length;
    if (g_bInMultiplayerMode) {
        if (!SetupBotAStarPathWalk(direction, reverse, true)) {
            locomotion->walkType = 0;
            return 0;
        }
    } else {
        if (!SetupAStarPathWalk(direction, reverse, true, info)) {
            locomotion->walkType = 0;
            return 0;
        }
    }
    locomotion->walkType = 2;
    return 1;
}
