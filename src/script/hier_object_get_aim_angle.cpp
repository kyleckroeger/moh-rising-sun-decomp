// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "SceneObjects.h"
#include "MathFun.h"

float MathFunGetTiltAngleDiffNoRoll(CVector3 *, CVector3 *, CVector3 *, CVector3 *);

void BIFunc_HierObjectGetAimAngle(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int index = *(*stack - (count - 1));
    bool tilt = *(bool *)(*stack - (count - 2));
    bool alternate = *(bool *)(*stack - (count - 3));
    float height = *(float *)(*stack - (count - 4));
    CTankObject *tank = ((ISceneNode *)object)->AsHierObject()->AsHierTankObject();
    CVector3 position;
    CVector3 target;
    CVector3 rightward;
    CVector3 forward;
    float angle;
    ISceneNode *sub = (ISceneNode *)tank->GetSubObject(index);
    sub->GetPosition(position);
    if (alternate)
        target = tank->field_be0;
    else
        target = tank->field_bd0;
    target.z += height;
    sub->GetRightward(rightward);
    if (tilt) {
        sub->GetForward(forward);
        angle = -MathFunGetTiltAngleDiffNoRoll(&position, &target, &rightward, &forward);
    } else {
        angle = MathFunGetPanAngleDiffNoRoll(&position, &target, &rightward);
    }
    angle *= 57.295776f;
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    volatile float result = angle;
    **stack = *(int *)&result;
}
