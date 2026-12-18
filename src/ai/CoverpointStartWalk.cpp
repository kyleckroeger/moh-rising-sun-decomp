// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"
#include "BSGameObject.h"
#include "ScriptRuntime.h"

void DebugMsg(const char *, ...);

int CCoverpointBehavior::StartCoverPointWalk() {
    aiObject->locomotion.StopWalkByType(PathWalkTypeSpline);
    arrived = 0;
    aiObject->splinePath.StopSplinePathWalk();
    aiObject->areaPathFinding.StopAStarPathWalk();
    coverPoint->GetModifiedPosition(moveTarget);
    aiObject->locomotion.arbitraryPosition = moveTarget;
    CAreaPathNode *node = AIPathFinding::GetClosestPathNode(moveTarget, -1);
    if (!node || !node->ContainsPoint(moveTarget))
        return 0;
    CVector3 start;
    start.Zero();
    CVector3 end;
    coverPoint->GetDirectionVector(end);
    end.x = -end.x;
    end.y = -end.y;
    end.z = -end.z;
    aiObject->locomotion.SetArbitraryWalkMPType((EMovePointType)0);
    int success = 1;
    if (!aiObject->areaPathFinding.SetupAStarPathWalk(start, end, false, AStarDestinationUnknown)) {
        aiObject->locomotion.objectivePosition = aiObject->locomotion.arbitraryPosition;
        success = 0;
    }
    aiObject->areaPathFinding.SetupAStarPathWalkCommit();
    aiObject->locomotion.walkType = 4;
    ((CAnimObjectInterface *)soldier->soldierObject)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
    field54 = 0;
    field58 = 0;
    DebugMsg("ID: %d walking to coverpoint at %f, %f, %f\n",
             coverScript->queueIdentity, moveTarget.x, moveTarget.y, moveTarget.z);
    return success;
}
