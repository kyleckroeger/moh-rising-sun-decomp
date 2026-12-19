// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "Impact.h"

void BIFunc_Soldier_CreateImpact(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *soldier = (BSObject *)*(*stack - (count - 1));
    float radius = *(float *)(*stack - (count - 2));
    float damage = *(float *)(*stack - (count - 3));
    float x = *(float *)(*stack - (count - 4));
    float y = *(float *)(*stack - (count - 5));
    float z = *(float *)(*stack - (count - 6));
    float force = *(float *)(*stack - (count - 7));
    float value = *(float *)(*stack - (count - 8));
    CSoldierObject *node = soldier->gameObject->GetSceneNode()->AsSoldierObject();
    CVector3 position;
    CVector3 offset(x, y, z);
    ((ISceneNode *)node)->GetPosition(position);
    position += offset;
    CImpact impact(g_scene, position, radius, damage, force, value, (EScriptBulletType)21,
                   soldier->gameObject->GetSceneNode());
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
