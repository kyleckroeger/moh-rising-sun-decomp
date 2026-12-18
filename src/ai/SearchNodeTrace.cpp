// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"
#include "CLine2.h"

void DebugMsg(const char *, ...);

int CAreaSearchNode::DirectPathOk(const CLine2 &line, CAreaSearchNode *target) {
    CAreaPathNode *area = pathNode;
    CAreaPathNode *previous = 0;
    int steps = 0;
    while (area != target->pathNode && steps < 10000) {
        CAreaPathNode *next = area->LineIntersectsLinkEdges(line, 0, previous);
        if (!next) {
            if (area->LineEndsAtLinkEdge(line, target->pathNode))
                return 1;
            return 0;
        }
        previous = area;
        area = next;
        ++steps;
    }
    if (steps == 10000) {
        DebugMsg("ASTAR DIRECT PATH OK FAILED!!!!!  CHECK FOR BAD ASTAR NEAR %f, %f or %f, %f",
                 line.start.x, line.start.y, line.end.x, line.end.y);
        return 0;
    }
    return 1;
}
