// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "Bullet.h"
#include "Thrown.h"
#include "MathFun.h"

class CStaticObjectFactory {
  public:
    static bool DoesHelmetTypeStopBullets(int);
};

CThrownObject *CreateSpecialThrownObject(TriggerObject *, int, int);

static const char head[] __attribute__((section(".rodata.head"), aligned(4))) = "head";

static inline void SetHelmetTransform(CThrownObject *helmet, CMatrix &world, const CMatrix &local) {
    CMatrix::s_TempMat = world;
    world.Multiply(local, CMatrix::s_TempMat);
    ((IMovingSceneNode *)helmet)->SetTMLocalToWorld(world);
}

int CSoldierObject::EjectHelmet(CBullet *bullet, const CCollision &) {
    int stopped = 1;
    int slot = GetAttachPoint((char *)head);
    if (slot == -1 || !attachSlots[slot].active)
        return 0;
    int type = scriptObject->nativeObject->GetChildType();
    CThrownObject *helmet = CreateSpecialThrownObject(0, type, -1);
    if (!helmet)
        return 0;
    DetachMesh((char *)head);
    if (!CStaticObjectFactory::DoesHelmetTypeStopBullets(type)) {
        helmet->impactSound = 2;
        stopped = 0;
    } else {
        helmet->impactSound = 1;
    }
    CMatrix world;
    CMatrix *m = &world;
    *m = ((CAnimObject *)this)->transform;
    SetHelmetTransform(helmet, *m, *attachSlots[slot].matrix);
    CVector3 velocity;
    bullet->GetVelocity(velocity);
    velocity *= MathFunRandomReal(0.002f, 0.01f);
    velocity.z = MathFunRandomReal(0.005f, 0.065f);
    helmet->SetVelocity(velocity);
    ((ISceneNode *)helmet)->BeginUpdate(1.0f);
    return stopped;
}

int CSoldierObject::EjectHelmet(CVector3 &velocity) {
    int stopped = 1;
    int slot = GetAttachPoint((char *)head);
    if (slot == -1 || !attachSlots[slot].active)
        return 0;
    int type = scriptObject->nativeObject->GetChildType();
    CThrownObject *helmet = CreateSpecialThrownObject(0, type, -1);
    if (!helmet)
        return 0;
    if (!CStaticObjectFactory::DoesHelmetTypeStopBullets(type))
        stopped = 0;
    CMatrix world;
    CMatrix *m = &world;
    *m = ((CAnimObject *)this)->transform;
    SetHelmetTransform(helmet, *m, *attachSlots[slot].matrix);
    velocity *= MathFunRandomReal(0.002f, 0.01f);
    velocity.z = MathFunRandomReal(0.005f, 0.065f);
    helmet->SetVelocity(velocity);
    ((ISceneNode *)helmet)->BeginUpdate(1.0f);
    DetachMesh((char *)head);
    return stopped;
}
