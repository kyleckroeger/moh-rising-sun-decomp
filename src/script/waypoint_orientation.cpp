// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "TriggerObject.h"
#include "CMatrix.h"

float MathFunAtan2F(float, float);

void BIFunc_GetWayPointOrienatationAngle(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    BSObject *waypoint = (BSObject *)*(*stack - (count - 2));
    ISceneNode *node = object->gameObject->GetSceneNode();
    CMatrix matrix;
    CMatrix &orientation = matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 direction, front, right;
    waypoint->nativeObject->GetMatrix(orientation);
    direction = orientation.GetFront();
    node->GetForward(front);
    node->GetRightward(right);
    direction.z = 0.0f;
    float ahead = direction.x * front.x + direction.y * front.y;
    float side = direction.x * right.x + direction.y * right.y;
    float angle = MathFunAtan2F(side, ahead);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    float result = angle;
    **stack = *(volatile int *)&result;
}
