// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

// The file-local helper is compiled in AreaSearchExpand.cpp.
CAreaSearchNode *GetBestPath(CAreaSearchNodeList &);

int CAIAreaPathFinding::ComputeAStarPath(CAreaPathNode *area, const CAreaPathNode *goal,
        float limit, CAreaSearchNodeQueue &queue, CAreaSearchNodeList &list,
        const CVector3 &start, const CVector3 &target) {
    queue.end = 1;
    ClearSearchNodeList(list);
    CAreaSearchNode *solution = 0;
    if (area == goal) {
        solution = CAreaSearchNode::GetFreeNode();
        if (!solution)
            return 0;
        solution->Setup(0, area, goal, start, target, 0);
    } else {
        CAreaSearchNode *node = CAreaSearchNode::GetFreeNode();
        if (!node)
            return 0;
        node->Setup(0, area, goal, start, target, 0);
        queue.Insert(node);
        while (queue.end > 1) {
            node = queue.PopFirst();
            if (!(node->priority <= limit) && !(node->pathCost <= limit * 0.25f)) {
                CAreaSearchNode::DeleteNode(node);
                break;
            }
            node->open = 1;
            list.AddElementAtEnd(node);
            solution = AddChildrenToSearchNodeQueue(node, goal, queue, list, start, target);
            if (solution)
                break;
        }
        ClearSearchNodeQueue(queue);
    }
    int found = solution != 0;
    if (solution) {
        if (!solution->open)
            solution->open = 1;
        list.AddElementAtEnd(solution);
    } else {
        solution = GetBestPath(list);
    }
    if (solution) {
        TrimSolutionNodeQueue(solution, list);
        OptimizePath((CAreaSearchNode *)list.head, list);
    }
    return found;
}
