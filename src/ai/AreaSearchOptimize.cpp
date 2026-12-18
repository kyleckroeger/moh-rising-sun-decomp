// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

extern int g_bInMultiplayerMode;

void CAIAreaPathFinding::OptimizePath(CAreaSearchNode *first, CAreaSearchNodeList &list) {
    CAreaSearchNode *node = first;
    CAreaSearchNode *next = node->GetNextNonOptimizedNode();
    CAreaSearchNode *after = next ? next->GetNextNonOptimizedNode() : 0;
    if (next) {
        if (!after) {
            if (first->DirectPathToPositionOk(destination, (CAreaSearchNode *)list.tail))
                next->WalkDirect(first, destination);
        } else {
            while (node && next && after) {
                if (node->DirectPathToPositionOk(destination, (CAreaSearchNode *)list.tail)) {
                    while (next->GetNextElement()) {
                        next->optimized = 1;
                        next = next->GetNextNonOptimizedNode();
                    }
                    next->WalkDirect(node, destination);
                    break;
                }
                if (node->DirectPathToSearchNodeOk(after) ||
                    (g_bInMultiplayerMode && next->position.x == after->position.x && next->position.y == after->position.y)) {
                    next->optimized = 1;
                    next = after;
                    if (after)
                        after = after->GetNextNonOptimizedNode();
                } else {
                    node = next;
                    next = after;
                    after = next->GetNextNonOptimizedNode();
                }
            }
        }
    }
    list.DeleteOptimizedNodes();
}
