// AI-assisted reconstruction from GR8E69: the multiplayer bots' states (dead, goto, combat, retreat, chase, machine gun,
// camp and recover), their objectives and the searches for pickups, cover and teammates. Method names come from the
// symbol table; member names are inferred. See docs/Behaviors.md, docs/research/bot-weapons.md and
// docs/research/gameplay-linking.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AIBot.h"
#include <stdio.h>
#include "ObjCreate.h"
#include "SceneObjects.h"
#include "AISplinePath.h"
#include <stdlib.h>
#include "MathFun.h"
#include "SceneNode.h"
#include "ScriptTimers.h"
#include "ScriptRuntime.h"
#include "MatrixProduct.h"
#include "TriggerObject.h"
#include "Weapon.h"
#include "BotArea.h"
#include "MPWeaponSet.h"

extern "C" float sqrtf(float);
extern "C" float atan2f(float, float);
void DebugMsg(const char *, ...);
float MathFunRandomRealSigned(float, float);
long long MathFunRandomI64(long long, long long);
int MathFunRandomSign();
int MathFunRandomSignOrZero();
int StealthLook2(short, const CVector3 &, const CVector3 &, CVector3 &);
int FindCover2(int, const CVector3 &, CBotObject *, sCoverData &);
int FindThreatPoints2(int, float, CBotObject *);
int FindBotRespawn(CBotObject *, CMatrix &);
bool ClipLineToBorderEdge(CAreaPathNode *, CVector3 &, CVector3 &, CAreaPathNode **);
int IsPointVisible(const CVector3 &, const CVector3 &);

extern int g_bTeamDM;
extern int g_bUseWeaponSet;
extern int g_NumBotsCreated;
extern float g_ftMinAimDist;
extern float BOT_RUNSPEED;

// The event data of a damage message. Name inferred.
struct DamageEvent {
    unsigned int unknown00;
    float damage;
    unsigned char unknown08[24];
};

// The initial value shows the first two members; the names are inferred and no surviving function uses the object.
struct CoverPointView {
    CVector3 position;
    short index;
    unsigned char unknown12[14];
} __attribute__((aligned(16)));

float g_ftPeekReachedDistSq = 0.04f;
static float LookToSoundTime = 2.0f;
static float RESPAWN_DELAY = 6.0f;
static float DEATH_DELAY = 3.0f;
static char *s_pszStateName[] = { "Dead", "Goto", "Combat", "Retreat", "Chase", "UseMMG", "Camp/Ambush", "Recover" };
static int s_unknown22e0[2] = { 336, 452 }; // No surviving function uses it.
int g_ForceBotRespawn = -1;
static int s_unknown22ec = -1; // No surviving function uses it.
int g_ForceBotTargetLoc = 0;
int g_TargetSet = 0;
float g_ftX = 0.0f;
float g_ftY = 0.0f;
float g_ftZ = 0.0f;
static int s_nRepeatLastAStar = -1;
static int s_bRepeatingLastAStar = 0;
static char szStateChangeText[3][7][128];
static unsigned int s_nSCText[7];
CoverPointView g_CoverPt = { CVector3(0.0f, 0.0f, 0.0f), -1 };

// Stand-ins, down to RemovedDebugText. Proven: the original's constant pool holds these strings in this order, and its
// data the two unused values above and the five below. No surviving function uses them, so the linker removed the bots'
// debug text. The names' order is that of objectiveType, combatMode and combatPeekMode. The functions' names, their
// bodies and the use of the values are guessed.
static char *GetObjectiveName(int objective) {
    switch (objective) {
    case 0: return "Health";
    case 1: return "Ammo";
    case 2: return "Weapon";
    case 3: return "Camp";
    case 4: return "Explore";
    case 5: return "MMG";
    case 6: return "FindEnemy";
    case 7: return "AssistTeammate";
    case 8: return "FollowTeammate";
    }
    return 0;
}

static char *GetCombatModeName(int mode) {
    switch (mode) {
    case 0: return "FindCover";
    case 1: return "MoveToCover";
    case 2: return "ReachedCover";
    case 4: return "Strafe";
    case 5: return "Collect Powerup";
    case 6: return "GotoMMG";
    case 7: return "Strafe / Collect Powerup";
    case 8: return "None";
    }
    return 0;
}

static char *GetPeekModeName(int mode) {
    switch (mode) {
    case 0: return "CheckThreatPoints";
    case 1: return "SwitchCoverPoint";
    case 2: return "SwitchCoverSide";
    case 3: return "MoveToPeek";
    }
    return 0;
}

static char *GetTeamName(int team) {
    switch (team) {
    case 0: return "Neutral";
    case 1: return "Ally";
    case 2: return "German";
    }
    return 0;
}

void RemovedDebugText(CBotObject *bot) {
    static short area[4] = { 32, 32, 230, 16 };
    static int unknown2314 = 544;
    static unsigned int unknown2318 = 0x80000000;
    static int unknown231c = 0;
    CVector3 where;
    ((ISceneNode *)bot)->GetPosition(where);
    int x = s_unknown22e0[0] + area[0] + unknown2314 + unknown2318 + unknown231c + s_unknown22ec;
    DebugMsg("%s \t \t A* Network - %d", s_pszStateName[0], bot->aiObject->areaPathFinding.onNetwork);
    DebugMsg("BOT - %d \t HP = %d \tTeam = %s", bot->botId, x, GetTeamName(((IMovingSceneNode *)bot)->GetTeam()));
    DebugMsg("State: \t%s", s_pszStateName[bot->fireBlockState]);
    DebugMsg(": \t%s", GetObjectiveName(bot->objectiveType));
    DebugMsg(" : \t%s \t\t%f", GetCombatModeName(bot->combatMode), bot->reactionTime);
    DebugMsg(" : \t%s", GetPeekModeName(bot->combatPeekMode));
    DebugMsg("CoverState: \t%s", GetPeekModeName(bot->cover.index));
    DebugMsg("Weapon: \t%s", GetObjectiveName(bot->currentWeaponIndex));
    DebugMsg("Ammo= \t% d / %d", x, x);
    DebugMsg("DamageRate = %f\n", bot->reactionTime);
    DebugMsg("CurrentNode = %d\n", x);
    DebugMsg("ClosestPathNode = %d\n", x);
    if (where.z != 0.0f)
        DebugMsg("Pos = %d, %d, %d\n", (int)where.x, (int)where.y, (int)where.z);
}

static inline void OffsetTarget(const CVector3 &origin, const CVector3 &offset, CVector3 &target) {
    target.x = origin.x + offset.x;
    target.y = origin.y + offset.y;
    target.z = origin.z + offset.z;
}

void CBotObject::StealthLook() {
    static int bStealthLookTest = 1;
    static float LookDist = 25.0f;
    if (!bStealthLookTest)
        return;
    if (fireBlockState != BotStateGoto && fireBlockState != BotStateRetreat && fireBlockState != BotStateChase)
        return;
    if (!lookAlongPath || aiObject->areaPathFinding.walkPending)
        return;

    CVector3 look, origin, direction;
    ((ISceneNode *)this)->GetPosition(origin);
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    if (!node)
        return;
    int index = AIPathFinding::GetIndexByPathNode(node);
    direction.x = moveTarget.x - origin.x;
    direction.y = moveTarget.y - origin.y;
    direction.z = 0.0f;
    float length = sqrtf(direction.LengthSquaredXY());
    if (length != 0.0f)
        direction *= 1.0f / length;
    if (StealthLook2(index, direction, origin, look)) {
        CVector3 target;
        look *= LookDist;
        OffsetTarget(origin, look, target);
        SetLookTarget(target);
    }
}

