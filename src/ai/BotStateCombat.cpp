// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include <stdlib.h>
#include "AIBot.h"
#include "BotStateMessages.h"
#include "MathFun.h"
#include "AISplinePath.h"
#include "SceneNode.h"

int FindCover2(int, const CVector3 &, CBotObject *, sCoverData &);
void DebugMsg(const char *, ...);
extern "C" float sqrtf(float);
int MathFunRandomSignOrZero();

extern float g_ftPeekReachedDistSq;
extern float LookToSoundTime;
extern float damageDistanceFactor __asm__("DAMAGE_CDIST_FACTOR.6279");
extern float strafeChaseDelay __asm__("STRAFE_CHASE_DELAY.6280");
extern float grenadeChance __asm__("CombatGrenadeChance.6281");

// Reused from the messages of the retreat and camp handlers.
static const char enemyDead[] __attribute__((section(".rodata.dead"), aligned(4))) = "EnemyDead";
static const char combatRetreat[] __attribute__((section(".rodata.combatRetreat"), aligned(4))) = "Combat Retreat";

// Whether the walk has run off its node list with no pending step. Name inferred; inlined in its callers.
static inline int PathWalkEnded(CAIAreaPathFinding &path) {
    int ended = 0;
    if (path.pathFinished || path.currentNode == path.goalNode)
        ended = 1;
    return ended;
}

