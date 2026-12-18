// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

extern int g_bInMultiplayerMode;

void CAIAreaPathFinding::RetryPath(const CVector3 &position, const CVector3 &) {
    followLink = 0;
    CVector3 start;
    if (onNetwork) {
        walkPhase = 1;
        start = position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    startNode = AIPathFinding::GetClosestPathNode(start, -1);
    CAreaPathNode *goal = 0;
    int result;
    if (targetObject)
        result = FindDestinationOnNetwork(requestedPosition, &destination, startNode, goal);
    else
        result = FindDestinationOnNetwork(locomotion->arbitraryPosition, &destination, startNode, goal);
    if (result < 0 || (destinationInfo == AStarDestinationUnknown && result == 2)) {
        locomotion->CantReachTarget();
        return;
    }
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (currentPathNode) {
        if (walkPhase) {
            CVector3 next;
            next = ((CAreaSearchNode *)currentPathNode)->position;
            locomotion->objectivePosition = next;
            bestDistanceSquared = physics->position.DistanceSquared(next);
            stalledChecks = 0;
            if (g_bInMultiplayerMode) {
                CVector3 from(start);
                spline->SplineSetup(from, destination, (CAreaSearchNode *)currentPathNode);
            }
        }
    } else {
        locomotion->CantReachTarget();
        locomotion->objectivePosition = destination;
        startNode = 0;
        goalNode = 0;
    }
    commitTime = g_aigAIFilterGlobalObject.time + 1.0f;
}
