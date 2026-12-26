// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "MathFun.h"
#include "Weapon.h"
#include "ScriptTimers.h"

extern "C" float sqrtf(float);

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

void CBotObject::ThrowGrenade(const CVector3 &target) {
    static float MAX_GRENADE_DISTANCE = 30.0f;
    static float HI_ANGLE_MIN_HEIGHT = 3.0f;
    static float HI_ANGLE_MIN_ELEV = 0.268f;
    static float GRENADE_THROW_DELAY = 0.4f;
    aiObject->targeting.modifiedPosition = target;
    float amount = aiObject->targeting.TestGrenadeShot(0.52359885f);
    if (amount == -1.0f)
        return;
    float distance = aiObject->physics.position.DistanceSquaredXY(target);
    if (distance > MAX_GRENADE_DISTANCE * MAX_GRENADE_DISTANCE || TeammateInLOF(true))
        return;
    highAngleGrenade = 0;
    float height = target.z - aiObject->physics.position.z;
    if (!(height <= HI_ANGLE_MIN_HEIGHT) && !(height / sqrtf(distance) <= HI_ANGLE_MIN_ELEV))
        highAngleGrenade = 1;
    if (fireBlockState == BotStateCombat && enemyInView && !enemyInView->inView)
        amount *= MathFunRandomReal(1.25f, 2.0f);
    else
        amount *= MathFunRandomReal(1.1f, 1.5f);
    if (!(amount <= 255.0f))
        amount = 255.0f;
    CWeapon *weapon = (CWeapon *)GetGrenade();
    if (weapon) {
        CVector3 origin = aiObject->physics.position;
        CVector3 direction;
        Subtract(direction, target, origin);
        weapon->direction = direction;
        weapon->position = origin;
        grenadeDelay = GetClock() + GRENADE_THROW_DELAY;
        grenadeShootValue = amount;
        ((CSoldierObject *)this)->GetCurrentWeapon()->Shoot((EWeaponShootType)1, 0.0f, -1.0f);
        fireDelay = GetClock() + 1.0f;
        BSObjectTriggerEvent(scriptObject, 363, 0, 0, false);
    }
}
