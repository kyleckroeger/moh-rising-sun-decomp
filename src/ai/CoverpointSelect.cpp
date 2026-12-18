// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"

CCoverPoint *ChooseCoverPointByType(const CVector3 &, const CVector3 *, ECoverPointSelectionType,
                                   float, float, CAIObject *);
CCoverPoint *GetClosestUsableCoverPoint(const CVector3 &, float, CAIObject *);

CCoverPoint *CCoverpointBehavior::ChooseCoverPoint(ECoverPointSelectionType type, const ISceneNode *node,
                                                   float range, float engagementRange) {
    CVector3 *target = 0;
    CVector3 threat, origin, position;
    if (node) {
        target = &position;
        node->GetPosition(*target);
    } else if (aiObject->targeting.GetTarget().HasTarget()) {
        threat = aiObject->targeting.GetTarget().GetPosition();
        target = &threat;
    } else {
        CAISoldierObject *actor = ((CAIObjectInterface *)aiObject)->AsAISoldierObject();
        if (actor && actor->threatEvaluation.HaveThreat()) {
            threat = actor->threatEvaluation.GetPositionOfMostImportantThreat();
            target = &threat;
        }
    }
    origin = aiObject->position;
    origin.z += 0.5f;
    float distanceSquared = range * range;
    float engagementSquared = engagementRange * engagementRange;
    CCoverPoint *chosen;
    if (target)
        chosen = ChooseCoverPointByType(origin, target, type, distanceSquared, engagementSquared, aiObject);
    else
        chosen = GetClosestUsableCoverPoint(origin, distanceSquared, aiObject);
    return chosen;
}
