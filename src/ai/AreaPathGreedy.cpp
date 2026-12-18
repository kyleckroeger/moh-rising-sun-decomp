// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

CAreaPathNode *CAIAreaPathFinding::GreedySearchAwayFromPoint(const CVector3 &point, float distance,
                                                             bool flag) {
    CVector3 delta;
    int changed = 1;
    CVector3 start;
    if (onNetwork)
        start = physics->position;
    else
        start = closestPosition;
    CAreaPathNode *node = AIPathFinding::GetClosestPathNode(start, -1);
    if (!node || !node->ContainsPoint(start))
        return 0;
    CAreaPathNode *best = node;
    // The executable builds this difference even though the calls use both points.
    Subtract(delta, point, start);
    float score = best->GetFurthestVertex(start, point, 0, flag);
    float threshold = distance * distance;
    while (!(score >= threshold) && changed) {
        changed = 0;
        for (unsigned char i = 0; i < best->linkCount; ++i) {
            node = AIPathFinding::GetPathNodeByIndex(best->links[i].NodeIndex());
            if (node) {
                float value = node->GetFurthestVertex(start, point, 0, flag);
                if (!(value <= score)) {
                    best = node;
                    score = value;
                    changed = 1;
                }
            }
        }
    }
    if (score >= threshold)
        return best;
    return 0;
}