int CBotObject::BS_Combat() {
    // The first switch can change combatMode. Dispatch again to act on the
    // new mode within this update.
    int stopPath = 0;
    if (!enemyInView) {
        ChangeState(BotStateGoto, (char *)enemyDead);
        return 0;
    }
    if (WantToRetreat()) {
        ChangeState(BotStateRetreat, (char *)combatRetreat);
        return 0;
    }

    CVector3 here, enemy, delta;
    float distance = 0.0f;
    ((ISceneNode *)this)->GetPosition(here);
    enemy = enemyInView->position;
    delta = here;
    delta -= enemy;
    distance = sqrtf(delta.LengthSquared());
    float toCover = 0.0f;
    float threshold = reactionTime * damageDistanceFactor + 12.0f;
    if (combatMode > 2)
        cover.pathStep = -1;
    if (!(enemyInView->position.DistanceSquaredXY(here) >= 16.0f)) {
        SetMoveState((eBotMoveState)2);
        if (combatMode != 4) {
            combatMode = 4;
            SetStrafeTarget();
        }
    }

    if (combatMode == 8) {
        if (!WantToStrafe()) {
            combatMode = 0;
        } else {
            SetStrafeTarget();
            combatMode = 4;
        }
    } else {
        switch (combatMode) {
        case 0:
        case 1:
        case 2:
        case 5:
        case 6:
        case 7:
            if (combatMode == 2) {
                int danger = WithinGrenadeBlastRadius();
                if ((!(distance >= threshold) && reactionTime > 0.0f) || danger || forceCoverMove) {
                    if (WantToStrafe()) {
                        SetStrafeTarget();
                        combatMode = 4;
                    } else if (!(rand() & 3) || danger || forceCoverMove) {
                        combatMode = 0;
                    } else {
                        reactionTime = 0.0f;
                    }
                }
            }
            if (combatMode == 1)
                CheckForNearbyPowerups();
            if (coverTimers[0] != 0.0f) {
                if (!EnemyInView()) {
                    if (!(GetClock() <= coverTimers[0])) {
                        coverTimers[0] = 0.0f;
                        if (ChaseDecision(true))
                            return 0;
                    } else if (EnemyJustGoneOutOfSight() && ChaseDecision(false))
                        return 0;
                } else {
                    coverTimers[0] = 0.0f;
                }
            }
            if (coverTimers[1] != 0.0f && EnemyInView())
                coverTimers[1] = 0.0f;
            break;
        case 4:
            if (!EnemyInView() && !(GetClock() <= enemyInView->lastSeenTime + strafeChaseDelay) &&
                ChaseDecision(true))
                return 0;
            break;
        }
    }

    switch (combatMode) {
    case 0: {
        SetMoveState((eBotMoveState)2);
        CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
        int found = 0;
        if (node)
            found = FindCover2(AIPathFinding::GetIndexByPathNode(node), enemyInView->position, this, cover);
        if (found) {
            CAreaPathNode *goal = AIPathFinding::GetPathNodeByIndex(cover.pathNode);
            CalcAStarPath(cover.positions[cover.index], goal);
            stopPath = 0;
            cover.coverPending = 1;
            combatMode = 1;
        } else {
            DebugMsg("Bot %d - Couldn't find cover pt!\n", botId);
            if (enemyInView->inView) {
                SetStrafeTarget();
                combatMode = 4;
            } else {
                ChangeState(BotStateChase, "Can't find cover - Lost sight of enemy");
                return 0;
            }
        }
        break;
    }
    case 1:
        toCover = here.DistanceSquaredXY(aiObject->areaPathFinding.destination);
        if (cover.index == 0 || cover.index == 4 || enemyInView->inView || enemyInView->damage > 0.0f ||
            !(toCover >= 16.0f))
            SetLookTarget(enemyInView->position);
        else
            LookAlongPath();
        if (toCover < 0.25f || !FollowingAStar()) {
            SetMoveState((eBotMoveState)0);
            int habit = (signed char)cover.crouchHabit;
            if (habit == 1)
                crouching = 1;
            else if (!(MathFunRandomReal(0.0f, 1.25f) >= character.skills[6]))
                crouching = 1;
            cover.coverPending = 1;
            combatMode = 2;
            UpdateThreatDirections();
            SetLookTarget(enemyInView->position);
        } else {
            SetMoveState((eBotMoveState)2);
        }
        combatPeekMode = 3;
        stopPath = 0;
        break;
    case 2:
        stopPath = 1;
        if (!EnemyInView()) {
            if (coverTimers[1] == 0.0f)
                coverTimers[1] = GetClock() + 6.0f;
            if (coverTimers[0] == 0.0f)
                coverTimers[0] = GetClock() + 10.0f;
        } else {
            SetLookTarget(enemyInView->position);
        }
        if (coverTimers[1] != 0.0f && !(GetClock() <= coverTimers[1])) {
            coverTimers[1] = 0.0f;
            combatPeekMode = MathFunRandomSignOrZero() + 1;
        }
        switch (combatPeekMode) {
        case 0:
            UpdateLookDir();
            SetMoveState((eBotMoveState)0);
            if (EnemyInView())
                combatPeekMode = 3;
            break;
        case 1:
            combatMode = 0;
            break;
        case 2:
            SetMoveState((eBotMoveState)1);
            stopPath = 0;
            UpdateCoverMovement();
            combatMode = 1;
            break;
        case 3:
            if (MoveToPeekPosition()) {
                stopPath = 1;
                SetMoveState((eBotMoveState)1);
            } else {
                combatMode = 0;
            }
            break;
        }
        break;
    case 4:
        SetLookTarget(enemyInView->position);
        StrafeEnemy();
        break;
    case 5:
    case 6:
    case 7: {
        if (combatMode == 6 && g_BotMan.GetMMG(mmgIndex)->IsInUse()) {
            ChangeState(BotStateCombat, (char *)mmgBusy);
            return 0;
        }
        SetMoveState((eBotMoveState)2);
        stopPath = 0;
        CVector3 where(aiObject->physics.position);
        if (PathWalkEnded(aiObject->areaPathFinding) && !aiObject->areaPathFinding.followLink &&
            aiObject->areaPathFinding.walkPhase != 2 &&
            !(aiObject->areaPathFinding.destination.DistanceSquaredXY(where) >= 0.25f)) {
            if (combatMode == 5) {
                combatMode = 0;
            } else if (combatMode == 7) {
                combatMode = 4;
                SetStrafeTarget();
            } else {
                ChangeState(BotStateUseMMG, (char *)usingMMG);
            }
        }
        break;
    }
    }

    if (stopPath) {
        aiObject->areaPathFinding.StopAStarPathWalk();
        if (!(here.DistanceSquaredXY(moveTarget) > g_ftPeekReachedDistSq))
            SetMoveState((eBotMoveState)0);
    }
    if (enemyInView->inView || !(enemyInView->damage <= 0.0f))
        SetLookTarget(enemyInView->position);
    if (EnemyInView()) {
        FireAtEnemy();
        if (!(reactionTime > 0.0f) && combatMode == 1 && !(toCover <= 25.0f) &&
            !WithinGrenadeBlastRadius() && !forceCoverMove)
            SetMoveState((eBotMoveState)0);
        enemyOutOfSightFrames = 0;
    } else {
        ++enemyOutOfSightFrames;
        if (!(GetClock() >= soundTime + LookToSoundTime))
            SetLookTarget(soundPosition);
    }
    if (CanThrowGrenade() &&
        (EnemyInView() || !(GetClock() >= enemyInView->lastSeenTime + 2.0f)) &&
        !(MathFunRandomReal(0.0f, grenadeChance) >= character.skills[4]))
        ThrowGrenade();
    return 1;
}
