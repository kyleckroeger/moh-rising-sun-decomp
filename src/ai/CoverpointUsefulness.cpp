// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"

void CCoverpointBehavior::CheckCoverpointUsefulness() {
    if (!coverPoint) {
        ended = 1;
        return;
    }
    if (!arrived) {
        CVector3 point;
        coverPoint->GetModifiedPosition(point);
        if (coverPoint->IsBlocked(point)) {
            ended = 1;
            return;
        }
    }
    if (!coverPoint->IsValid())
        ended = 1;
    if (g_aigAIFilterGlobalObject.time < field30)
        return;
    field30 = g_aigAIFilterGlobalObject.time + 0.2f;
    CVector3 point, threat;
    int check = 0;
    coverPoint->GetModifiedPosition(point);
    if (aiObject->targeting.GetTarget().HasTarget()) {
        threat = aiObject->targeting.GetTarget().GetPosition();
        check = 1;
    } else {
        CAISoldierObject *actor = ((CAIObjectInterface *)aiObject)->AsAISoldierObject();
        if (actor && actor->threatEvaluation.HaveThreat()) {
            threat = actor->threatEvaluation.GetPositionOfMostImportantThreat();
            check = 1;
        }
    }
    if (check && !coverPoint->ProvidesCover(point, &threat, aiObject))
        ended = 1;
}