void BotDead(CBotObject *bot) {
    if (bot)
        bot->ChangeState((eBotState)0, "Dead!");
}

void CBotObject::InitStates() {
    stateUpdates[BotStateDead] = &CBotObject::BS_Dead;
    stateUpdates[BotStateGoto] = &CBotObject::BS_Goto;
    stateUpdates[BotStateCombat] = &CBotObject::BS_Combat;
    stateUpdates[BotStateRetreat] = &CBotObject::BS_Retreat;
    stateUpdates[BotStateChase] = &CBotObject::BS_Chase;
    stateUpdates[BotStateUseMMG] = &CBotObject::BS_UseMMG;
    stateUpdates[BotStateCamp] = &CBotObject::BS_Camp;
    stateUpdates[BotStateRecover] = &CBotObject::BS_Recover;
    for (int i = 0; i < 8; ++i) {
        stateEntries[i] = 0;
        stateExits[i] = 0;
    }
    stateEntries[BotStateDead] = &CBotObject::BS_Enter_Dead;
    stateEntries[BotStateGoto] = &CBotObject::BS_Enter_Goto;
    stateEntries[BotStateCombat] = &CBotObject::BS_Enter_Combat;
    stateEntries[BotStateChase] = &CBotObject::BS_Enter_Chase;
    stateEntries[BotStateRetreat] = &CBotObject::BS_Enter_Retreat;
    stateEntries[BotStateUseMMG] = &CBotObject::BS_Enter_UseMMG;
    stateEntries[BotStateCamp] = &CBotObject::BS_Enter_Camp;
    stateEntries[BotStateRecover] = &CBotObject::BS_Enter_Recover;
    stateExits[BotStateUseMMG] = &CBotObject::BS_Exit_UseMMG;
    stateExits[BotStateCamp] = &CBotObject::BS_Exit_Camp;

    wantWeapon = wantHealth = wantAmmo = 0;
    ChangeState(BotStateDead, "Begin");
}

void CBotObject::ChangeState(eBotState state, char *reason) {
    static int bBotDebugText = 0;
    if (bBotDebugText)
        DebugMsg("%s: %s : ->%s\n", s_pszStateName[fireBlockState], reason, s_pszStateName[state]);

    ++s_nSCText[botId];
    if (s_nSCText[botId] > 2)
        s_nSCText[botId] = 0;
    sprintf(szStateChangeText[s_nSCText[botId]][botId], "%s: \t%s : ->%s",
            s_pszStateName[fireBlockState], reason, s_pszStateName[state]);

    if (stateExits[fireBlockState])
        (this->*stateExits[fireBlockState])();
    fireBlockState = state;
    if (stateEntries[state])
        (this->*stateEntries[state])();
    campStartTime = GetClock();
}

