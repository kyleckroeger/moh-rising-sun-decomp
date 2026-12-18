// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "MathFun.h"

extern float LookToSoundTime;
static const char combatRetreat[] __attribute__((section(".rodata.combatRetreat"), aligned(4))) = "Combat Retreat";
static const char shot[] __attribute__((section(".rodata.shot"), aligned(4))) = "Shot by out-of-view enemy\n";
static const char bored[] __attribute__((section(".rodata.bored"), aligned(4))) = "Bored of waiting\n";
static const char grenadeNearby[] __attribute__((section(".rodata.grenade"), aligned(4))) = "Grenade in range!\n";

int CBotObject::BS_Camp() {
    if (EnemyInView()) {
        SetLookTarget(enemyInView->position);
        FireAtEnemy();
        nextLookTime = -1.0f;
    } else if (!(GetClock() >= soundTime + LookToSoundTime)) {
        SetLookTarget(soundPosition);
    } else {
        if (nextLookTime == -1.0f && enemyInView) {
            SetLookTarget(EstimateEnemyPosition());
            nextLookTime = GetClock() + MathFunRandomReal(2.0f, 7.0f);
        }
        if (!(GetClock() <= nextLookTime))
            SetCampingLookat();
    }
    if (WantToRetreat()) {
        ChangeState((eBotState)3, (char *)combatRetreat);
        return 0;
    }
    if (eventCount && !EnemyInView()) {
        ChangeState((eBotState)2, (char *)shot);
        return 0;
    }
    if (BoredOfWaiting()) {
        ChangeState((eBotState)1, (char *)bored);
        return 0;
    }
    if (WithinGrenadeBlastRadius()) {
        ChangeState((eBotState)2, (char *)grenadeNearby);
        return 0;
    }
    return 1;
}
