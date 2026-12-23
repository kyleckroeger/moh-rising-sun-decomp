// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "CDBGeom.h"
#include "CLine3.h"
#include "CollisionMath.h"

extern EClsnState TestCollisionWithTriGroup(const CDBTriGroup &, const CLine3 &, CCollision &, bool);

// Descriptive local traversal frame: the target uses a 48-byte stride.
struct CollisionLineFrame {
    CVector3 start, end;
    const CDBBranchNode *node;
} __attribute__((aligned(16)));

// Frontline's TestCDBLeafNodeCollision<CLine3>.
static inline int TestLeaf(const CDBLeafNode &leaf, const CLine3 &line, CCollision &collision, bool flag,
                           dwi::fast_vec<CDBTriGroup *> &groups) {
    CCDBVolBox box(leaf.box);
    int result = 1;
    if (box.TestCollision(line, collision, false) != 1) {
        for (int i = 0; i < leaf.groupCount; ++i) {
            CDBTriGroup *group = leaf.groups[i];
            if (group->mark > 0) {
                group->mark = -group->mark;
                groups.push_back(group);
                int r = TestCollisionWithTriGroup(*group, line, collision, flag);
                if (r > result)
                    result = r;
            }
        }
    }
    return result;
}

static inline float PlaneDistance(const CVector3 &normal, float distance, const CVector3 &point) {
    return VisibilityDot(normal, point) - distance;
}
static inline void PointAlong(CVector3 &r, const CVector3 &start, const CVector3 &end, float t) {
    CollisionSub(r, end, start);
    r *= t;
    r += start;
}

// Frontline's CCDBObject::TestCDBBranchNodeCollision<CLine3>, here with a plain array of frames. In the original the first
// frame's start is written through a second pointer to the array, as Frontline's `SLocalFrame *base = storage`.
static inline int TestBranches(const CDBBranchNode &root, const CLine3 &line, CCollision &collision, bool flag,
                               dwi::fast_vec<CDBTriGroup *> &groups) {
    CollisionLineFrame stack[20];
    CollisionLineFrame *base = stack;
    int result = 1;
    CVector3 frontEnd, frontStart, backEnd, backStart;
    stack[0].node = &root;
    base->start = line.start;
    stack[0].end = line.end;
    int count = 1;
    while (count != 0) {
        const CollisionLineFrame &frame = stack[--count];
        const CDBBranchNode *first = 0, *second = 0;
        CVector3 normal(frame.node->normal.x, frame.node->normal.y, frame.node->normal.z);
        float d0 = PlaneDistance(normal, frame.node->distance, frame.start);
        float d1 = PlaneDistance(normal, frame.node->distance, frame.end);
        if (!(d0 < 0.0f)) {
            first = frame.node->front;
            if (!(d1 >= 0.0f)) {
                second = frame.node->back;
                PointAlong(frontEnd, frame.start, frame.end, d0 / (d0 - d1));
                frontStart = frame.start;
                backStart = frontEnd;
                backEnd = frame.end;
            } else {
                frontStart = frame.start;
                frontEnd = frame.end;
            }
        } else {
            first = frame.node->back;
            if (!(d1 < 0.0f)) {
                second = frame.node->front;
                PointAlong(backEnd, frame.start, frame.end, -d0 / (d1 - d0));
                backStart = frame.start;
                frontStart = backEnd;
                frontEnd = frame.end;
            } else {
                backStart = frame.start;
                backEnd = frame.end;
            }
        }
        const CDBBranchNode *front = frame.node->front;
        int r = 0;
        if (first) {
            if (first->type == 1) {
                CollisionLineFrame &next = stack[count];
                if (first == front) {
                    next.start = frontStart;
                    next.end = frontEnd;
                } else {
                    next.start = backStart;
                    next.end = backEnd;
                }
                next.node = first;
                ++count;
            } else {
                r = TestLeaf(*(const CDBLeafNode *)first, line, collision, flag, groups);
                if (r > result)
                    result = r;
            }
        }
        if (second) {
            if (second->type == 1) {
                CollisionLineFrame &next = stack[count];
                if (second == front) {
                    next.start = frontStart;
                    next.end = frontEnd;
                } else {
                    next.start = backStart;
                    next.end = backEnd;
                }
                next.node = second;
                ++count;
            } else {
                r = TestLeaf(*(const CDBLeafNode *)second, line, collision, flag, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    return result;
}

EClsnState CCDBObject::TestCollision(const CLine3 &line, CCollision &collision, bool flag) const {
    CDB *db = database;
    if (!db)
        return (EClsnState)1;
    CDBTriGroup *groupStorage[2048];
    dwi::fast_vec<CDBTriGroup *> groups(groupStorage, 2048);
    int result;
    if (db->branchCount > 0) {
        result = TestBranches(*db->branchRoot, line, collision, flag, groups);
    } else {
        result = TestLeaf(*db->leafRoot, line, collision, flag, groups);
    }
    CDBTriGroup **end = groups.end();
    for (CDBTriGroup **p = groups.begin(); p != end; ++p)
        (*p)->mark = -(*p)->mark;
    return (EClsnState)result;
}
