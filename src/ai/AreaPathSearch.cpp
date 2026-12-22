// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

CAreaSearchNode *CAIAreaPathFinding::GetSearchNode(CAreaPathNode *area, CAreaPathNode *goal,
        const CVector3 &start, const CVector3 &target) {
    if (!area) {
        CVector3 position;
        position = physics->position;
        area = AIPathFinding::GetClosestPathNode(position, -1);
        startNode = area;
        if (!area || !area->ContainsPoint(position))
            return 0;
    }
    CAreaSearchNode *first = (CAreaSearchNode *)solutionPath.head;
    if (goal == goalNode && first) {
        solutionPath.RemoveElement(first);
        CAreaSearchNode::DeleteNode(first);
        CLinkedListElement *next = solutionPath.head;
        if (next)
            currentPathNode = next;
        else
            currentPathNode = 0;
        return (CAreaSearchNode *)currentPathNode;
    }
    if (goal)
        goalNode = goal;
    CAreaSearchNodeQueue queue;
    int found = ComputeAStarPath(area, goalNode, 500.0f, queue,
                                 solutionPath, start, target);
    currentPathNode = solutionPath.head;
    if (!found)
        return 0;
    return (CAreaSearchNode *)currentPathNode;
}
