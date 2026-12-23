// AI-assisted reconstruction of the helpers shared by the collision tree walks from GR8E69.
// The shapes follow Frontline's cdbobject.cpp (CC0); helper names are inferred.
#ifndef GAME_CDBTRAVERSAL_H
#define GAME_CDBTRAVERSAL_H
#include "CDBGeom.h"
#include "CollisionMath.h"

static inline float PlaneDistance(const CVector3 &normal, float distance, const CVector3 &point) {
    return VisibilityDot(normal, point) - distance;
}

// Signed distance left between the plane and a volume reaching radius to either side, or 0 when they cross.
static inline float SideDistance(float d, float radius) {
    float side = d - radius;
    if (!(side > 0.0f)) {
        side = d + radius;
        if (!(side <= 0.0f))
            side = 0.0f;
    }
    return side;
}

// Test a leaf's box and gather its triangle groups. A gathered group's mark is negated until the caller has tested it.
template <class T>
inline int TestCDBLeaf(const CDBLeafNode &leaf, const T &volume, CCollision &collision,
                       dwi::fast_vec<CDBTriGroup *> &groups) {
    CCDBVolBox box(leaf.box);
    int result = box.TestCollision(volume, collision, false);
    if (result != 1) {
        for (int i = 0; i < leaf.groupCount; ++i) {
            CDBTriGroup *group = leaf.groups[i];
            if (group->mark > 0) {
                group->mark = -group->mark;
                groups.push_back(group);
            }
        }
    }
    return result;
}
#endif
