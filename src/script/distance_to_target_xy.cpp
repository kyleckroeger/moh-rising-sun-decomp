// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "AITargeting.h"

// Inferred inline helper: copies the current target, then measures to the copy.
static inline float DistanceToTargetXY(CAIFilterObject *filter) {
    CAITarget target;
    CAIObject *ai = filter->object;
    target = ai->targeting.target;
    return ai->GetDistanceSquaredXYReal(target);
}

void BIFunc_AIGetDistanceToTargetXY(int **stack, void *object) {
    float value = DistanceToTargetXY(((ISceneNode *)object)->GetAIDoodad()->filter);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}
