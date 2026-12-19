// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "Weapon.h"
#include "AITargeting.h"

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline int Reloading(CWeapon *weapon) {
    int active = 0;
    if (weapon)
        active = weapon->reloading;
    return active;
}

int CSoldierObject::FireCurrentWeapon(float amount, EFireMethod method) {
    CVector3 target, origin, direction;
    int index = currentWeaponSlot;
    CWeapon *weapon = weapons[index];
    if (Reloading(weapon) && weapon) {
        weapon->DoneReloading();
        weapons[index]->AddAmo(20);
    }
    CMatrix emitter;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    GetBulletEmitterMatrix(emitter);
    bool blind = false;
    origin = emitter.GetPos();
    if (((CAIObject *)aiObject)->targeting.HasValidTarget()) {
        ((CAIObject *)aiObject)->targeting.GetModifiedTargetPosition(target);
        Subtract(direction, target, origin);
        if (method == 1 && aiObject)
            blind = ((CAIObject *)aiObject)->targeting.DoBlindFire();
    } else {
        direction = emitter.GetFront();
    }
    int result = FireWeapon(currentWeaponSlot, origin, direction, amount, blind);
    if (result)
        ((CAIObject *)aiObject)->targeting.alerted = 1;
    return result;
}

extern "C" float sqrtf(float);
extern "C" float acosf(float);
extern "C" float sinf(float);

static inline void PostMultiply(CMatrix &m, const CMatrix &other) {
    CMatrix::s_TempMat = m;
    m.Multiply(other, CMatrix::s_TempMat);
}

int CSoldierObject::FireMMG(CStaticObject *gun) {
    CVector3 target;
    ((CAIObject *)aiObject)->targeting.GetTargetGuessPosition(target);
    int index = currentWeaponSlot;
    CWeapon *weapon = weapons[index];
    if (Reloading(weapon) && weapon) {
        weapon->DoneReloading();
        weapons[index]->AddAmo(20);
    }
    typedef CAttachableObject::AttachMesh AttachMesh;
    AttachMesh *mesh = *(AttachMesh **)gun->model;
    int n = mesh->nodeCount;
    AttachMesh::Node *node = mesh->nodes;
    CMatrix emitter;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    emitter = gun->transform;
    for (int i = 0; i < n; i++, node++) {
        if (node->id == 0xe6e804d5) {
            PostMultiply(emitter, node->matrix);
            break;
        }
    }

    const float limit = 0.9848f;
    CVector3 origin = emitter.GetPos();
    CVector3 forward = emitter.GetFront();
    CVector3 delta;
    Subtract(delta, target, origin);
    CVector3 direction(delta);
    float length = sqrtf(direction.LengthSquared());
    if (length != 0.0f)
        direction *= 1.0f / length;
    float dot = forward.x * direction.x + forward.y * direction.y + forward.z * direction.z;
    // Both negative and unordered dot products fail this check.
    if (!(dot >= 0.0f))
        return 0;
    if (!(dot >= limit)) {
        float maxAngle = acosf(limit);
        float angle = acosf(dot);
        float denominator = sinf(angle);
        float a = sinf(angle - maxAngle) / denominator;
        float b = sinf(maxAngle) / denominator;
        forward *= a;
        direction.x = direction.x * b + forward.x;
        direction.y = direction.y * b + forward.y;
        direction.z = direction.z * b + forward.z;
    }
    otherWeapon->direction = direction;
    otherWeapon->position = origin;
    otherWeapon->Shoot((EWeaponShootType)3, 0.0f, -1.0f);
    mountedGun = gun;
    mmgFired = 1;
    ((CAIObject *)aiObject)->targeting.alerted = 1;
    return 1;
}
