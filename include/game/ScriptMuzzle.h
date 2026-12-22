#ifndef GAME_SCRIPT_MUZZLE_H
#define GAME_SCRIPT_MUZZLE_H
// AI-assisted reconstruction from GR8E69. See docs/research/script-firing.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "ScriptProjectile.h"
#include "Bullet.h"
#include "Camera.h"
#include "BasisRotation.h"
#include "MatrixProduct.h"


struct PickupInfo;
class CStaticObjectFactory {
  public:
    static CStaticObject *AllocateStaticObject(int, int, PickupInfo *);
};

extern CDrawContext *g_pDrawContext;
extern int g_bFakeBulletsEnabled;
extern "C" float sqrtf(float);
long long MathFunGetRandomPercent();
float MathFunRandomReal(float, float);

// A negative index uses the main object. A nonnegative one selects a
// hierarchy child. The original assumes the requested object is present.
static inline AttachMesh **GunMesh(BSObject *source, int index) {
    if (index < 0)
        return (AttachMesh **)source->gameObject->GetSceneNode()->AsStaticObject()->model;
    return (AttachMesh **)source->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index)->model;
}

static inline void GunTransform(CMatrix &world, BSObject *source, int index,
                                const AttachMesh::Node &node) {
    if (index < 0) {
        source->gameObject->GetSceneNode()->GetTMLocalToWorld(world);
    } else {
        CStaticObject *child = source->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index);
        ((ISceneNode *)child)->GetTMLocalToWorld(world);
    }
    CMatrix::s_TempMat = world;
    world.Multiply(node.matrix, CMatrix::s_TempMat);
}

static inline void SetFlashLifetime(CStaticObject *flash, float ticks) {
    flash->destructionTimer = -ticks;
}

static inline void ShowGunFlash(const CMatrix &world) {
    CStaticObject *flash = CStaticObjectFactory::AllocateStaticObject(0xb095be01, -1, 0);
    if (!flash)
        return;

    const float size = 4.0f;
    float angle = MathFunRandomReal(0.0f, 6.28f);
    CMatrix scaleStorage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CMatrix &scale = scaleStorage;
    scale.BuildScale(size);
    CMatrix local;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    local.GetSlot(0);

    RotateRoll(local, angle);
    CMatrix::s_TempMat = local;
    local.Multiply(scale, CMatrix::s_TempMat);

    CMatrix transform;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    MultiplyRows(transform.row, local, world);
    ((IMovingSceneNode *)flash)->SetTMLocalToWorld(transform);
    flash->field_20c = -1;
    g_scene.Add(*(ISceneNode *)flash, 0);
    SetFlashLifetime(flash, 1.0f);
}

#endif
