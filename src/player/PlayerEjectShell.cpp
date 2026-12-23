// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
#include "BasisRotation.h"
#include "PlayerMatrixInit.h"
#include "SceneObjectDraw.h"
#include "Thrown.h"
#include "MathFun.h"

class TriggerObject;
CThrownObject *CreateSpecialThrownObject(TriggerObject *, int, int);

static inline void RotateVelocity(CVector3 &v, const CMatrix &m) {
    CVector3 result;
    result.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    result.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    result.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    v = result;
}

void CPlayerObject::EjectMountedMGShell() {
    CThrownObject *shell = CreateSpecialThrownObject(0, 0x357a1c01, -1);
    if (!shell)
        return;
    IMovingSceneNode *node = (IMovingSceneNode *)shell;
    node->SetCollisionId((EClsnId)-1);
    CMatrix worldStorage;
    CMatrix &world = InitMatrix(worldStorage);
    ((ISceneNode *)mountedGun)->GetTMLocalToWorld(world);
    PreMultiply(world, mmgShellOffset);

    float x = MathFunRandomReal(-0.5f, 0.5f);
    float y = MathFunRandomReal(-0.5f, 0.5f);
    float z = MathFunRandomReal(-0.5f, 0.5f);
    float vx = MathFunRandomReal(2.0f, 2.5f) * 0.01668335125f;
    float vy = MathFunRandomReal(0.0f, 0.5f) * 0.01668335125f;
    float vz = MathFunRandomReal(1.0f, 2.0f) * 0.01668335125f;
    CVector3 velocity(vx, vy, vz);
    RotateVelocity(velocity, world);
    node->SetPosition(world.GetPos());
    shell->SetVelocity(velocity);

    CMatrix orientation;
    CopyMatrix(orientation, world);
    RotatePitch(orientation, x);
    RotateRoll(orientation, y);
    RotateYaw(orientation, z);
    shell->rollOrientation.SetFromMatrix(orientation);
    node->BeginUpdate(1.0f);
}
