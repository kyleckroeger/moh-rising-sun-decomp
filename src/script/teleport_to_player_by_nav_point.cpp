// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#if defined(DECOMP_COMPARE)
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "TriggerObject.h"

void BIFunc_TeleportToPlayerByNavPoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *marker = (BSObject *)*(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    CSoldierObject *soldier = target->gameObject->GetSceneNode()->AsSoldierObject();
    CVector3 position;
    marker->nativeObject->GetPosition(position);
    ((CAnimObject *)soldier)->SetAttached(false);
    ((IMovingSceneNode *)soldier)->SetPosition(position);
    TriggerObject *trigger = marker->nativeObject;
    CMatrix matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    trigger->GetMatrix(matrix);
    float x, y, z;
    matrix.ToEulerXYZ(x, y, z);
    ((IMovingSceneNode *)soldier)->Yaw(z);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
#endif
