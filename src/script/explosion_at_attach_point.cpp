// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#if defined(DECOMP_COMPARE)
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "Bullet.h"
#include "ScriptProjectile.h"

void BIFunc_CreateExplosionAtAttachPoint(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int type = *(*stack - (count - 1));
    float radius = *(float *)(*stack - (count - 2));
    float damage = *(float *)(*stack - (count - 3));
    float force = *(float *)(*stack - (count - 4));
    int attachment = *(*stack - (count - 5));
    BSObject *source = (BSObject *)*(*stack - (count - 6));
    // The original still constructs the explosion if no position was filled in.
    CVector3 position;
    if (type < 0 && source && source->gameObject && source->gameObject->GetSceneNode()) {
        if (attachment) {
            CStaticObject *object = source->gameObject->GetSceneNode()->AsStaticObject();
            AttachMesh *mesh = *(AttachMesh **)object->model;
            AttachMesh::Node *node = FindAttachment(mesh, attachment);
            CMatrix matrix;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            source->gameObject->GetSceneNode()->GetTMLocalToWorld(matrix);
            CMatrix::s_TempMat = matrix;
            matrix.Multiply(node->matrix, CMatrix::s_TempMat);
            position = matrix.GetPos();
        }
    }
    CExplosion explosion(g_scene, position, radius, damage, force, (EScriptBulletType)21, 0, true, true);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
#endif
