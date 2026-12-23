// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "AnimatedVolume.h"
#include "Capsule.h"
#include "CDBTraversal.h"

// Whichever end lies nearer the plane decides, unless the capsule crosses it.
static inline float NodeSide(const CDBBranchNode &node, const CVolCapsule &volume) {
    CVector3 normal(node.normal.x, node.normal.y, node.normal.z);
    float distance = node.distance;
    float radius = volume.GetRadius();
    const CLine3 &line = volume.line;
    const CVector3 &start = line.start, &end = line.end;
    CVector3 a(start), b(end);
    float da = VisibilityDot(a, normal) - distance;
    float db = VisibilityDot(b, normal) - distance;
    if (!(da * db <= radius * radius)) {
        if (!((float)fabs(da) > (float)fabs(db)))
            return SideDistance(PlaneDistance(normal, distance, a), radius);
        return SideDistance(PlaneDistance(normal, distance, b), radius);
    }
    return 0.0f;
}

EClsnState CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode &root, const CVolCapsule &volume,
                                                  CCollision &collision, bool,
                                                  dwi::fast_vec<CDBTriGroup *> &groups) const {
    const CDBBranchNode *storage[20];
    dwi::fast_vec<const CDBBranchNode *> stack(storage, 20, 11);
    int result = 1;
    stack.push_back(&root);
    while (stack.count != 0) {
        const CDBBranchNode *node = stack.back();
        stack.pop_back();
        float side = NodeSide(*node, volume);
        int r = 0;
        if (node->front && !(side < 0.0f)) {
            if (node->front->type == 1)
                stack.push_back(node->front);
            else {
                r = TestCDBLeaf(*(const CDBLeafNode *)node->front, volume, collision, groups);
                if (r > result)
                    result = r;
            }
        }
        if (node->back && !(side > 0.0f)) {
            if (node->back->type == 1)
                stack.push_back(node->back);
            else {
                r = TestCDBLeaf(*(const CDBLeafNode *)node->back, volume, collision, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    return (EClsnState)result;
}
