// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

static inline float Height(const CVector3 &v) { return v.z; }
static inline void Lift(CVector3 &v) { v.z += 0.4f; }

void DebugMsg(const char *, ...);

int CAIAreaPathFinding::StartAStarPathWalk(CAIObject *target, EAStarDestinationInfo info) {
    locomotion->StopWalkByType((AIOBJECT_PATH_WALK_TYPE)1);
    StopAStarPathWalk();
    destinationInfo = info;
    targetObject = 0;
    CAreaPathNode *goal = 0;
    CVector3 start;
    if (onNetwork) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    startNode = AIPathFinding::GetClosestPathNode(start, -1);
    if (!startNode || !startNode->ContainsPoint(start)) {
        DebugMsg("StartAStarPathWalk: Could not find closest path node to start pos (%f,%f,%f)\n",
                 start.x, start.y, Height(start));
        return 0;
    }
    const CVector3 &pos = target->physics.position;
    CVector3 end(pos);
    int result = FindDestinationOnNetwork(end, &destination, startNode, goal);
    if (result < 0 || (destinationInfo == AStarDestinationUnknown && result == 2))
        return 0;
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("StartAStartPathWalk: Could not compute AStar path from node %p, to node %p\n",
                 startNode, goal);
        return 0;
    }
    DebugMsg("StartAStarPathWalk: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
    locomotion->walkType = 2;
    targetObject = target;
    requestedPosition = target->physics.position;
    pathFinished = 0;
    return 1;
}

int CAIAreaPathFinding::SetupAStarPathWalk(const CVector3 &direction, const CVector3 &,
                                         bool commit, EAStarDestinationInfo info) {
    CVector3 start;
    destinationInfo = info;
    if (onNetwork || !positionValid) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    CVector3 end;
    end = locomotion->arbitraryPosition;
    targetObject = 0;
    requestedPosition = locomotion->arbitraryPosition;
    startNode = AIPathFinding::GetClosestPathNode(start, -1);
    if (!startNode || !startNode->ContainsPoint(start)) {
        DebugMsg("SetupAStarPathWalk: Could not find closest path node to start pos (%f,%f,%f), start dir (%f,%f,%f)\n",
                 start.x, start.y, Height(start), direction.x, direction.y, direction.z);
        return 0;
    }
    CAreaPathNode *goal;
    int result = FindDestinationOnNetwork(end, &destination, startNode, goal);
    if (result < 0 || (destinationInfo == AStarDestinationUnknown && result == 2))
        return 0;
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("StartAStartPathWalk: Could not compute AStar path from node %p, to node %p\n",
                 startNode, goal);
        return 0;
    }
    DebugMsg("StartAStarPathWalk: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
    pathFinished = 0;
    CVector3 next;
    next = ((CAreaSearchNode *)currentPathNode)->position;
    if (walkPhase) {
        bestDistanceSquared = physics->position.DistanceSquared(next);
        stalledChecks = 0;
        locomotion->objectivePosition = next;
    } else {
        locomotion->objectivePosition = start;
    }
    if (commit)
        SetupAStarPathWalkCommit();
    return 1;
}

int CAIAreaPathFinding::SetupBotAStarPathWalk(const CVector3 &, const CVector3 &, bool commit) {
    CVector3 start;
    if (onNetwork || !positionValid) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    Lift(start);
    CVector3 end;
    end = locomotion->arbitraryPosition;
    targetObject = 0;
    requestedPosition = locomotion->arbitraryPosition;
    requestedPosition.z += 0.4f;
    startNode = currentNode;
    if (!startNode)
        startNode = AIPathFinding::GetClosestPathNode(start, -1);
    CAreaPathNode *goal;
    if (FindDestinationOnNetwork(end, &destination, startNode, goal) < 0)
        return 0;
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("StartAStartPathWalk: Could not compute AStar path from node %p, to node %p\n",
                 startNode, goal);
        return 0;
    }
    DebugMsg("StartAStarPathWalk: Walking to Path Node ID: %d\n",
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
    if (commit)
        SetupAStarPathWalkCommit();
    return 1;
}
