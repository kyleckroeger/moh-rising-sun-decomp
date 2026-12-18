// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

extern int g_bInMultiplayerMode;

static inline void Midpoint(const CVector3 &a, const CVector3 &b, CVector3 &mid) {
    mid.Set((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f,
            (a.z + b.z) * 0.5f);
}

CAreaSearchNode *CAreaSearchNode::Setup(CAreaSearchNode *parent, CAreaPathNode *area,
        const CAreaPathNode *, const CVector3 &start, const CVector3 &target, int type) {
    CAreaSearchNode *old = area->searchNode;
    freeLink = parent;
    pathNode = area;
    if (!old)
        area->searchNode = this;
    if (parent) {
        CVector3 edge[2];
        parent->pathNode->GetEdgeVertices(area, edge[0], edge[1]);
        if (g_bInMultiplayerMode && type == 2) {
            CVector3 middle;
            Midpoint(edge[0], edge[1], middle);
            position = middle;
        } else {
            float cost[2];
            cost[0] = edge[0].DistanceXY(target);
            cost[1] = edge[1].DistanceXY(target);
            cost[0] += edge[0].DistanceXY(parent->position);
            cost[1] += edge[1].DistanceXY(parent->position);
            if (!(cost[0] >= cost[1]))
                position = edge[0];
            else
                position = edge[1];
        }
        pathCost = GetCostValue(parent);
        pathCost += parent->pathCost;
    } else {
        position = start;
        pathCost = 0.0f;
    }
    bestCost = GetHeuristicValue(target);
    priority = pathCost + bestCost;
    optimized = 0;
    return old;
}
