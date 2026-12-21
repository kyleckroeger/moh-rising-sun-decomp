// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneObjects.h"

void BIFunc_MoveFromObjToObj(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    BSObject *target = (BSObject *)*(*stack - (count - 2));
    EBSEventEnum event = (EBSEventEnum)*(*stack - (count - 3));
    CStaticObjectInterface *moving = (CStaticObjectInterface *)object->gameObject->GetSceneNode()->AsStaticObject();

    CVector3 origin;
    const float z = 0.0f;
    ((ISceneNode *)g_scene.GetPlayer(0))->GetPosition(origin);
    CVector3 point;
    target->nativeObject->GetPosition(point);
    point.Distance(origin);
    point -= origin;
    float dx = point.x, dy = point.y;
    float x = 0.1f, y = 0.1f;
    if (!(dx >= z))
        x = -0.1f;
    if (!(dy >= z))
        y = -0.1f;
    CVector3 rate(x, y, z);
    CVector3 distance(dx, dy, z);
    moving->TranslateFromScript(rate, distance, event);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
