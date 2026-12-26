// AI-assisted reconstruction from GR8E69: A* search nodes drawn from a fixed pool. Class, method and static names
// come from the symbol table; member names are inferred from this code. See docs/Behaviors.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AISplinePath.h"
#include "AIPathSearch.h"
#include "CLine2.h"

void DebugMsg(const char *, ...);

static CAreaSearchNode s_rsnAreaAStarSearchNodePool[1228];
static CAreaSearchNode *s_rsnAreaAStarSearchNodeFreeList;

#include "SearchNodePool.h"

static CAreaSearchNodePoolInit s_AStarSearchNodePoolInit(s_rsnAreaAStarSearchNodePool, 1228);

static inline CVector2 Flat(float x, float y) {
    CVector2 v;
    v.x = x;
    v.y = y;
    return v;
}

CAreaSearchNode::CAreaSearchNode() {
    position.w = 1.0f;
    next = 0;
    pathNode = 0;
    optimized = 0;
    open = 0;
    jumpLink = 0;
}

CAreaSearchNode::~CAreaSearchNode() {
    if (pathNode->searchNode == this)
        pathNode->searchNode = 0;
    if (open)
        open ^= 1;
    next = 0;
    pathNode = 0;
}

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

float CAreaSearchNode::GetHeuristicValue(const CVector3 &position) {
    CVector3 closest;
    return pathNode->GetClosestPosition(position, closest);
}

float CAreaSearchNode::GetCostValue(const CAreaSearchNode *other) {
    CVector3 offset;
    offset = other->position;
    return offset.Distance(position);
}

void ResetSearchNodePool() { s_AStarSearchNodePoolInit.Init(); }

CAreaSearchNode *CAreaSearchNode::GetFreeNode() {
    CAreaSearchNode *node = s_rsnAreaAStarSearchNodeFreeList;
    CAreaSearchNode *result;
    if (!node) {
        DebugMsg("A* Pathfinding: Out of search nodes.");
        result = 0;
    } else {
        s_rsnAreaAStarSearchNodeFreeList = node->freeLink;
        result = new (node) CAreaSearchNode;
    }
    return result;
}

void CAreaSearchNode::DeleteNode(CAreaSearchNode *node) {
    node->~CAreaSearchNode();
    node->freeLink = s_rsnAreaAStarSearchNodeFreeList;
    s_rsnAreaAStarSearchNodeFreeList = node;
}

void CAreaSearchNode::Reset() {
    CAreaSearchNodePoolInit init(s_rsnAreaAStarSearchNodePool, 1228);
}

CAreaSearchNode *CAreaSearchNode::GetNextNonOptimizedNode() {
    for (CAreaSearchNode *node = (CAreaSearchNode *)GetNextElement(); node; node = (CAreaSearchNode *)node->GetNextElement()) {
        if (!node->optimized)
            return node;
    }
    return 0;
}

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

int CAreaSearchNode::DirectPathToSearchNodeOk(CAreaSearchNode *target) {
    CLine2 line = CLine2(Flat(position.x, position.y), Flat(target->position.x, target->position.y));
    int result;
    if (!line.IsDegenerate())
        result = DirectPathOk(line, target);
    else
        result = 1;
    return result;
}

int CAreaSearchNode::DirectPathToPositionOk(const CVector3 &end, CAreaSearchNode *target) {
    CLine2 line = CLine2(Flat(position.x, position.y), Flat(end.x, end.y));
    if (line.IsDegenerate())
        return 1;
    if (!DirectPathOk(line, target))
        return 0;
    CAreaSearchNode *last = this;
    while (last->next != target)
        last = (CAreaSearchNode *)last->next;
    CAreaPathNode *hit = target->pathNode->LineIntersectsLinkEdges(line, 0, 0);
    if (!hit || hit != last->pathNode)
        return 0;
    return 1;
}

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
