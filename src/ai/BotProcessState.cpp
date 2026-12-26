// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "ObjCreate.h"
#include "SceneObjects.h"

extern int g_ForceBotRespawn;
extern int g_ForceBotTargetLoc;
extern int g_TargetSet;
extern float g_ftX, g_ftY, g_ftZ;
extern int s_nRepeatLastAStar;
extern int s_bRepeatingLastAStar;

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
            ((CAnimObjectInterface *)this)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
        }
    } else {
        g_TargetSet = 0;
    }
}
