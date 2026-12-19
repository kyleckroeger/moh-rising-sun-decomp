// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "AITargeting.h"
#include "ScriptRuntime.h"
#include "MathFun.h"

float MathFunNormalizeAngleNegativePiToPi(float);

void BIFunc_GetTargetRelativeBearingFor(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    ISceneNode *node = source->gameObject->GetSceneNode();
    CVector3 position;
    CVector3 target;
    CVector3 right;
    target = node->GetAIObject()->targeting.modifiedPosition;
    node->GetPosition(position);
    node->GetRightward(right);
    float value = MathFunNormalizeAngleNegativePiToPi(MathFunGetPanAngleDiffNoRoll(&position, &target, &right));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}
