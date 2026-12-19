// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneObjects.h"
#include "TriggerObject.h"

static inline void TurnAtWaypoint(CMatrix &matrix, float angle) {
    float rotationAngle = -angle;
    CVector3 up(0.0f, 0.0f, 1.0f);
    CVector3 *axis = &up;
    CMatrix rotation;
    CMatrix *turn = &rotation;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 position(matrix.GetPos());
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    turn->BuildRot(*axis, rotationAngle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(*turn, CMatrix::s_TempMat);
    matrix.SetPos(position);
}

void BIFunc_AttachToWaypoint(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *other = (BSObject *)*(*stack - (count - 1));
    BSObject *waypoint = (BSObject *)*(*stack - (count - 2));
    int direction = *(*stack - (count - 3));
    ISceneNode *node = other ? other->gameObject->GetSceneNode() : (ISceneNode *)object;
    CAnimObject *anim = node->AsAnimObject();
    CMatrix matrix;
    CMatrix *attachment = &matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (waypoint) {
        waypoint->nativeObject->GetMatrix(*attachment);
        if (direction == 2)
            TurnAtWaypoint(matrix, 3.1415927f);
        else if (direction == 3)
            TurnAtWaypoint(matrix, 1.5707964f);
        else if (direction == 4)
            TurnAtWaypoint(matrix, -1.5707964f);
        anim->AttachToLocation(matrix, 30.0f);
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
