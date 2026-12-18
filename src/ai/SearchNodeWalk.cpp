// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"
#include "CLine2.h"

void CAreaSearchNode::WalkDirect(CAreaSearchNode *node, const CVector3 &target) {
    CVector2 a, b;
    a.Set(node->position.x, node->position.y);
    b.Set(target.x, target.y);
    CLine2 line(a, b);
    if (!line.IsDegenerate()) {
        CVector2 point;
        pathNode->LineIntersectsLinkEdges(line, &point, 0);
        position.x = point.x;
        position.y = point.y;
    } else {
        position.x = a.x;
        position.y = a.y;
    }
}
