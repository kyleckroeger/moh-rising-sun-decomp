// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

CAIAreaPathFinding::CAIAreaPathFinding(CAIPhysics *body, CAILocomotion *movement, BSObject *script) {
    locomotion = movement;
    scriptObject = script;
    bestDistanceSquared = 0.0f;
    stalledChecks = 0;
    physics = body;
    onNetwork = 0;
    positionValid = 0;
    lastArea = 0;
    closestPosition = body->position;
    currentVolume = 0;
    volumeCount = 0;
    locomotion->RegisterWalkType(this);
    walkPending = 0;
    currentNode = 0;
    spline = 0;
    pendingJump = 0;
}
