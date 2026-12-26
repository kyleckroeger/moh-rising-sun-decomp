// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "MathFun.h"
#include "ObjCreate.h"
#include "TriggerObject.h"
#include "Weapon.h"
#include <stdlib.h>

extern int g_bTeamDM;
extern int s_bRepeatingLastAStar;
extern int g_numPlayerStarts;
extern int g_playerStartIndices[20];
extern TriggerObject g_pTriggerObjects[];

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
    ((CAnimObjectInterface *)this)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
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
