// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"
#include "MathFun.h"

// Two independent literals flank the aligned integer-conversion pool.
static const float noBurst[] __attribute__((section(".rodata.no_burst"), aligned(4))) = {0.0f};
static const float refireScale[] __attribute__((section(".rodata.refire_scale"), aligned(4))) = {1.0f / 60.0f};

void CBotObject::ShootEnemy() {
    static float BURST_ON = 1.5f;
    static float BURST_OFF = 3.0f;
    if (!goalWalking || TeammateInLOF(false))
        return;
    CSoldierObject *soldier = (CSoldierObject *)this;
    CWeapon *weapon = soldier->GetCurrentWeapon();
    if (!weapon->loadedAmmo && weapon->reserveAmmo)
        StartReload();
    SetLookTarget(enemyInView->position);
    float now = GetClock();
    if (field1e90 == noBurst[0]) {
        CWeapon *current = soldier->GetCurrentWeapon();
        if (!current->shootType) {
            float duration = BURST_ON * character.burstSkill;
            field1e90 = now + MathFunRandomReal(duration * 0.33f, duration);
        } else {
            float duration = BURST_OFF * (1.0f - character.burstSkill);
            field1e90 = now + MathFunRandomReal(duration * 0.5f, duration) +
                        current->properties->refireRate * refireScale[0];
        }
        if (field1e90 == noBurst[0])
            goto fire;
    }
    if (!(now < field1e90))
        field1e90 = noBurst[0];
fire:
    BotFireCurrentWeapon();
}