void CBotObject::ProcessState() {
    static int ForceRespawn = -1;
    static float BotHealth = 0.0f;
    if (ForceRespawn != -1) {
        g_ForceBotRespawn = ForceRespawn;
        ForceRespawn = -1;
        ChangeState(BotStateDead, "Force Respawn");
        respawnTime = GetClock();
    }
    if (BotHealth != 0.0f) {
        ((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints = BotHealth;
        BotHealth = 0.0f;
    }
    if (enemyInView && enemyInView->ai->GetAIStatusVar((aistatus_var)11))
        enemyInView = 0;

    if (!g_ForceBotTargetLoc)
        (this->*stateUpdates[fireBlockState])();
    StealthLook();

    if (s_nRepeatLastAStar == botId) {
        s_bRepeatingLastAStar = 1;
        position = repeatStart;
        aiObject->physics.position = repeatStart;
        aiObject->areaPathFinding.positionValid = 0;
        CAreaPathNode *start = 0;
        if (repeatStartNode != -1)
            start = AIPathFinding::GetPathNodeByIndex(repeatStartNode);
        aiObject->areaPathFinding.currentNode = start;
        CAreaPathNode *goal = 0;
        if (repeatGoalNode != -1)
            goal = AIPathFinding::GetPathNodeByIndex(repeatGoalNode);
        CalcAStarPath(repeatGoal, goal);
        fireBlockState = BotStateGoto;
        s_nRepeatLastAStar = -1;
    }

    if (g_ForceBotTargetLoc) {
        if (!g_TargetSet) {
            CVector3 target;
            target.Set(g_ftX, g_ftY, g_ftZ);
            g_TargetSet = 1;
            CalcAStarPath(target, 0);
        } else {
            SetMoveState((eBotMoveState)1);
            ((CAnimObject *)this)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
        }
    } else {
        g_TargetSet = 0;
    }
}

void CBotObject::BS_Enter_Dead() {
    SetMoveState((eBotMoveState)0);
    StopAStar();
    aiObject->SetAIStatusVar((aistatus_var)11, 1);
    respawnTime = GetClock() + RESPAWN_DELAY;
    wantAmmo = 0;
    wantHealth = 0;
    wantWeapon = 0;
    currentCampingPoint = -1;
    DropMPDumpObject();
}

int CBotObject::BS_Dead() {
    if (!(GetClock() <= respawnTime - RESPAWN_DELAY + DEATH_DELAY))
        position.z = -1000.0f;
    if (!(GetClock() <= respawnTime)) {
        if (Respawn()) {
            ClearBotData();
            ChangeState((eBotState)1, "ReSpawn");
        }
    }
    return 1;
}

void CBotObject::BS_Enter_Goto() {
    SetMoveState((eBotMoveState)2);
    SetNewObjectivePos();
    cover.pathStep = -1;
}

int CBotObject::BS_Goto() {
    if (!goalWalking && !(GetClock() >= campStartTime + 3.0f))
        SetMoveState((eBotMoveState)0);
    else
        SetMoveState((eBotMoveState)2);
    if (EnemyInView()) {
        SetLookTarget(enemyInView->position);
        FireAtEnemy();
    } else {
        LookAlongPath();
        if (fireBlockState == BotStateGoto && !(GetClock() >= soundTime + LookToSoundTime))
            SetLookTarget(soundPosition);
        if (objectiveType == 7 && followTarget) {
            CVector3 where(aiObject->physics.position);
            if (!(aiObject->areaPathFinding.destination.DistanceSquaredXY(where) >= 100.0f) &&
                followTarget->enemyInView)
                SetLookTarget(followTarget->enemyInView->position);
        } else if (g_bTeamDM && (objectiveType == 3 || objectiveType == 4 || objectiveType == 5) &&
                   --thinkCountdown <= 0) {
            thinkCountdown = 30;
            if (AssistTeammate())
                return 0;
        }
    }

    if (objectiveType == 8 && --thinkCountdown <= 0 && !aiObject->areaPathFinding.walkPending) {
        thinkCountdown = 90;
        if (!CalcAStarPath(GetFollowTeammatePos(), 0)) {
            ChangeState(BotStateGoto, "Follow Teammate failed");
            return 0;
        }
    }
    if (GoalReached()) {
        if (objectiveType != 3)
            currentCampingPoint = -1;
        else
            mmgIndex = -1;
        if (objectiveType == 5)
            ChangeState(BotStateUseMMG, "Using MMG");
        else if (objectiveType == 3)
            ChangeState(BotStateCamp, "Reached camping spot");
        else
            ChangeState(BotStateGoto, "Reached Goal");
        s_bRepeatingLastAStar = 0;
        return 0;
    }
    if (s_bRepeatingLastAStar)
        return 1;
    if (eventCount) {
        ChangeState(BotStateCombat, "Hit by Bullet");
        return 0;
    }
    if (eventIndex && fireBlockState == BotStateChase && enemyInView) {
        enemyInView->position = soundPosition;
        ChangeState(BotStateChase, "Chase- Heard Sound");
        return 0;
    }
    if (EnemyInView()) {
        ChangeState(BotStateCombat, "Enemy Spotted");
        return 0;
    }
    if (objectiveType == 5 && g_BotMan.GetMMG(mmgIndex)->IsInUse()) {
        ChangeState(BotStateGoto, "Target MMG in use");
        return 0;
    }
    if (objectiveType == 3 && g_BotMan.CampingPointInUseByTeammate(this, currentCampingPoint)) {
        ChangeState(BotStateGoto, "Target Camping Point in use");
        return 0;
    }
    return 1;
}

void CBotObject::BS_Enter_Combat() {
    combatMode = 8;
    aiObject->areaPathFinding.StopAStarPathWalk();
    currentCampingPoint = -1;
    mmgIndex = -1;
    cover.pathStep = -1;
    enemyOutOfSightFrames = 0;
    combatTimer = -1.0f;
}

// Whether the walk has run off its node list with no pending step. Name inferred; inlined in its callers.
static inline int PathWalkEnded(CAIAreaPathFinding &path) {
    int ended = 0;
    if (path.pathFinished || path.currentNode == path.goalNode)
        ended = 1;
    return ended;
}

int CBotObject::BS_Combat() {
    static float DAMAGE_CDIST_FACTOR = 4.0f;
    static float STRAFE_CHASE_DELAY = 1.5f;
    static float CombatGrenadeChance = 50.0f;
    // The first switch can change combatMode. Dispatch again to act on the
    // new mode within this update.
    int stopPath = 0;
    if (!enemyInView) {
        ChangeState(BotStateGoto, "EnemyDead");
        return 0;
    }
    if (WantToRetreat()) {
        ChangeState(BotStateRetreat, "Combat Retreat");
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
    float threshold = reactionTime * DAMAGE_CDIST_FACTOR + 12.0f;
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
            if (!EnemyInView() && !(GetClock() <= enemyInView->lastSeenTime + STRAFE_CHASE_DELAY) &&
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
            ChangeState(BotStateCombat, "Target MMG in use");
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
                ChangeState(BotStateUseMMG, "Using MMG");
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
        !(MathFunRandomReal(0.0f, CombatGrenadeChance) >= character.skills[4]))
        ThrowGrenade();
    return 1;
}

void CBotObject::BS_Enter_Retreat() {
    SetMoveState((eBotMoveState)2);
    cover.pathStep = -1;
    if (!enemyInView) {
        ChangeState((eBotState)1, "EnemyDead");
        return;
    }
    retreatFrom = enemyInView->position;
}

int CBotObject::BS_Retreat() {
    static float LookHoldTime = 8.0f;
    static float MaxGrenadeChance = 20.0f;
    if (!enemyInView) {
        ChangeState((eBotState)1, "EnemyDead");
        return 0;
    }
    CSoldierObject *soldier = (CSoldierObject *)this;
    if (soldier->onGround && enemyInView->inView) {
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
        ChangeState((eBotState)1, "EnemyDead");
        return;
    }
    SetMoveState((eBotMoveState)2);
    objectiveType = 6;
    CalcAStarPath(enemyInView->position, 0);
    cover.pathStep = -1;
}

int CBotObject::BS_Chase() {
    LookAlongPath();
    BS_Goto();
    return 1;
}

void CBotObject::BS_Enter_UseMMG() {
    campStartTime = GetClock();
    MMG_Info *mmg = g_BotMan.GetMMG(mmgIndex);
    ISceneNode *gun = (ISceneNode *)mmg->gun;
    mmg->SetInUse(true);
    BSObjectTriggerEvent(scriptObject, 366, 0, 0, false);
    SetMoveState((eBotMoveState)0);
    CSoldierObject *soldier = (CSoldierObject *)this;
    soldier->attachSlots[soldier->GetAttachPoint("rt_hand")].active = 0;
    CVector3 position, forward;
    gun->GetPosition(position);
    gun->GetForward(forward);
    position += forward;
    SetLookTarget(position);
    nextLookTime = -1.0f;
}

void CBotObject::BS_Exit_UseMMG() {
    CSoldierObject *soldier = (CSoldierObject *)this;
    soldier->attachSlots[soldier->GetAttachPoint("rt_hand")].active = 1;
    g_BotMan.GetMMG(mmgIndex)->SetInUse(false);
    BSObjectTriggerEvent(scriptObject, 367, 0, 0, false);
    reloadEndTime = -1.0f;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline float Wrap(float turn) {
    float low = -3.14159265f;
    float high = 3.14159265f;
    if (!(turn <= high)) {
        do {
            turn -= 6.28318531f;
        } while (turn > high);
    }
    if (!(turn >= low)) {
        do {
            turn += 6.28318531f;
        } while (turn < low);
    }
    return turn;
}

int CBotObject::BS_UseMMG() {
    static float MG_AimHeight = 0.8f;
    static float MMGLead = 4.0f;
    static float MMG_Aim_Factor = 0.01f;
    MMG_Info *mmg = g_BotMan.GetMMG(mmgIndex);
    IMovingSceneNode *gun = (IMovingSceneNode *)mmg->gun;
    bool look = false, heard = false, outside = false;
    float z = position.z;
    position = mmg->position;
    position.z = z;
    BSObject *script = (BSObject *)gun->GetScriptObject();
    CVector3 origin;
    script->nativeObject->GetPosition(origin);

    float yaw = 0.0f, pitch = 0.0f;
    if (EnemyInView()) {
        CVector3 target = enemyInView->position;
        CVector3 lead = enemyInView->displacement;
        lead *= MMGLead;
        target += lead;
        target.z += MG_AimHeight;
        CVector3 aim = target;
        float offset = aimOffset;
        CVector3 right;
        ((ISceneNode *)this)->GetRightward(right);
        float distance = enemyInView->distance;
        if (!(distance >= g_ftMinAimDist))
            distance = g_ftMinAimDist;
        right *= offset * MMG_Aim_Factor * distance;
        aim += right;
        aiObject->targeting.SetLastSeenTargetPosition(aim);
        CVector3 dir;
        Subtract(dir, target, mmg->position);
        yaw = atan2f(-dir.x, dir.y);
        pitch = atan2f(dir.z, sqrtf(dir.LengthSquared()));
        if (!TeammateInLOF(false))
            fireMMG = 1;
        look = true;
    } else if (!(GetClock() >= soundTime + LookToSoundTime)) {
        CVector3 dir;
        Subtract(dir, soundPosition, mmg->position);
        yaw = atan2f(-dir.x, dir.y);
        look = true;
        heard = true;
    } else if (!(GetClock() <= nextLookTime)) {
        look = true;
        float elapsed = -1.0f;
        if (enemyInView && enemyInView->lastSeenTime != -1.0f)
            elapsed = GetClock() - enemyInView->lastSeenTime;
        if (elapsed != -1.0f && !(MathFunRandomReal(0.0f, elapsed) >= 2.0f)) {
            CVector3 dir;
            Subtract(dir, enemyInView->position, mmg->position);
            yaw = atan2f(-dir.x, dir.y);
        } else {
            yaw = mmg->angleZ + MathFunRandomRealSigned(-mmg->horizontalLimit * 0.5f, mmg->horizontalLimit * 0.5f);
        }
        nextLookTime = GetClock() + MathFunRandomReal(1.0f, 4.0f);
    }

    if (look) {
        float turn = Wrap(yaw - mmg->angleZ);
        float lift = Wrap(pitch - mmg->angleY);
        if (!(turn <= mmg->horizontalLimit)) {
            yaw = mmg->angleZ + mmg->horizontalLimit;
            outside = true;
        } else if (!(turn >= -mmg->horizontalLimit)) {
            yaw = mmg->angleZ - mmg->horizontalLimit;
            outside = true;
        }
        if (!(lift <= mmg->verticalLimit)) {
            pitch = mmg->angleY + mmg->verticalLimit;
            outside = true;
        } else if (!(lift >= -mmg->verticalLimit)) {
            pitch = mmg->angleY - mmg->verticalLimit;
            outside = true;
        }
        CVector3 dir(0.0f, 10.0f, 0.0f);
        dir.RotateAboutX(pitch);
        dir.RotateAboutZ(yaw);
        CVector3 point;
        Add(point, mmg->position, dir);
        SetLookTarget(point);
    }

    CMatrix world;
    CMatrix x;
    CMatrix zRotation;
    x.BuildRotX(pitch);
    zRotation.BuildRotZ(((CAnimObject *)this)->yaw);
    MultiplyRows(world.row, x, zRotation);
    world.SetPos(origin);
    gun->SetTMLocalToWorld(world);
    if (WithinGrenadeBlastRadius()) {
        ChangeState((eBotState)2, "Grenade in range!\n");
        return 0;
    }
    if (outside && (EnemyInView() || heard)) {
        ChangeState((eBotState)2, "Enemy outside firecone\n");
        return 0;
    }
    if (BoredOfWaiting()) {
        ChangeState((eBotState)1, "Bored of waiting\n");
        return 0;
    }
    if (eventCount && !EnemyInView()) {
        ChangeState((eBotState)2, "Shot by out-of-view enemy\n");
        return 0;
    }
    float threshold = reactionTime + 25.0f;
    float hp = GetHealthPercent();
    if (!(hp >= threshold) && !(hp >= 50.0f)) {
        ChangeState((eBotState)2, "Low Health!");
        return 0;
    }
    return 1;
}

void CBotObject::BS_Enter_Camp() {
    SetMoveState((eBotMoveState)0);
    SetCampingLookat();
    int type = GetCurrentCampingPoint()->type;
    if (type == 0)
        crouching = 1;
    else if (type != 2 && MathFunRandomReal(0.0f, 1.0f) < character.skills[6])
        crouching = 1;
    else
        crouching = 0;
}

void CBotObject::BS_Exit_Camp() { crouching = 0; }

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
        ChangeState((eBotState)3, "Combat Retreat");
        return 0;
    }
    if (eventCount && !EnemyInView()) {
        ChangeState((eBotState)2, "Shot by out-of-view enemy\n");
        return 0;
    }
    if (BoredOfWaiting()) {
        ChangeState((eBotState)1, "Bored of waiting\n");
        return 0;
    }
    if (WithinGrenadeBlastRadius()) {
        ChangeState((eBotState)2, "Grenade in range!\n");
        return 0;
    }
    return 1;
}

void CBotObject::BS_Enter_Recover() {
    StopAStar();
    aiObject->areaPathFinding.walkPending = 0;
    SetMoveState((eBotMoveState)2);
    ((ISceneNode *)this)->GetPosition(recoveryPosition);
    freeFrames = 0;
    stuckFrames = 0;
    CVector3 forward;
    ((ISceneNode *)this)->GetForward(forward);
    Add(moveTarget, recoveryPosition, forward);
    if (!aiObject->areaPathFinding.onNetwork)
        recoveryNode = 0;
    else
        recoveryNode = GetCurrentPathNode();
}

int CBotObject::BS_Recover() {
    static float MIN_FREE_COUNT = 15.0f;
    static unsigned int DEATH_COUNT = 150;
    static DamageEvent Info;
    static float ROT_STEP = 0.1f;
    ++stuckFrames;
    if (recoveryCountdown) {
        --recoveryCountdown;
        stuckFrames = 0;
    }
    if (stuckFrames > DEATH_COUNT) {
        Info.damage = 100.0f;
        BSObjectTriggerEvent(scriptObject, 40, &Info, 0, false);
        return 0;
    }
    CVector3 position(aiObject->physics.position);
    CVector3 forward;
    ((ISceneNode *)this)->GetForward(forward);
    if (!(position.DistanceXY(recoveryPosition) >= BOT_RUNSPEED * 0.75f)) {
        forward.RotateAboutZ(ROT_STEP);
        Subtract(moveTarget, position, forward);
        Add(lookTarget, position, forward);
    } else {
        ++freeFrames;
        Subtract(moveTarget, position, forward);
        Add(lookTarget, position, forward);
        if (aiObject->areaPathFinding.onNetwork &&
            (!recoveryNode || (recoveryCountdown && freeFrames > MIN_FREE_COUNT) ||
             GetCurrentPathNode() != recoveryNode)) {
            ChangeState((eBotState)1, "Recovered");
            return 0;
        }
    }
    lookAlongPath = 1;
    recoveryPosition = position;
    return 1;
}

void CBotObject::SetCampingLookat() {
    static float LOOK_TIME = 2.5f;
    CampingPoint *point = GetCurrentCampingPoint();
    int index = rand() % point->lookatCount;
    if (index == campingLookat && point->lookatCount > 1)
        index = (index + 1U) % point->lookatCount;
    campingLookat = index;
    CVector3 *lookat = point->GetLookat(index);
    SetLookTarget(*lookat);
    float scale = lookat->w;
    float time = scale * MathFunRandomReal(0.0f, LOOK_TIME) + 1.0f;
    nextLookTime = GetClock() + time;
}

void CBotObject::SetNewObjectivePos() {
    static int MMG_Chance = 4;
    CVector3 where;
    if (g_bTeamDM) {
        teamCentre = g_BotMan.CalcTeamCentre(((IMovingSceneNode *)this)->GetTeam());
        if (AssistTeammate())
            return;
    }

    CWeapon *weapon;
    int count = 0;
    for (int i = 0; i < 4; ++i)
        if (weapons[i].weapon)
            ++count;
    if (count < (int)(4.5f - character.skills[0] * 3.0f)) {
        for (int i = 0; i < 4; ++i) {
            weapon = ((CSoldierObject *)this)->GetWeapon(i);
            if (!weapons[i].weapon && FindWeapon(&where, weapon)) {
                objectiveType = 2;
                if (CalcAStarPath(where, 0))
                    return;
            }
        }
    }
    if (!(((BSGO_Soldier *)aiObject->filter->GetBSGO())->scriptData.hitPoints >= ((CAISoldierObject *)aiObject)->maxHealth) &&
        FindHealth(&where)) {
        objectiveType = 0;
        if (CalcAStarPath(where, 0))
            return;
    }

    float least = MathFunRandomReal(0.25f, 0.5f) - character.skills[0] * 0.025f;
    int crc = -1;
    for (int i = 0; i < 5; ++i) {
        weapon = i == 4 ? (CWeapon *)GetGrenade() : ((CSoldierObject *)this)->GetWeapon(i);
        float ratio = 0.0f;
        if (weapon) {
            ratio = (float)(weapon->reserveAmmo + weapon->loadedAmmo) / weapon->properties->infoValue1;
            ratio *= MathFunRandomReal(1.0f, 2.0f);
            if (!(ratio >= least)) {
                least = ratio;
                crc = weapon->crc;
                lowAmmoWeaponCRC = crc;
            }
        }
    }
    if (crc >= 0 && FindAmmo(&where)) {
        objectiveType = 1;
        if (CalcAStarPath(where, 0))
            return;
    }

    if (g_bTeamDM && FollowTeammate())
        return;
    if (!(MathFunRandomReal(0.0f, 2.0f) >= character.skills[2])) {
        int point = g_BotMan.FindCampingPoint(this);
        if (point >= 0) {
            currentCampingPoint = point;
            objectiveType = 3;
            CalcAStarPath(GetCurrentCampingPoint()->position, 0);
            return;
        }
    }
    if (rand() % MMG_Chance == 0) {
        int index = g_BotMan.FindMMG(this);
        if (index >= 0) {
            mmgIndex = index;
            objectiveType = 5;
            CVector3 gun(g_BotMan.GetMMG(index)->position);
            CalcAStarPath(gun, 0);
            return;
        }
    }

    TriggerObject *start = 0;
    if (g_bTeamDM) {
        int team = ((IMovingSceneNode *)this)->GetTeam();
        for (int attempt = 0; attempt < 4; ++attempt) {
            start = &g_pTriggerObjects[g_playerStartIndices[rand() % g_numPlayerStarts]];
            if (start->GetInt("ID") - 1 != team)
                break;
        }
    } else {
        start = &g_pTriggerObjects[g_playerStartIndices[rand() % g_numPlayerStarts]];
    }
    start->GetPosition(where);
    objectiveType = 4;
    CalcAStarPath(where, 0);
}

int CBotObject::CalcAStarPath(const CVector3 &target, CAreaPathNode *node) {
    field1b60 = target;
    aiObject->locomotion.SetArbitraryWalkMPType(MovePointType3);
    aiObject->locomotion.arbitraryPosition = target;
    int found = aiObject->areaPathFinding.SetupBotAStarPathWalk(target, node);
    field1b60 = aiObject->areaPathFinding.destination;
    ((CAnimObject *)this)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
    if (found)
        aiObject->locomotion.walkType = PathWalkTypeAStar;
    else
        aiObject->locomotion.ClearWalkType();

    if (!s_bRepeatingLastAStar) {
        ((ISceneNode *)this)->GetPosition(repeatStart);
        repeatGoal = target;
        repeatStartNode = AIPathFinding::GetIndexByPathNode((CAreaPathNode *)GetCurrentPathNode());
        if (node)
            repeatGoalNode = AIPathFinding::GetIndexByPathNode(node);
        else
            repeatGoalNode = -1;
        repeatHasGoalNode = node != 0;
    }
    return found;
}

// Stand-in. Proven: the original's constant pool holds an 8.0f here that no surviving function uses, so the linker
// removed one. Its name and body are unknown.
static float RemovedFunction() { return 8.0f; }

int CBotObject::GoalReached() {
    if (!FollowingAStar())
        return 1;
    switch (objectiveType) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        if (PathWalkEnded(aiObject->areaPathFinding) && !aiObject->areaPathFinding.followLink &&
            aiObject->areaPathFinding.walkPhase != 2) {
            CVector3 where(aiObject->physics.position);
            if (!(aiObject->areaPathFinding.destination.DistanceSquaredXY(where) >= 0.25f))
                return 1;
        }
        break;
    case 8:
        if (PathWalkEnded(aiObject->areaPathFinding) && !aiObject->areaPathFinding.followLink &&
            aiObject->areaPathFinding.walkPhase != 2) {
            CVector3 where(aiObject->physics.position);
            if (!(aiObject->areaPathFinding.destination.DistanceSquaredXY(where) >= 9.0f))
                return 1;
        }
        break;
    }
    if (objectiveType == 7 && !followTarget->enemyInView)
        return 1;
    return 0;
}

// Decides whether the bot should leave the fight for a weapon, health or ammunition, and starts the walk there.
int CBotObject::WantToRetreat() {
    int forWeapons = RetreatForWeapons();
    if (forWeapons) {
        wantWeapon = 1;
        wantHealth = 0;
        wantAmmo = 0;
    } else {
        int forHealth = RetreatForHealth();
        if (forHealth) {
            wantWeapon = forWeapons;
            wantHealth = 1;
            wantAmmo = forWeapons;
        } else if (RetreatForAmmo()) {
            wantWeapon = forHealth;
            wantAmmo = 1;
            wantHealth = forHealth;
        }
    }
    if (wantWeapon) {
        int missing[4];
        CVector3 where;
        int count = 0;
        for (int i = 0; i < 4; i++) {
            if (!weapons[i].weapon) {
                missing[count] = i;
                count++;
            }
        }
        // The original takes the random value as the weapon slot and never reads the list it built.
        if (FindWeapon(&where, ((CSoldierObject *)this)->GetWeapon(MathFunRandomI64(0, count)))) {
            objectiveType = 2;
            CalcAStarPath(where, 0);
            return 1;
        }
    } else if (wantHealth) {
        CVector3 where;
        if (FindHealth(&where)) {
            objectiveType = 0;
            CalcAStarPath(where, 0);
            return 1;
        }
    } else if (wantAmmo) {
        CVector3 where;
        if (FindAmmo(&where)) {
            objectiveType = 1;
            CalcAStarPath(where, 0);
            return 1;
        }
    }
    return 0;
}

static inline CAIAreaPathFinding &Path(CAIObject *ai) { return ai->areaPathFinding; }

// Descriptive helper.
static inline void SetPosition(CAIObject *ai, const CVector3 &p) { ai->physics.position = p; }

int CBotObject::Respawn() {
    CMatrix transform;
    if (FindBotRespawn(this, transform)) {
        position = transform.GetPos();
        matrix.SetPos(position);
        static DamageEvent Info;
        Info.damage = 0.0f;
        BSObjectTriggerEvent(scriptObject, 40, &Info, 0, false);
        SetPosition(aiObject, transform.GetPos());
        Path(aiObject).positionValid = 0;
        Path(aiObject).startNode = 0;
        Path(aiObject).currentNode = 0;
        Path(aiObject).StopAStarPathWalk();
        DebugMsg("Bot %d respawned at ( %.1f, %.1f , %.1f )\n", botId, transform.GetPos().x, transform.GetPos().y, transform.GetPos().z);
        return 1;
    }
    DebugMsg("Waiting for free Respawn point!\n");
    return 0;
}

struct PickupChoice {
    CVector3 position;
    float distance;
    float alignment;
    int score;
    unsigned char unknown1c[4];
};

// Scoring walks the same array by byte offset, one whole record per iteration.
#define CHOICE_AT(array, offset) \
    (*reinterpret_cast<PickupChoice *>(reinterpret_cast<unsigned char *>(&(array)) + (offset)))

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

int CBotObject::FindHealth(CVector3 *where) {
    float best = 10000000.0f;
    float distance = 0.0f;
    int found = 0;
    CVector3 item, origin;
    PickupChoice choices[50];
    CVector3 enemy, away, delta;
    int count = 0;
    ((ISceneNode *)this)->GetPosition(origin);
    if (enemyInView) {
        enemy = enemyInView->position;
        away = origin;
        away -= enemy;
        Normalize(away);
    }
    for (DumpObject *obj = g_DumpObjectContainer.GetFirstDumpObject(); obj;
         obj = g_DumpObjectContainer.GetNextDumpObject(obj)) {
        if (obj->pickup.value20 == 1) {
            delta = origin;
            ((ISceneNode *)obj->object)->GetPosition(item);
            delta -= item;
            distance = sqrtf(delta.LengthSquared());
            TeamAdjustDistance(distance, item);
            distance -= obj->pickup.value00 * 0.33f;
            if (!enemyInView) {
                if (!(distance >= best)) {
                    best = distance;
                    *where = item;
                    found = 1;
                }
            } else if (count < 50) {
                Normalize(delta);
                (choices + count)->position = item;
                (choices + count)->distance = distance;
                (choices + count)->alignment = Dot(away, delta);
                ++count;
            }
        }
    }
    if (enemyInView && count > 0) {
        for (int i = 0, offset = 0; i < count; ++i, offset += sizeof(PickupChoice)) {
            CHOICE_AT(choices, offset).score = 0;
            if (!(CHOICE_AT(choices, offset).alignment >= 0.0f)) {
                CHOICE_AT(choices, offset).score = 2;
                if (!(CHOICE_AT(choices, offset).alignment <= -0.7071f))
                    CHOICE_AT(choices, offset).score = 3;
            } else
                CHOICE_AT(choices, offset).score = 1;
        }
        PickupChoice *nearest = 0;
        best = 10000000.0f;
        for (int i = 0; i < count; ++i) {
            if (!((choices + i)->distance >= best)) {
                best = (choices + i)->distance;
                nearest = &choices[i];
            }
        }
        ++nearest->score;
        int high = 0;
        for (int i = 0; i < count; ++i) {
            if ((choices + i)->score > high) {
                high = (choices + i)->score;
                *where = (choices + i)->position;
                found = 1;
            }
        }
    }
    return found;
}

int CBotObject::FindAmmo(CVector3 *where) {
    float best = 10000000.0f;
    float distance = 0.0f;
    int found = 0;
    CVector3 item, origin;
    PickupChoice choices[50];
    CVector3 enemy, away, delta;
    int count = 0;
    ((ISceneNode *)this)->GetPosition(origin);
    if (enemyInView) {
        enemy = enemyInView->position;
        away = origin;
        away -= enemy;
        Normalize(away);
    }
    for (DumpObject *obj = g_DumpObjectContainer.GetFirstDumpObject(); obj;
         obj = g_DumpObjectContainer.GetNextDumpObject(obj)) {
        if ((obj->pickup.value20 == 2 || obj->pickup.value20 == 3) &&
            obj->pickup.value04 == lowAmmoWeaponCRC) {
            delta = origin;
            ((ISceneNode *)obj->object)->GetPosition(item);
            delta -= item;
            distance = sqrtf(delta.LengthSquared());
            TeamAdjustDistance(distance, item);
            if (!enemyInView) {
                if (!(distance >= best)) {
                    best = distance;
                    *where = item;
                    found = 1;
                }
            } else if (count < 50) {
                Normalize(delta);
                (choices + count)->position = item;
                (choices + count)->distance = distance;
                (choices + count)->alignment = Dot(away, delta);
                ++count;
            }
        }
    }
    if (enemyInView && count > 0) {
        for (int i = 0, offset = 0; i < count; ++i, offset += sizeof(PickupChoice)) {
            CHOICE_AT(choices, offset).score = 0;
            if (!(CHOICE_AT(choices, offset).alignment >= 0.0f)) {
                CHOICE_AT(choices, offset).score = 3;
                if (!(CHOICE_AT(choices, offset).alignment <= -0.7071f))
                    CHOICE_AT(choices, offset).score = 4;
            } else
                CHOICE_AT(choices, offset).score = 1;
        }
        PickupChoice *nearest = 0;
        best = 10000000.0f;
        for (int i = 0; i < count; ++i) {
            if (!((choices + i)->distance >= best)) {
                best = (choices + i)->distance;
                nearest = &choices[i];
            }
        }
        ++nearest->score;
        int high = 0;
        for (int i = 0; i < count; ++i) {
            if ((choices + i)->score > high) {
                high = (choices + i)->score;
                *where = (choices + i)->position;
                found = 1;
            }
        }
    }
    return found;
}

int CBotObject::FindWeapon(CVector3 *where, CWeapon *weapon) {
    float best = 10000000.0f;
    float distance = 0.0f;
    int found = 0;
    CVector3 item, origin;
    PickupChoice choices[50];
    CVector3 enemy, away, delta;
    int count = 0;
    ((ISceneNode *)this)->GetPosition(origin);
    if (enemyInView) {
        enemy = enemyInView->position;
        away = origin;
        away -= enemy;
        Normalize(away);
    }
    for (DumpObject *obj = g_DumpObjectContainer.GetFirstDumpObject(); obj;
         obj = g_DumpObjectContainer.GetNextDumpObject(obj)) {
        if (obj->pickup.value20 == 3 &&
            obj->pickup.value04 == weapon->crc) {
            delta = origin;
            ((ISceneNode *)obj->object)->GetPosition(item);
            delta -= item;
            distance = sqrtf(delta.LengthSquared());
            TeamAdjustDistance(distance, item);
            if (!enemyInView) {
                if (!(distance >= best)) {
                    best = distance;
                    *where = item;
                    found = 1;
                }
            } else {
                // Unlike the other two searches, GR8E69 assumes at most 50 matches here.
                Normalize(delta);
                (choices + count)->position = item;
                (choices + count)->distance = distance;
                (choices + count)->alignment = Dot(away, delta);
                ++count;
            }
        }
    }
    if (enemyInView && count > 0) {
        for (int i = 0, offset = 0; i < count; ++i, offset += sizeof(PickupChoice)) {
            CHOICE_AT(choices, offset).score = 0;
            if (!(CHOICE_AT(choices, offset).alignment >= 0.0f)) {
                CHOICE_AT(choices, offset).score = 3;
                if (!(CHOICE_AT(choices, offset).alignment <= -0.7071f))
                    CHOICE_AT(choices, offset).score = 4;
            } else
                CHOICE_AT(choices, offset).score = 1;
        }
        PickupChoice *nearest = 0;
        best = 10000000.0f;
        for (int i = 0; i < count; ++i) {
            if (!((choices + i)->distance >= best)) {
                best = (choices + i)->distance;
                nearest = &choices[i];
            }
        }
        ++nearest->score;
        int high = 0;
        for (int i = 0; i < count; ++i) {
            if ((choices + i)->score > high) {
                high = (choices + i)->score;
                *where = (choices + i)->position;
                found = 1;
            }
        }
    }
    return found;
}

#undef CHOICE_AT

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

void CBotObject::UpdateLookDir() {
    static int dLookIndex = 0;
    static float ftLookUpdateClock = 0.0f;
    if (ftLookUpdateClock == 0.0f) {
        ftLookUpdateClock = GetClock() + 1.0f;
        if (threatCount > 0) {
            SetLookTarget(threatPositions[dLookIndex]);
            dLookIndex++;
            dLookIndex = dLookIndex < threatCount ? dLookIndex : 0;
        }
    } else if (!(GetClock() <= ftLookUpdateClock)) {
        ftLookUpdateClock = 0.0f;
    }
}

void CBotObject::UpdateCoverMovement() {
    CVector3 origin, enemy;
    ((ISceneNode *)this)->GetPosition(origin);
    enemy = enemyInView->position;
    switch (cover.index) {
    case 1:
        if (!(cover.lengthSquared >= 160.0f) && cover.edge->checkEndpoint[1]) {
            cover.index = 3;
            SetMoveState((eBotMoveState)2);
            CalcAStarPath(cover.positions[3], 0);
            combatMode = 1;
        }
        break;
    case 0:
        if (enemyInView->inView) {
            SetMoveState((eBotMoveState)0);
            aiObject->areaPathFinding.StopAStarPathWalk();
        }
        if (origin.DistanceSquared(cover.positions[0]) <= 0.25f || !CoverPointHasVisibility(origin)) {
            cover.index = 1;
            CalcAStarPath(cover.positions[1], 0);
            combatMode = 1;
        }
        break;
    case 2:
        if (!(enemy.DistanceSquared(cover.positions[1]) >= enemy.DistanceSquared(cover.positions[3])))
            cover.index = 1;
        else
            cover.index = 3;
        combatMode = 1;
        break;
    case 4:
        if (enemyInView->inView) {
            SetMoveState((eBotMoveState)0);
            aiObject->areaPathFinding.StopAStarPathWalk();
        }
        if (origin.DistanceSquared(cover.positions[4]) <= 0.25f || !CoverPointHasVisibility(origin)) {
            cover.index = 3;
            CalcAStarPath(cover.positions[3], 0);
            combatMode = 1;
        }
        break;
    case 3:
        if (!(cover.lengthSquared >= 160.0f) && cover.edge->checkEndpoint[0]) {
            cover.index = 1;
            SetMoveState((eBotMoveState)2);
            CalcAStarPath(cover.positions[1], 0);
            combatMode = 1;
        }
        break;
    }
}

int CBotObject::UpdateThreatDirections() {
    CAreaPathNode *node = (CAreaPathNode *)GetCurrentPathNode();
    if (!node)
        return 0;
    return FindThreatPoints2(AIPathFinding::GetIndexByPathNode(node), 40.0f, this);
}

int CBotObject::BoredOfWaiting() {
    float clock = GetClock();
    float waited;
    if (!enemyInView || !(enemyInView->lastSeenTime >= campStartTime))
        waited = clock - campStartTime;
    else
        waited = clock - enemyInView->lastSeenTime;
    return waited > boredDelay;
}

int CBotObject::MoveToPeekPosition() {
    int left = cover.index <= 1;
    static CVector3 LastPeekPoint;
    static float ftPeekUpdateClock = 0.0f;
    CVector3 height;
    int index = cover.index;
    height.Set(0.0f, 0.0f, 1.0f);
    if (ftPeekUpdateClock == 0.0f) {
        if (EnemyInView()) {
            ftPeekUpdateClock = GetClock() + 1.0f;
            int i;
            CVector3 a, b, point, target;
            if (left) {
                a = cover.positions[index];
                b = cover.positions[index + 1];
                a -= b;
                point = a;
            } else {
                a = cover.positions[index - 1];
                b = cover.positions[index];
                b -= a;
                point = b;
            }
            float step = 0.25f;
            for (i = 4; i >= 0; --i) {
                if (left)
                    point = a;
                else
                    point = b;
                target = enemyInView->position;
                point *= step * i;
                if (left)
                    point += cover.positions[index + 1];
                else
                    point += cover.positions[index - 1];
                target += height;
                point += height;
                if (IsPointVisible(&point, &target) && AIPathFinding::IsPointOnNetwork(point)) {
                    LastPeekPoint = point;
                } else if (i != 4) {
                    SetMoveState((eBotMoveState)1);
                    LastPeekPoint -= height;
                    CalcAStarPath(LastPeekPoint, 0);
                    return 1;
                }
            }
        } else if (index != 4 && index != 0) {
            ftPeekUpdateClock = GetClock() + 1.0f;
            int i;
            CVector3 a, b, point, target;
            if (left) {
                a = cover.positions[index - 1];
                b = cover.positions[index];
                a -= b;
                point = a;
            } else {
                a = cover.positions[index];
                b = cover.positions[index + 1];
                b -= a;
                point = b;
            }
            float step = 0.25f;
            for (i = 0; i <= 4; ++i) {
                if (left)
                    point = a;
                else
                    point = b;
                target = enemyInView->position;
                point *= step * i + 1.0f;
                if (left)
                    point += cover.positions[index];
                else
                    point += cover.positions[index];
                target += height;
                point += height;
                if (IsPointVisible(&point, &target) && AIPathFinding::IsPointOnNetwork(point)) {
                    if (i != 0) {
                        SetMoveState((eBotMoveState)1);
                        CalcAStarPath(point, 0);
                        return 1;
                    }
                } else {
                    LastPeekPoint = point;
                }
            }
        }
        return 0;
    } else if (!(GetClock() <= ftPeekUpdateClock)) {
        ftPeekUpdateClock = 0.0f;
    }
    return 1;
}

// Every tenth call looks for a close health pack when hurt; the calls between consider a machine gun.
void CBotObject::CheckForNearbyPowerups() {
    static float MIN_MMG_SCORE = 5.0f;
    int countdown = --thinkCountdown;
    if (countdown <= 0) {
        thinkCountdown = 10;
        float health = GetHealthPercent();
        if (!(health >= 99.0f)) {
            CVector3 where;
            float distance = g_BotMan.FindClosestHealthPack(this, where);
            if (!(distance <= 0.0f)) {
                float range = (100.0f - health) * 0.25f + 10.0f;
                float limit = range * range;
                if (!(distance >= limit)) {
                    CalcAStarPath(where, 0);
                    if (!(aiObject->areaPathFinding.PathDistance() >= limit))
                        combatMode = 5;
                }
            }
        }
    } else {
        CVector3 where;
        if (!(g_BotMan.CalcMMGScore(this, countdown, where) <= MIN_MMG_SCORE) && !(character.skills[2] < 0.5f) &&
            MathFunRandomSign() > 0) {
            CalcAStarPath(where, 0);
            if (!(aiObject->areaPathFinding.PathDistance() >= 25.0f)) {
                combatMode = 6;
                mmgIndex = (unsigned int)thinkCountdown % g_BotMan.mmgCount;
            }
        }
    }
}

int CBotObject::WantToStrafe() {
    if (WithinGrenadeBlastRadius())
        return 1;
    float range = weapons[currentWeaponIndex].GetIdealRange(&character);
    return range < MathFunRandomReal(0.0f, 30.0f - character.skills[2] * 20.0f);
}

int CBotObject::ChaseDecision(bool orGoto) {
    float sinceSeen = GetClock() - enemyInView->lastSeenTime;
    float healthLead = GetHealth() - ((CAISoldierObject *)enemyInView->ai)->health;
    CVector3 position;
    if (rand() & 3)
        position = EstimateEnemyPosition();
    else
        position = enemyInView->position;
    if (DirectChase(position)) {
        enemyInView->position = position;
        ChangeState((eBotState)4, "Direct Chase");
        return 1;
    }
    if (CoverPointChase(position, healthLead, sinceSeen)) {
        enemyInView->position = position;
        CAreaPathNode *node = AIPathFinding::GetPathNodeByIndex(cover.pathNode);
        CalcAStarPath(cover.positions[cover.index], node);
        cover.coverPending = 1;
        combatMode = 1;
        coverTimers[0] = 0.0f;
        coverTimers[1] = 0.0f;
        coverTimers[2] = 0.0f;
        return 1;
    }
    if (orGoto) {
        ChangeState((eBotState)1, "Chase Decision :: Goto");
        return 1;
    }
    return 0;
}

int CBotObject::DirectChase(CVector3 &position) {
    float chance = character.skills[0] * 192.0f + 16.0f;
    float distance = character.skills[0] * 64.0f + 32.0f;
    if (combatMode == 4 || !((float)(rand() & 0xff) >= chance)) {
        float limit = MathFunRandomReal(0.0f, distance);
        if (!(enemyInView->distance >= limit)) {
            CalcAStarPath(position, 0);
            if (aiObject->areaPathFinding.PathDistance() < limit)
                return 1;
        }
    }
    return 0;
}

int CBotObject::CoverPointChase(CVector3 &position, float healthLead, float sinceSeen) {
    void *node = GetCurrentPathNode();
    if (node && FindCover2(AIPathFinding::GetIndexByPathNode((CAreaPathNode *)node), position, this, cover)) {
        CVector3 here;
        ((ISceneNode *)this)->GetPosition(here);
        float distance = CVector3(cover.positions[cover.index]).DistanceXY(here);
        float limit = MathFunRandomReal(character.skills[0] * 20.0f + 10.0f, character.skills[0] * 35.0f + 25.0f);
        distance -= healthLead * 0.2f;
        if (sinceSeen * 0.5f + distance < limit)
            return 1;
    }
    return 0;
}

int CBotObject::EnemyJustGoneOutOfSight() {
    static int OUT_OF_SIGHT_DELAY = 30;
    return enemyOutOfSightFrames == OUT_OF_SIGHT_DELAY;
}

CVector3 CBotObject::EstimateEnemyPosition() {
    CVector3 origin = enemyInView->position;
    CVector3 result = origin;
    CVector3 delta = enemyInView->displacement;
    if (delta.x != 0.0f || delta.y != 0.0f) {
        delta *= MathFunRandomReal(10.0f, 50.0f);
        result += delta;
        CAreaPathNode *node;
        ClipLineToBorderEdge(AIPathFinding::GetClosestPathNode(origin, -1), origin, result, &node);
    }
    return result;
}

int CBotObject::RetreatForHealth() {
    static int RetreatChance = 32;
    static const float Adjustment = 0.0f;
    const float &base = Adjustment;
    float adjustment = base;
    float health = GetHealth();
    // The original compares the current enemy but then tests the same health ratio either way. The terminator of the list
    // is inferred from the register that holds the enemy; see docs/Behaviors.md.
    const EnemyInfo *const tracked[] = { enemyInView, 0 };
    if (tracked[0]) {
        float ratio = (health + adjustment * 0.5f) / ((CAISoldierObject *)aiObject)->maxHealth;
        float scale = 0.65f;
        if (ratio >= (1.0f - character.skills[1]) * scale)
            goto Stay;
    } else {
        float ratio = (health + adjustment * 0.5f) / ((CAISoldierObject *)aiObject)->maxHealth;
        float scale = 0.65f;
        if (ratio >= (1.0f - character.skills[1]) * scale)
            goto Stay;
    }
    if ((rand() & 4095) < RetreatChance)
        return 1;
Stay:
    return 0;
}

int CBotObject::RetreatForAmmo() {
    float threshold = 0.75f - character.skills[0] * 0.5f;
    for (int i = 0; i < 4; ++i)
        if (!(weapons[i].rating <= threshold))
            return 0;
    if (!(weapons[currentWeaponIndex].ammoRating >= 1.0f)) {
        lowAmmoWeaponCRC = ((CSoldierObject *)this)->GetWeapon(currentWeaponIndex)->crc;
        return 1;
    }
    return 0;
}

int CBotObject::RetreatForWeapons() {
    int i, count = 0;
    for (i = 0; i < 4; i++) {
        if (weapons[i].weapon)
            count++;
    }
    return count < (int)(3.5f - (character.skills[0] + character.skills[0]));
}

void CBotObject::DropMPDumpObject() {
    CWeapon *weapon = ((CSoldierObject *)this)->GetCurrentWeapon();
    if (weapon) {
        int ammo = weapon->reserveAmmo;
        ammo += weapon->loadedAmmo;
        CreateDumpObject(matrix, weapon->properties->crc, false, 0, ammo, (EPowerupType)3);
    }
}

int CBotObject::AssistTeammate() {
    if (RetreatForAmmo() || RetreatForHealth())
        return 0;

    int team = ((IMovingSceneNode *)this)->GetTeam();
    CVector3 origin;
    ((ISceneNode *)this)->GetPosition(origin);
    float nearest = character.skills[3] * 50.0f;
    nearest *= nearest;
    float now = GetClock();
    CBotObject *teammate = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *other = g_BotMan.bots[i];
        if (((IMovingSceneNode *)other)->GetTeam() == team && other != this && other->enemyInView &&
            other->fireBlockState != BotStateGoto && other->fireBlockState != BotStateDead &&
            !(now >= other->enemyInView->lastSeenTime + 10.0f)) {
            CVector3 where;
            ((ISceneNode *)other)->GetPosition(where);
            float distance = origin.DistanceSquared(where);
            if (!(distance >= nearest)) {
                nearest = distance;
                teammate = other;
            }
        }
    }
    if (teammate) {
        CAreaPathNode *node = (CAreaPathNode *)teammate->GetCurrentPathNode();
        if (node && FindCover2(AIPathFinding::GetIndexByPathNode(node), teammate->enemyInView->position,
                               teammate, cover) && CalcAStarPath(cover.positions[cover.index], 0)) {
            followTarget = teammate;
            objectiveType = 7;
            return 1;
        }
    }
    return 0;
}

