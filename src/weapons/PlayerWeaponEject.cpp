// AI-assisted reconstruction from GR8E69. See docs/Weapons.md.
#include "CameraShake.h"
#include "BasisRotation.h"
#include "Thrown.h"
#include "MathFun.h"

class TriggerObject;
CThrownObject *CreateSpecialThrownObject(TriggerObject *, int, int);

static inline void CopyMatrix(CMatrix &out, const CMatrix &from) {
    out = from;
}

static inline void ScaleByHalf(CVector3 &drift, const CVector3 &v) {
    drift.Set(v.x * 0.5f, v.y * 0.5f, v.z * 0.5f);
}

static inline void TransformPoint(CVector3 &v, const CMatrix &m) {
    CVector3 out;
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
    v = out;
}

static inline void RotateVelocity(CVector3 &v, const CMatrix &m) {
    CVector3 out;
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    v = out;
}

void CPlayerWeaponObject::CreateEjectedShell(int id) {
    WeaponAnimOwner *owner = &animOwner;
    int joint = owner->GetSkeleton()->FindJoint("jo_shell");
    if (joint < 0)
        return;
    CThrownObject *shell = CreateSpecialThrownObject(0, id, -1);
    if (!shell)
        return;

    shell->drawArgument = (int)this;
    CMatrix bind;
    CopyMatrix(bind, *(joint + jointMatrices));
    CVector3 position = bind.GetPos();
    position.x += field_340.x;
    position.y += field_340.y;
    position.z += field_340.z;
    position.y += 1.0f;
    position.x /= field_360.x;
    position.y /= field_360.y;
    position.z /= field_360.z;
    TransformPoint(position, transform);

    float vx, vy, vz, x, y, z;
    switch (id) {
    case 0x57756861:
        vx = MathFunRandomReal(2.3f, 2.5f) * 0.01668335125f;
        vy = MathFunRandomReal(-0.3f, -0.2f) * 0.01668335125f;
        vz = MathFunRandomReal(1.7f, 1.9f) * 0.01668335125f;
        x = MathFunRandomReal(-0.3f, 0.3f);
        y = MathFunRandomReal(-0.3f, 0.3f);
        z = MathFunRandomReal(-0.3f, 0.3f);
        break;
    case 0x1f3ea5cd:
    case 0x357a1c01:
    default:
        vx = MathFunRandomReal(1.2f, 1.5f) * 0.01668335125f;
        vy = MathFunRandomReal(-0.3f, -0.2f) * 0.01668335125f;
        vz = MathFunRandomReal(1.8f, 2.2f) * 0.01668335125f;
        x = MathFunRandomReal(-0.5f, 0.5f);
        y = MathFunRandomReal(-0.5f, 0.5f);
        z = MathFunRandomReal(-0.5f, 0.5f);
        break;
    }
    if (weapon->crc == 0x52df0b5f) {
        vx = MathFunRandomReal(-1.3f, -1.1f) * 0.01668335125f;
        vy = MathFunRandomReal(-1.2f, -0.8f) * 0.01668335125f;
        vz = MathFunRandomReal(2.0f, 2.4f) * 0.01668335125f;
        x = MathFunRandomReal(-0.3f, 0.3f);
        y = MathFunRandomReal(-0.3f, 0.3f);
        z = MathFunRandomReal(-0.3f, 0.3f);
    }
    CVector3 velocity(vx, vy, vz);
    RotateVelocity(velocity, transform);
    IMovingSceneNode *node = (IMovingSceneNode *)shell;
    node->SetPosition(position);
    CVector3 drift;
    ScaleByHalf(drift, ((ISceneNode *)player)->GetWorldLinearVelocity());
    velocity += drift;
    node->SetCollisionId((EClsnId)-1);
    shell->SetVelocity(velocity);
    CMatrix orientation;
    CopyMatrix(orientation, transform);
    RotatePitch(orientation, x);
    RotateRoll(orientation, y);
    RotateYaw(orientation, z);
    shell->rollOrientation.SetFromMatrix(orientation);
    node->BeginUpdate(1.0f);
}
