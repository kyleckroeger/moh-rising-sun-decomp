// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"
#include "ObjCreate.h"
#include "MathFun.h"
extern int g_bUseWeaponSet;

static inline void ResetAmmo(CWeapon *weapon, int amount) {
    if (amount > weapon->properties->infoValue1)
        amount = weapon->properties->infoValue1;
    weapon->reserveAmmo = amount;
    weapon->loadedAmmo = 0;
    weapon->DoneReloading();
}

void CBotObject::ClearBotData() {
    static float s_BotHPMax = 100.0f;
    field1f00 = 30;
    field1f04 = 0;
    wantAmmo = 0;
    wantHealth = 0;
    coverTimers[0] = 0.0f;
    wantWeapon = 0;
    coverTimers[1] = 0.0f;
    coverTimers[2] = 0.0f;
    lookTargetExpireTime = 0.0f;
    aiObject->SetAIStatusVar((aistatus_var)11, 0);
    ((CAISoldierObject *)aiObject)->maxHealth = s_BotHPMax;
    ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints = ((CAISoldierObject *)aiObject)->maxHealth;
    if (g_bUseWeaponSet)
        ResetWeaponSet();
    else {
        CSoldierObject *soldier = (CSoldierObject *)this;
        ResetAmmo(soldier->GetWeapon(0), 99);
        ResetAmmo(soldier->GetWeapon(1), 120);
        ResetAmmo(soldier->GetWeapon(2), 20);
        ResetAmmo(soldier->GetWeapon(3), 32);
    }
    reactionTime = 0.0f;
    field1e70 = 0.0f;
    field1e74 = -1.0f;
    previousEnemy = enemyInView = 0;
    for (int i = 0; i < 8; ++i) {
        EnemyInfo &info = GetEnemyInfo(i);
        info.inView = false;
        info.damage = 0.0f;
        info.lastSeenTime = -1.0f;
        info.lastMovedTime = 0.0f;
    }
    stuckFrames = 0;
    aimStart = 0.0f;
    soundTime = -99.0f;
    mmgIndex = -1;
    currentCampingPoint = -1;
    boredDelay = MathFunRandomReal(15.0f, 30.0f) * character.skills[2] + 5.0f;
    field1b60.Zero();
    thinkCountdown = 0;
    grenadeDelay = -1.0f;
    grenadePending = 0;
    reloadEndTime = -1.0f;
}
