// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIObjectConstruction.h"
#include "ScriptRuntime.h"

CAIObject::CAIObject(BSObject *script)
    : nextGlobal(0), sceneNode(script->gameObject->GetSceneNode()), scriptObject(script), highLevelState(0),
      targeting(&physics, &parameters, sceneNode), locomotion(&physics, &targeting, script),
      areaPathFinding(&physics, &locomotion, script), splinePath(&physics, &areaPathFinding, &locomotion, script),
      previousBehavior(0), previousBehaviorScript(0), currentBehavior(0), nextBehavior(0),
      state1Count(0), state2Count(0), state3Count(0), state4Count(0),
      lastUpdateTime(0.0f),
      statusFlags2(0), previousStatusFlags2(0), statusFlags(0), targeterCount(0), field_63c(0),
      fieldOfViewListRange(70.0f), fieldOfViewObjectRange(70.0f), fieldOfViewCorpseRange(70.0f),
      fieldOfViewObjectAngle(45.0f), fieldOfViewListAngle(45.0f), fieldOfViewCorpseAngle(45.0f),
      inShadow(0), shadowAmount(1.0f) {
    AI::Log(this, "Created\n");
}

inline CAITargeting::~CAITargeting() {}
inline CAILocomotion::~CAILocomotion() {}

CAIObject::~CAIObject() {
    AI::Log(this, "Destroyed\n");
    targeting.SetTarget(0);
    RemoveFromGlobalList();
    areaPathFinding.CleanupAStarPathWalk();
}
