// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AITargeting.h"
#include "AIMovement.h"
#include "AIFilterGlobal.h"
#include "ScriptTimers.h"

CAILocomotion::CAILocomotion(CAIPhysics *movement, CAITargeting *aim, BSObject *script)
    : physics(movement), targeting(aim), object(script), walkType(0), updateTime(0.0f),
      unknown44(0), teleportPending(0) {
    for (int i = 4; i >= 0; --i) methods[i] = 0;
}

void CAILocomotion::UpdateArbitraryPoint() {
    switch (movePointType) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
        return;
    case 0:
    case 1:
    case 2:
    case 8:
    case 12:
    default:
        break;
    }
    int visible = targeting->GetTarget().HasTarget() && targeting->CouldVisionSeeTarget();
    if (visible)
        arbitraryPosition = targeting->targetMotion.value;
    else if (targeting->lastSeenSet)
        targeting->GetLastSeenTargetPosition(arbitraryPosition);
    else
        movePointType = MovePointType3;
    scriptPosition->x = arbitraryPosition.x;
    scriptPosition->y = arbitraryPosition.y;
    scriptPosition->z = arbitraryPosition.z;
}

float CAILocomotion::GetDistanceToArbitraryPoint() {
    return physics->position.DistanceXY(arbitraryPosition);
}

// Stand-in. Proven: the original's constant pool has another 1.0f here, and no surviving function uses it, so the
// linker removed one. Returning a vector needs exactly that constant. Guessed: the name and the vector.
CVector3 CAILocomotion::GetArbitraryPoint() const { return arbitraryPosition; }

void CAILocomotion::StopWalkToArbitraryPoint() { walkType = 0; }

void CAILocomotion::ContinueWalkToArbitraryPoint() { walkType = 3; }

void CAILocomotion::GetCurrentObjectivePosition(CVector3 &out) { out = objectivePosition; }

CVector3 &CAILocomotion::GetCurrentObjectivePosition() { return objectivePosition; }

void CAILocomotion::SetupArbitraryPointUpdate(EMovePointType type, BS_STRUCT_Vector_struct *out, float distance) {
    movePointType = type;
    arrivalDistance = distance;
    scriptPosition = out;
}

void CAILocomotion::StartWalkToArbitraryPoint(CVector3 &point) {
    methods[1]->StopWalk();
    methods[2]->StopWalk();
    walkType = 3;
    arbitraryPosition = point;
    objectivePosition = arbitraryPosition;
}

void CAILocomotion::WalkToArbitraryPoint() {
    if (!(g_aigAIFilterGlobalObject.time >= updateTime)) {
        UpdateArbitraryPoint();
        objectivePosition = arbitraryPosition;
    } else {
        updateTime = g_aigAIFilterGlobalObject.time + 0.1f;
    }
    float distance;
    if (movePointType == MovePointType4)
        distance = physics->position.Distance(objectivePosition);
    else
        distance = physics->position.DistanceXY(objectivePosition);
    if (!(distance - arrivalDistance >= 0.5f))
        BSObjectTriggerEvent(object, 154, 0, 0, true);
}

void CAILocomotion::RegisterWalkType(IAILocomotionMethod *method) {
    methods[method->GetWalkType()] = method;
}

void CAILocomotion::StopWalkByType(AIOBJECT_PATH_WALK_TYPE type) {
    methods[type]->StopWalk();
}

void CAILocomotion::CantReachTarget() {
    BSObjectTriggerEvent(object, 194, 0, 0, true);
}

void CAILocomotion::SetArbitraryWalkMPType(EMovePointType type) {
    movePointType = type;
}

void CAILocomotion::TeleportTo(const CVector3 &position) {
    teleportPending = 1;
    teleportPosition = position;
}
