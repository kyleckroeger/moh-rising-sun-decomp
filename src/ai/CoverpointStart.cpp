// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"

static inline float Distance(const CVector3 &a, const CVector3 &b) { return a.Distance(b); }

int CCoverpointBehavior::StartBehavior() {
    coverPoint = ChooseCoverpoint();
    BSObject *owner = aiObject->scriptObject;
    CVector3 position;
    int usable;
    if (!coverPoint)
        usable = 0;
    else {
        ((TriggerObject *)coverPoint)->GetPosition(position);
        usable = soldier->activityZone.IsPointUsable(position);
    }
    if (!usable) {
        heuristicScore = 0.0f;
        ((CAnimObject *)soldier->soldierObject)->SetAttached(false);
        return 0;
    }
    coverScript = ((TriggerObject *)coverPoint)->scriptObject;
    if (!coverPoint->FlagAsOccupied())
        BSObjectTriggerEvent(coverScript, 60, (void *)aiObject->highLevelState, owner, true);
    soldier->OverrideLOSPosition(coverPoint->GetPeekLocation());
    if (!(Distance(aiObject->physics.position, position) >= 0.3f))
        arrived = 1;
    BSObjectTriggerEvent(coverScript, 269, (void *)aiObject->highLevelState, owner, true);
    BSObjectTriggerEvent(owner, 336, 0, coverScript, true);
    return 1;
}
