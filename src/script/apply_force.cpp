// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "CMatrix.h"
#include "MathFun.h"
extern "C" int rand();
extern "C" float sqrtf(float);

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void Raise(CVector3 &v, float amount) { v.z += amount; }

void BIFunc_ApplyForceToObject(int **stack, void *) {
    CVector3 direction;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    IMovingSceneNode *target = (IMovingSceneNode *)*(*stack - (count - 3));
    float amount = *(float *)(*stack - (count - 4));
    if (source && source->gameObject && source->gameObject->GetSceneNode() && target)
        source->gameObject->GetSceneNode()->GetForward(direction);
    else
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    // The failed lookup also falls through to this dispatch and the final pop.
    switch (type) {
    case 4:
        Normalize(direction);
        Raise(direction, (rand() % 100) * 0.002f + 0.5f);
        target->ApplyForceTo(direction, amount);
        break;
    case 0:
        if (!target)
            target = (IMovingSceneNode *)g_scene.GetPlayer(0);
        Normalize(direction);
        Raise(direction, MathFunRandomReal(0.5f, 0.65f));
        target->ApplyForceTo(direction, amount);
        break;
    case 2:
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

static inline void Transform(CVector3 &result, const CVector3 &v, const CMatrix &m) {
    result.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    result.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    result.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
}

void BIFunc_EjectPlayerFromObject(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *source = (BSObject *)*(*stack - (count - 1));
    float x = *(float *)(*stack - (count - 2));
    float y = *(float *)(*stack - (count - 3));
    float z = *(float *)(*stack - (count - 4));
    float amount = *(float *)(*stack - (count - 5));
    CMatrix matrix;
    CMatrix *m = &matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 local(x, y, z);
    CVector3 direction;
    source->gameObject->GetSceneNode()->GetTMLocalToWorld(*m);
    IMovingSceneNode *player = (IMovingSceneNode *)g_scene.GetPlayer(0);
    Normalize(local);
    CVector3 tmp;
    Transform(tmp, local, *m);
    direction = tmp;
    // This handler leaves the stack unchanged.
    player->ApplyForceTo(direction, amount);
}
