// AI-assisted reconstruction from GR8E69; see docs/Script.md.
#include "ScriptBuiltins.h"
#include "CMatrix.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"

void BIFunc_ProjectorCreateByType(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    unsigned int type = *(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (object) {
        ISceneNode *node = (ISceneNode *)object;
        node->GetTMLocalToWorld(matrix);
        if (node->AsStaticObject() && !node->AsStaticObject()->AsThrownObject() &&
            !node->AsStaticObject()->AsHierTankObject()) {
            BoundingVolumeView *volume = (BoundingVolumeView *)node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
            if (volume) {
                CVector3 center = volume->center;
                matrix.SetPos(center);
            }
        }
    } else {
        g_pBSObject->nativeObject->GetMatrix(matrix);
    }
    matrix.PreTranslate(offset);
    IMovingSceneNode *projector = CProjector::Create(type, true);
    if (projector)
        projector->SetTMLocalToWorld(matrix);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)projector;
}

void BIFunc_ProjectorCreateByName(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    CVector3 offset(*(float *)(*stack - (count - 2)), *(float *)(*stack - (count - 3)), *(float *)(*stack - (count - 4)));
    CMatrix matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (object) {
        ISceneNode *node = (ISceneNode *)object;
        node->GetTMLocalToWorld(matrix);
        if (node->AsStaticObject() && !node->AsStaticObject()->AsThrownObject() &&
            !node->AsStaticObject()->AsHierTankObject()) {
            BoundingVolumeView *volume = (BoundingVolumeView *)node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
            if (volume) {
                CVector3 center = volume->center;
                matrix.SetPos(center);
            }
        }
    } else {
        g_pBSObject->nativeObject->GetMatrix(matrix);
    }
    matrix.PreTranslate(offset);
    IMovingSceneNode *projector = CProjector::Create(AssetCRC(name), true);
    if (projector)
        projector->SetTMLocalToWorld(matrix);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)projector;
}
