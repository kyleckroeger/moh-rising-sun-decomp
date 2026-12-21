// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

extern "C" float sqrtf(float);
int StealthLook2(short, const CVector3 &, const CVector3 &, CVector3 &);

static inline void OffsetTarget(const CVector3 &origin, const CVector3 &offset, CVector3 &target) {
    target.x = origin.x + offset.x;
    target.y = origin.y + offset.y;
    target.z = origin.z + offset.z;
}

void CBotObject::StealthLook() {
    static int bStealthLookTest = 1;
    static float LookDist = 25.0f;
    if (!bStealthLookTest)
        return;
    if (fireBlockState != BotStateGoto && fireBlockState != BotStateRetreat && fireBlockState != BotStateChase)
        return;
    if (!lookAlongPath || aiObject->areaPathFinding.walkPending)
        return;

    CVector3 look, origin, direction;
    ((ISceneNode *)this)->GetPosition(origin);
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    if (!node)
        return;
    int index = AIPathFinding::GetIndexByPathNode(node);
    direction.x = moveTarget.x - origin.x;
    direction.y = moveTarget.y - origin.y;
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (length != 0.0f)
        direction *= 1.0f / length;
    if (StealthLook2(index, direction, origin, look)) {
        CVector3 target;
        look *= LookDist;
        OffsetTarget(origin, look, target);
        SetLookTarget(target);
    }
}
