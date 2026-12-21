// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "CameraShake.h"
#include "ScriptProjectile.h"

extern float PLAYER_AIM_HEIGHT_ADJUST;
extern "C" float sqrtf(float);

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

void CBotObject::BotFireCurrentWeapon() {
    static float TargetSpeedFactor = 10.0f;
    static float VelFactor = 10.0f;
    static float StationaryAimFactor = 0.25f;
    static float MaxStatAimDist = 25.0f;
    static float MG_AIM_HEIGHT_ADJUST = 1.45f;

    CVector3 aimStorage, start, direction, origin, lead;
    float speed = 5.0f;
    int defaultType = 0;
    CSoldierObject *soldier = (CSoldierObject *)this;
    CWeapon *weapon = soldier->GetCurrentWeapon();
    int type = defaultType;
    WeaponProperties *props = g_pWeaponFactory->GetWeaponPropertiesByCRC(weapon->crc, &type);
    type = weapon->properties->weaponType;
    if (props)
        speed = props->bulletSpeedScale;
    float selfFactor = 1.0f;
    CVector3 target = enemyInView->position;
    ((ISceneNode *)this)->GetPosition(origin);
    CVector3 difference;
    Subtract(difference, target, origin);
    float range = sqrtf(difference.LengthSquared());
    lead = enemyInView->displacement;
    lead *= range / speed + 1.0f;

    CVector3 side;
    side = origin;
    side -= enemyInView->position;
    float length = sqrtf(side.LengthSquared());
    if (length != 0.0f)
        side *= 1.0f / length;
    float x = side.x;
    side.x = side.y;
    side.y = -x;
    float targetSpeed = sqrtf(enemyInView->displacement.LengthSquared()) + enemyInView->displacement.z;
    float targetFactor = targetSpeed * TargetSpeedFactor + 1.0f;
    float velocity = sqrtf(aiObject->Physics()->displacement.LengthSquared());
    if (!(velocity <= 1.0f))
        velocity = 1.0f;
    selfFactor += VelFactor * velocity;
    float now = GetClock();
    if (!(velocity <= 0.01f))
        enemyInView->lastMovedTime = now;
    float stillTime = now - enemyInView->lastMovedTime;
    float settleTime = (character.aimSkill + 1.0f) * 4.0f;
    float stationary = 1.0f;
    if (!(stillTime <= settleTime) && !(range >= MaxStatAimDist))
        stationary = StationaryAimFactor;
    aimOffset *= targetFactor * selfFactor * stationary;
    side *= aimOffset;
    lead += side;
    lead += target;
    CVector3 &aim = aimStorage;
    aim = lead;

    CPlayerObject *player = ((CAIObjectInterface *)enemyInView->ai)->GetSceneNode()->AsPlayerObject();
    CMatrix emitter;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    soldier->GetBulletEmitterMatrix(emitter);
    start = emitter.GetPos();
    if (player && (player->pathFlags & 0x8000)) {
        aim.z += 1.0f - MG_AIM_HEIGHT_ADJUST;
    } else if (type == 6) {
        if (!IsPointVisible(&start, &aimStorage)) {
            if (((CAIObjectInterface *)enemyInView->ai)->IsCrouching())
                aim.z += 0.5f;
            else
                aim.z += 1.0f;
        }
    } else {
        if (((CAIObjectInterface *)enemyInView->ai)->IsCrouching())
            aim.z += 0.5f;
        else
            aim.z += 1.0f;
        if (player) {
            aim.z += PLAYER_AIM_HEIGHT_ADJUST;
            if (!IsPointVisible(&start, &aim))
                aim.z -= PLAYER_AIM_HEIGHT_ADJUST;
        }
    }
    Subtract(direction, aimStorage, start);
    BotFireWeapon(currentWeaponIndex, start, direction);
}
