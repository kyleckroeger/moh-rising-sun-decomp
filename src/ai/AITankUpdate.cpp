// Codex-assisted adaptation from Frontline src/game/AITankObject.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "AIBehavior.h"

// HierObjectGetAimAngle reads the same two tank vectors.
struct TankAimView {
    char unknown[3024];
    CVector3 standard;
    CVector3 alternate;
};

static inline bool ShouldAim(CAIObject *ai) {
    if (!ai->targeting.GetTarget().aiObject)
        return false;
    if (!ai->CheckIncomingFlagAll(2))
        return false;
    return true;
}

void CAITankObject::Update(float dt) {
    CAIObject::Update(dt);
    targeting.Update();
    CAILocomotion *movement = &locomotion;
    switch (movement->walkType) {
    case 0:
        break;
    case 1:
        splinePath.WalkNextSplinePathPoint();
        break;
    case 2:
        areaPathFinding.WalkAStarPath();
        break;
    case 3:
        movement->WalkToArbitraryPoint();
        break;
    }
    UpdateStatus();
    if (ShouldAim(this)) {
        ((TankAimView *)tankNode)->standard = targeting.targetMotion.value;
        ((TankAimView *)tankNode)->alternate = targeting.modifiedPosition;
    }
}
