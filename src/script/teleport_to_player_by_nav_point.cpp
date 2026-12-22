// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "MatrixInit.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "TriggerObject.h"

static inline void GetEuler(const TriggerObject &t, float &x, float &y, float &z) {
    CMatrix m;
    InitMatrix(m);
    t.GetMatrix(m);
    m.ToEulerXYZ(x, y, z);
}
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
    float x, y, z;
    GetEuler(*trigger, x, y, z);
    ((IMovingSceneNode *)soldier)->Yaw(z);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
