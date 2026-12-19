// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "CVector3.h"
#include "ScriptBuiltins.h"
#include "SceneNode.h"

extern "C" int printf(const char *, ...);
extern "C" float sqrtf(float);

static inline CVector3 Difference(const CVector3 &a, const CVector3 &b) {
    return CVector3(a.x - b.x, a.y - b.y, a.z - b.z);
}

void BIFunc_GetSpeedRelativeToPlayer(int **stack, void *object) {
    ISceneNode *node = (ISceneNode *)((ISceneNode *)object)->AsStaticObject();
    float value = 0.0f;
    if (node) {
        CVector3 velocity = node->GetWorldLinearVelocity();
        CVector3 player;
        player = ((ISceneNode *)g_scene.GetPlayer(0))->GetWorldLinearVelocity();
        CVector3 diff = Difference(velocity, player);
        value = sqrtf(diff.LengthSquared());
    } else {
        printf("Non static object calling GetSpeedRelativeToPlayer()! \n");
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}
