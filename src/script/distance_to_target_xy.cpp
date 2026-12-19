// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#if defined(DECOMP_COMPARE)
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "AITargeting.h"

void BIFunc_AIGetDistanceToTargetXY(int **stack, void *object) {
    CAIFilterObject *filter = ((ISceneNode *)object)->GetAIDoodad()->filter;
    CAITarget target;
    CAIObject *ai = filter->object;
    target = ai->targeting.target;
    float value = ai->GetDistanceSquaredXYReal(target);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}
#endif
