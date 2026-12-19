// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#if defined(DECOMP_COMPARE)
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "AITargeting.h"

void BIFunc_SetAccuracy(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int level = *(*stack - (count - 1));
    if (object) {
        CAIObject *ai = ((ISceneNode *)object)->GetAIObject();
        ai->targeting.blindFireMode = level;
        switch (level) {
        case 0:
            ai->accuracyNear = 0.052359883f;
            ai->accuracyFar = 2.5f;
            break;
        case 1:
            ai->accuracyNear = 0.03490659f;
            ai->accuracyFar = 1.8f;
            break;
        case 2:
            ai->accuracyNear = 0.017453294f;
            ai->accuracyFar = 0.666f;
            break;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
#endif
