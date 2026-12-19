// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "CVector3.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "MathFun.h"

float MathFunNormalizeAngleNegativePiToPi(float);

void BIFunc_GetRelativeBearingBetween(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    BSObject *other = (BSObject *)*(*stack - (count - 2));
    ISceneNode *node = source->gameObject->GetSceneNode();
    CVector3 target;
    if (other->gameObject && other->gameObject->GetSceneNode())
        other->gameObject->GetSceneNode()->GetPosition(target);
    else if (other->nativeObject)
        other->nativeObject->GetPosition(target);
    CVector3 position;
    CVector3 right;
    node->GetPosition(position);
    node->GetRightward(right);
    float value = MathFunNormalizeAngleNegativePiToPi(MathFunGetPanAngleDiffNoRoll(&position, &target, &right));
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = value;
    **stack = *(int *)&result;
}
