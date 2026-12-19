// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "SceneObjects.h"
#include "MathFun.h"

int IsPointVisible(const CVector3 &, const CVector3 &);

static const char enemyDead[] __attribute__((section(".rodata.dead"), aligned(4))) = "EnemyDead";

void CBotObject::BS_Enter_Retreat() {
    SetMoveState((eBotMoveState)2);
    cover.pathStep = -1;
    if (!enemyInView) {
        ChangeState((eBotState)1, (char *)enemyDead);
        return;
    }
    retreatFrom = enemyInView->position;
}

int CBotObject::BS_Retreat() {
    static float LookHoldTime = 8.0f;
    static float MaxGrenadeChance = 20.0f;
    if (!enemyInView) {
        ChangeState((eBotState)1, (char *)enemyDead);
        return 0;
    }
    CSoldierObject *soldier = (CSoldierObject *)this;
    if (soldier->groundCheckPending && enemyInView->inView) {
        float chance = character.skills[5];
        if (soldier->IsCurrentWeaponReloading())
            chance *= 10.0f;
        if (!(MathFunRandomReal(0.0f, 30.0f) >= chance))
            Jump();
    }
    float grenadeChance = 0.0f;
    if (enemyInView->inView || !(enemyInView->damage <= 0.0f)) {
        SetLookTarget(enemyInView->position);
        grenadeChance = 1.0f;
        retreatFrom = enemyInView->position;
    } else if (!(enemyInView->lastSeenTime + LookHoldTime <= GetClock())) {
        SetLookTarget(retreatFrom);
        CVector3 position;
        ((ISceneNode *)this)->GetPosition(position);
        if (!::IsPointVisible(position, retreatFrom))
            retreatFrom = position;
        grenadeChance = 5.0f;
    } else
        LookAlongPath();
    SetMoveState((eBotMoveState)2);
    if (enemyInView->inView)
        FireAtEnemy();
    if (CanThrowGrenade() && grenadeChance != 0.0f) {
        grenadeChance *= character.skills[4];
        if (!(MathFunRandomReal(0.0f, MaxGrenadeChance) >= grenadeChance))
            ThrowGrenade();
    }
    if (!wantAmmo && !wantHealth && !wantWeapon) {
        if (enemyInView->inView)
            ChangeState((eBotState)2, "Got Pickup");
        else
            ChangeState((eBotState)1, "Got Pickup");
        return 0;
    }
    if (GoalReached()) {
        if (enemyInView->inView)
            ChangeState((eBotState)2, "Failed to get Pick Up?");
        else
            ChangeState((eBotState)1, "Failed to get Pick Up?");
        return 0;
    }
    return 1;
}

void CBotObject::BS_Enter_Chase() {
    if (!enemyInView) {
        ChangeState((eBotState)1, (char *)enemyDead);
        return;
    }
    SetMoveState((eBotMoveState)2);
    objectiveType = 6;
    CalcAStarPath(enemyInView->position, 0);
    cover.pathStep = -1;
}
