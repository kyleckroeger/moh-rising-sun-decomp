// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "TriggerObject.h"
#include "ScriptProjectile.h"

void EvaluatePointOnPath(int, float, CVector3 &);

void BIFunc_FireProjectileAtPath(int **stack, void *owner) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    char *name = (char *)*(*stack - (count - 1));
    float spread = *(float *)(*stack - (count - 2));
    BSObject *source = (BSObject *)*(*stack - (count - 3));
    int path = *(*stack - (count - 4));
    float fraction = *(float *)(*stack - (count - 5));
    int attachment = *(*stack - (count - 6));
    float scale = 1.0f;
    CVector3 position;
    CVector3 direction;
    int bullet = 0;
    float speed = 5.0f;
    bool projectile = true;
    ReadWeapon(name, bullet, speed, projectile);
    if (source && source->gameObject && source->gameObject->GetSceneNode()) {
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
        } else {
            source->gameObject->GetSceneNode()->GetPosition(position);
        }
    } else if (source && source->nativeObject) {
        source->nativeObject->GetPosition(position);
    }
    EvaluatePointOnPath(path, fraction, direction);
    direction -= position;
    AdjustAim(direction, spread);
    g_pBulletFactory->CreateBullet(bullet, projectile, position, direction, speed, (EClsnId)4, scale,
                                  (ISceneNode *)owner);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
