// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "SceneObjects.h"
#include "MathFun.h"
#include <stdlib.h>

int IsPointVisible(const CVector3 &, const CVector3 &);

void CBotObject::StrafeEnemy() {
    static int CrouchChance = 128;
    CVector3 position(aiObject->position);
    float distance = aiObject->areaPathFinding.destination.DistanceSquaredXY(position);
    if (WithinGrenadeBlastRadius())
        SetMoveState((eBotMoveState)2);
    CSoldierObject *soldier = (CSoldierObject *)this;
    if (distance < 0.25f || !FollowingAStar()) {
        float health = GetHealthPercent();
        if (!(health >= 99.0f)) {
            CVector3 pack;
            float d = g_BotMan.FindClosestHealthPack(this, pack);
            if (!(d <= 0.0f)) {
                float range = (100.0f - health) * 0.25f + 10.0f;
                if (!(d >= range * range) && ::IsPointVisible(pack, enemyInView->position)) {
                    CalcAStarPath(pack, 0);
                    combatMode = 7;
                    SetMoveState((eBotMoveState)2);
                    return;
                }
            }
        }

        float skill = character.field44;
        float minMove = 0.1f;
        float maxMove = skill * 4.0f + 1.0f;
        float pause = 1.0f - skill;
        float minPause = pause * pause * 10.0f;
        float maxPause = skill * 25.0f + 1.0f;
        if (!moveState) {
            if (GetClock() > combatTimer || soldier->IsCurrentWeaponReloading() || reactionTime > 0.0f ||
                WithinGrenadeBlastRadius() || forceCoverMove) {
                SetStrafeTarget();
                float delay = MathFunRandomReal(minMove, maxMove);
                combatTimer = GetClock() + delay;
            }
        } else {
            if (!WantToStrafe()) {
                combatMode = 0;
                coverTimers[0] = 0.0f;
                coverTimers[1] = 0.0f;
                coverTimers[2] = 0.0f;
                return;
            }
            if (!(reactionTime > 0.0f) && !(GetClock() <= combatTimer) && !soldier->IsCurrentWeaponReloading() &&
                !WithinGrenadeBlastRadius()) {
                SetMoveState((eBotMoveState)0);
                float delay = MathFunRandomReal(minPause, maxPause);
                combatTimer = GetClock() + delay;
                if ((rand() & 255) < CrouchChance)
                    crouching = 1;
            } else {
                SetStrafeTarget();
            }
        }
    }
    if (moveState && soldier->groundCheckPending) {
        float chance = character.skills[5];
        if (soldier->IsCurrentWeaponReloading())
            chance *= 10.0f;
        if (!(MathFunRandomReal(0.0f, 50.0f) >= chance))
            Jump();
    }
}
