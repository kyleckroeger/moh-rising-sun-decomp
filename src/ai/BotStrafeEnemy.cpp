// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Weapon.h"
#include "SceneObjects.h"
#include "MathFun.h"
#include <stdlib.h>

int IsPointVisible(const CVector3 &, const CVector3 &);

int CBotObject::CanThrowGrenade() {
    if (grenadeDelay >= 0.0f || grenadePending)
        return 0;
    CWeapon *weapon = (CWeapon *)GetGrenade();
    if (weapon && weapon->reserveAmmo > 0 && weapon->field_310 <= 0.0f)
        return 1;
    return 0;
}

void CBotObject::StrafeEnemy() {
    static int CrouchChance = 128;
    CVector3 position(aiObject->physics.position);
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

int MathFunRandomSign();
bool ClipLineToBorderEdge(CAreaPathNode *, CVector3 &, CVector3 &, CAreaPathNode **);

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline void Extend(CVector3 &out, const CVector3 &origin, const CVector3 &direction, float distance) {
    Scale(out, direction, distance);
    out += origin;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

// The last four-byte constant is followed immediately by Init's radius.
// Keep it separate from the eight-aligned integer conversion.
static const float zeroDistance[] __attribute__((section(".rodata.distance"))) = {0.0f};

void CBotObject::SetStrafeTarget() {
    static float MinFwd = 1.0f;
    static float MaxFwd = 7.0f;
    static float MinSide = 1.0f;
    static float MaxSide = 8.0f;
    SetMoveState((eBotMoveState)2);
    float range = weapons[currentWeaponIndex].GetIdealRange(&character);
    float error = enemyInView->distance - range;
    CVector3 origin(aiObject->physics.position);
    CVector3 target(enemyInView->position);
    CVector3 forward, right;
    ((ISceneNode *)this)->GetForward(forward);
    ((ISceneNode *)this)->GetRightward(right);
    CVector3 step;
    float sign = MathFunRandomSign();
    float ahead = MathFunRandomReal(MinFwd, MaxFwd);
    if (!(error >= zeroDistance[0]))
        ahead = -ahead;
    float side = MathFunRandomReal(MinSide, MaxSide) * sign;
    for (int i = 0; i < 4; ++i) {
        CVector3 lateral;
        Scale(lateral, right, side);
        Extend(step, lateral, forward, ahead);
        CVector3 end;
        Add(end, origin, step);
        int valid = 1;
        CAreaPathNode *node;
        if (ClipLineToBorderEdge((CAreaPathNode *)GetCurrentPathNode(), origin, end, &node) &&
            AIPathFinding::IsPointOnNetwork(end))
            valid = origin.DistanceSquaredXY(end) >= 1.0f;
        if (valid && !::IsPointVisible(end, target))
            valid = 0;
        if (valid) {
            CalcAStarPath(end, 0);
            break;
        }
        if (i == 0)
            side = -side;
        else if (i == 1)
            side = zeroDistance[0];
        else if (i == 2)
            ahead = -ahead;
        else
            CalcAStarPath(end, 0);
    }
}