void CBotObject::TeamAdjustDistance(float &distance, CVector3 &position) {
    if (g_bTeamDM)
        distance += position.DistanceXY(teamCentre) * character.skills[3];
}

int CBotObject::FollowTeammate() {
    int team = ((IMovingSceneNode *)this)->GetTeam();
    CVector3 origin;
    ((ISceneNode *)this)->GetPosition(origin);
    float skill = character.skills[3];
    float nearest;
    if (!(skill >= 1.0f)) {
        nearest = skill * 50.0f;
        nearest *= nearest;
    } else {
        nearest = 999999.0f;
    }
    float chance = skill * 0.2f + 0.8f;
    if (MathFunRandomReal(0.0f, 1.02f) > chance)
        return 0;

    CBotObject *teammate = 0;
    int others = 0;
    int followers = 0;
    for (int i = 0; i < g_NumBotsCreated; ++i) {
        CBotObject *other = g_BotMan.bots[i];
        if (other == this || ((IMovingSceneNode *)other)->GetTeam() != team)
            continue;
        ++others;
        int state = other->fireBlockState;
        if (other->objectiveType == 8 && state == BotStateGoto)
            ++followers;
        if (other->stuckFrames < 10 &&
            (state == BotStateGoto || state == BotStateChase ||
             state == BotStateRetreat) && other->objectiveType != 8) {
            CVector3 where;
            ((ISceneNode *)other)->GetPosition(where);
            float distance = where.DistanceSquaredXY(origin);
            if (!(distance >= nearest) && !(distance <= 9.0f)) {
                nearest = distance;
                teammate = other;
            }
        }
    }
    if (teammate && followers < others) {
        followTarget = teammate;
        CVector3 goal;
        goal = GetFollowTeammatePos();
        if (CalcAStarPath(goal, 0)) {
            objectiveType = 8;
            thinkCountdown = 90;
            return 1;
        }
    }
    return 0;
}

CVector3 CBotObject::GetFollowTeammatePos() {
    CVector3 position;
    ((ISceneNode *)followTarget)->GetPosition(position);
    return position;
}
