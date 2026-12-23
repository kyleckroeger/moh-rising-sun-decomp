// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "AnimatedVolume.h"
#include "Capsule.h"
#include "CDBTraversal.h"

// The class's forwarder, which cdbgeom_box_forward.cpp also compares out of line; the original expanded it here.
inline EClsnState CCDBVolBox::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    return CVolBox::TestCollision(other, collision, flag);
}

static inline float NodeSide(const CDBBranchNode &node, const CVolBox &volume) {
    CVector3 normal(node.normal.x, node.normal.y, node.normal.z);
    float distance = node.distance;
    CVector3 projections;
    const CVector3 &axisX = volume.axisX, &axisY = volume.axisY, &axisZ = volume.axisZ;
    CVector3 &p = projections;
    p.Set(VisibilityDot(axisX, normal), VisibilityDot(axisY, normal), VisibilityDot(axisZ, normal));
    projections.x = (float)fabs(projections.x);
    projections.y = (float)fabs(projections.y);
    projections.z = (float)fabs(projections.z);
    CVector3 extents(volume.halfWidth, volume.halfDepth, volume.halfHeight);
    float radius = VisibilityDot(projections, extents);
    const CVector3 &center = volume.center;
    float d = VisibilityDot(normal, center) - distance;
    float side = d - radius;
    if (!(side > 0.0f)) {
        side = d + radius;
        if (!(side < 0.0f))
            side = 0.0f;
    }
    return side;
}

EClsnState CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode &root, const CVolBox &volume,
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
