// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

void DebugMsg(const char *, ...);

void CAIAreaPathFinding::SkipCurrentNode() {
    CVector3 start = physics->position;
    currentPathNode = GetSearchNode(startNode, goalNode, start, destination);
    CVector3 next;
    next = ((CAreaSearchNode *)currentPathNode)->position;
    locomotion->objectivePosition = next;
    DebugMsg("SkipCurrentNode: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
}
