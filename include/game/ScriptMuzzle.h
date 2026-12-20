#ifndef GAME_SCRIPT_MUZZLE_H
#define GAME_SCRIPT_MUZZLE_H
// AI-assisted reconstruction from GR8E69. See docs/research/script-firing.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "ScriptProjectile.h"
#include "Bullet.h"
#include "Camera.h"
#include "MatrixProduct.h"

#ifdef DECOMP_COMPARE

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
static inline CStaticObject *GunObject(BSObject *source, int index) {
    if (index < 0)
        return source->gameObject->GetSceneNode()->AsStaticObject();
    return source->gameObject->GetSceneNode()->AsHierObject()->GetSubObject(index);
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

static inline void RotateFlash(CMatrix &local, const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 origin = local.GetPos();
    local.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = local;
    local.Multiply(rotation, CMatrix::s_TempMat);
    local.SetPos(origin);
}

static inline void ShowGunFlash(const CVector3 &position, const CMatrix &world) {
    if (!g_camera.IsPointVisible(position, *g_pDrawContext))
        return;
    CStaticObject *flash = CStaticObjectFactory::AllocateStaticObject(0xb095be01, -1, 0);
    if (!flash)
        return;

    const float size = 4.0f;
    float angle = MathFunRandomReal(0.0f, 6.28f);
    CMatrix scaleStorage;
    CMatrix &scale = scaleStorage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    scale.BuildScale(size);
    CMatrix local;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    local.GetSlot(0);

    const CVector3 &axis = CVector3(0.0f, 1.0f, 0.0f);
    RotateFlash(local, axis, -angle);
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
#endif
