// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "SceneObjects.h"
#include "AIBot.h"
#include "AnimatedVolume.h"
#include "Weapon.h"

void CBotObject::BeginUpdate(float dt) {
    static float GRENADE_START_Z = 1.0f;
    ((CSoldierObject *)this)->CSoldierObject::BeginUpdate(dt);
    if (!(grenadeDelay < 0.0f) && !(GetClock() <= grenadeDelay)) {
        grenadeDelay = -1.0f;
        CWeapon *weapon = (CWeapon *)GetGrenade();
        CVector3 storage = aiObject->physics.position;
        CVector3 &start = storage;
        start.z += GRENADE_START_Z;
        weapon->position = start;
        weapon->Shoot((EWeaponShootType)0, grenadeShootValue, -1.0f);
        grenadePending = 1;
    }
    if (grenadePending) {
        CWeapon *weapon = (CWeapon *)GetGrenade();
        weapon->Update(dt, false);
        weapon->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        if (!(weapon->field_310 > 0.0f)) {
            weapon->DoneReloading();
            grenadePending = 0;
        }
    }
}

static inline void PostMultiply(CMatrix &m, const CMatrix &other) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, other);
}

void CBotObject::AttemptUpdate(float dt) {
    ((CSoldierObject *)this)->CSoldierObject::AttemptUpdate(dt);
    CMatrix storage;
    CMatrix &world = storage;
    world = ((CAnimObject *)this)->JointMatrices()[1];
    PostMultiply(world, matrix);
    ((CAnimatedVolume *)worldVolumeType1)->CAnimatedVolume::TransformedCopy(*(IVolume *)localVolumeType1, world);
}
