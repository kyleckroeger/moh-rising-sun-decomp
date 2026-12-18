// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

static inline float Height(const CVector3 &v) { return v.z; }
void DebugMsg(const char *, ...);

int CAIAreaPathFinding::SetupBotAStarPathWalk(const CVector3 &point, CAreaPathNode *area) {
    StopAStarPathWalk();
    CVector3 start;
    if (onNetwork || !positionValid) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    targetObject = 0;
    destinationInfo = (EAStarDestinationInfo)1;
    startNode = currentNode;
    if (!startNode) {
        startNode = AIPathFinding::GetClosestPathNode(start, -1);
        if (!startNode) {
            DebugMsg("SetupABotStarPathWalk: Could not find closest path node to start pos (%f,%f,%f)\n",
                     start.x, start.y, Height(start));
            return 0;
        }
    }
    CAreaPathNode *goal;
    if (!area) {
        if (FindDestinationOnNetwork(point, &destination, startNode, goal) < 0) {
            locomotion->objectivePosition = start;
            pathFinished = 1;
            destination = start;
            return 0;
        }
    } else {
        goal = area;
        destination = point;
    }
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("SetupABotStarPathWalk: Could not compute AStar path from node %d, to node %d\n",
                 AIPathFinding::GetIndexByPathNode(startNode), AIPathFinding::GetIndexByPathNode(goal));
        DebugMsg("Start pos (%f,%f,%f)\n", start.x, start.y, Height(start));
        DebugMsg("Target pos (%f,%f,%f)\n", point.x, point.y, point.z);
        DebugMsg("FinalDest pos (%f,%f,%f)\n", destination.x, destination.y, destination.z);
        return 0;
    }
    DebugMsg("SetupABotStarPathWalk: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
    if (currentPathNode) {
        pathFinished = 0;
        CVector3 next;
        next = ((CAreaSearchNode *)currentPathNode)->position;
        locomotion->objectivePosition = next;
        spline->SplineSetup(start, destination, (CAreaSearchNode *)currentPathNode);
    } else {
        pathFinished = 1;
        locomotion->objectivePosition = destination;
    }
    SetupAStarPathWalkCommit();
    return 1;
}
