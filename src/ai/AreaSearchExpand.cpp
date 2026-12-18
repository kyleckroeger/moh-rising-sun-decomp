// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"
#include "BotArea.h"

extern int g_bInMultiplayerMode;
CBotArea *GetBotArea(CAreaPathNode *);

CAreaSearchNode *CAIAreaPathFinding::AddChildrenToSearchNodeQueue(CAreaSearchNode *parent,
        const CAreaPathNode *goal, CAreaSearchNodeQueue &queue, CAreaSearchNodeList &list,
        const CVector3 &start, const CVector3 &target) {
    CAreaPathNode *area = parent->pathNode;
    for (unsigned char i = 0; i < area->linkCount; ++i) {
        CAreaPathNode *next = AIPathFinding::GetPathNodeByIndex(area->links[i].NodeIndex());
        if (!next->inArea || (parent->freeLink && parent->freeLink->pathNode == next))
            continue;
        CAreaSearchNode *child = CAreaSearchNode::GetFreeNode();
        if (!child)
            return 0;
        CAreaSearchNode *old = child->Setup(parent, next, goal, start, target, area->links[i].nodeAndType >> 14);
        if (old) {
            if (!old->open && !(child->priority >= old->priority)) {
                child->pathNode->searchNode = child;
                queue.ReplaceElement(old, child);
                CAreaSearchNode::DeleteNode(old);
            } else {
                CAreaSearchNode::DeleteNode(child);
            }
        } else {
            if (goal == next)
                return child;
            queue.Insert(child);
        }
    }
    if (g_bInMultiplayerMode) {
        JumpData *jump = GetBotArea(area)->GetJumpData();
        if (jump) {
            CAreaPathNode *next = AIPathFinding::GetPathNodeByIndex(jump->destinationIndex);
            return AddChildNode(parent, next, goal, queue, list, jump->JumpPoint(), target);
        }
    }
    return 0;
}

CAreaSearchNode *CAIAreaPathFinding::AddChildNode(CAreaSearchNode *parent, CAreaPathNode *area,
        const CAreaPathNode *goal, CAreaSearchNodeQueue &queue, CAreaSearchNodeList &,
        const CVector3 &start, const CVector3 &target) {
    if (parent->freeLink && parent->freeLink->pathNode == area)
        return 0;
    CAreaSearchNode *child = CAreaSearchNode::GetFreeNode();
    if (!child)
        return 0;
    CAreaSearchNode *old = child->Setup(0, area, goal, start, target, 0);
    child->freeLink = parent;
    if (old) {
        if (!old->open && !(child->priority >= old->priority)) {
            child->pathNode->searchNode = child;
            parent->jumpLink = 1;
            queue.ReplaceElement(old, child);
            CAreaSearchNode::DeleteNode(old);
        } else {
            CAreaSearchNode::DeleteNode(child);
        }
    } else {
        parent->jumpLink = 1;
        if (goal == area)
            return child;
        queue.Insert(child);
    }
    return 0;
}

static CAreaSearchNode *GetBestPath(CAreaSearchNodeList &list) {
    CAreaSearchNode *best = 0;
    float closest = 0.0f;
    for (CAreaSearchNode *node = (CAreaSearchNode *)list.head; node;
         node = (CAreaSearchNode *)node->GetNextElement()) {
        float cost = node->bestCost;
        if (!best || !(cost >= closest)) {
            closest = cost;
            best = node;
        }
    }
    return best;
}
