// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

#if defined(DECOMP_COMPARE)
float CAIAreaPathFinding::PathDistance() const {
    CAreaSearchNode *node = (CAreaSearchNode *)solutionPath.head;
    if (!node)
        return 0.0f;
    float distance = 0.0f;
    CAreaSearchNode *previous = node;
    while ((node = (CAreaSearchNode *)previous->GetNextElement())) {
        distance += node->GetCostValue(previous);
        previous = node;
    }
    return distance;
}
#endif
