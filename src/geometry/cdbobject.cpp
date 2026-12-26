// AI-assisted reconstruction from GR8E69, with Frontline's cdbobject.cpp (CC0) as a reference. A collision database loaded
// from a file, tested against the volumes through its tree of planes and boxes. See docs/Collision.md.
#include "DwiContainers.h"
#include "Sphere.h"
#include "profile.h"
#include <map>
#include "CRC.h"
#include "CDBGeom.h"
#include "CLine3.h"
#include "Frustum.h"
#include "CDBObject.h"
#include "OffsetPtr.h"
#include "AnimatedVolume.h"
#include "Capsule.h"
#include <math.h>
#include "CollisionMath.h"
#include "Fiber.h"
#include "WorldVolume.h"
#include "CSGVolume.h"

extern bool g_bDisablePassThru;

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

// Stand-in: a 1.0f and a 0.0f before the constants of TestCollisionWithTriGroup belong to a function that the linker removed.
static float RemovedFunction1(float value) { return value > 1.0f ? 0.0f : value; }

// Tests a line against a tri group, keeping the nearest contact.
EClsnState TestCollisionWithTriGroup(const CDBTriGroup &group, const CLine3 &line, CCollision &collision, bool flag) {
    int result = 1;
    CVector3 normal(group.normal.x, group.normal.y, group.normal.z);
    CPlane plane(normal, group.distance);
    float a = PlaneDistance(plane.normal, plane.distance, line.GetStart());
    float b = PlaneDistance(plane.normal, plane.distance, line.GetEnd());
    if (!(a * b >= 0.0f)) {
        CDBTri *const *tris = group.tris;
        for (int i = 0; i < -group.mark; i++, tris++) {
            CDBTri *tri = *tris;
            if (g_bDisablePassThru && CSurfaceType::IsPassThru(tri->surface, false))
                break;
            CCDBTriangle triangle(*tri);
            float previous = collision.depth;
            int r = triangle.TestCollision(line, collision, tri, flag);
            if (r != 1) {
                if (!(collision.depth > previous)) {
                    result = r;
                } else {
                    SClsnContact *contact = collision.contacts;
                    collision.depth = previous;
                    if (contact) {
                        SClsnContact *next = contact->next;
                        CCollision::ms_contactPool.Free(contact);
                        collision.contacts = next;
                        if (--collision.contactCount == 0)
                            collision.result = 0;
                    }
                }
            }
        }
    }
    return (EClsnState)result;
}

CCDBObject::CCDBObject(CDB *cdb) : database(cdb) {}

// Stand-in: the linker removed the original. The pool has a second 1.0f here, and Frontline defines this constructor.
CCDBObject::CCDBObject(const CCDBObject &other)
    : database(other.database), extentLow(other.extentLow), extentHigh(other.extentHigh) {}

void CCDBObject::DisablePassThru(bool disable) { g_bDisablePassThru = disable; }

extern "C" double fabs(double);

void CCDBObject::Init(CDB *db) {
    database = db;
    if (database) {
        int base = (int)database;
        offsetPtr(database->triangles, base);
        offsetPtr(database->groups, base);
        offsetPtr(database->leafRoot, base);
        offsetPtr(database->branchRoot, base);
        offsetPtr(database->surfaceTypes, base);

        CDBTriGroup *group = database->groups;
        for (int i = 0; i < database->groupCount; i++) {
            for (int j = 0; j < group->mark; j++) {
                offsetPtr(group->tris[j], base);
                CDBTri *tri = group->tris[j];
                offsetPtr(tri->vertex[0], base);
                offsetPtr(tri->vertex[1], base);
                offsetPtr(tri->vertex[2], base);
            }
            group = (CDBTriGroup *)(group->tris + group->mark);
        }
        CDBLeafNode *leaf = database->leafRoot;
        for (int i = 0; i < database->leafCount; i++) {
            for (int j = 0; j < leaf->groupCount; j++)
                offsetPtr(leaf->groups[j], base);
            leaf = (CDBLeafNode *)(leaf->groups + leaf->groupCount);
        }
        CDBBranchNode *branch = database->branchRoot;
        for (int i = 0; i < database->branchCount; i++, branch++) {
            // The serialized children can be leaves as well as branches.
            offsetPtr((CDBNode *&)branch->front, base);
            offsetPtr((CDBNode *&)branch->back, base);
        }
        if (database->leafCount > 0) {
            const CDBBox &box = database->bounds;
            float dx = (float)fabs(box.row[0].x) * (box.halfSize.x * 0.5f) +
                       (float)fabs(box.row[1].x) * (box.halfSize.y * 0.5f) +
                       (float)fabs(box.row[2].x) * (box.halfSize.z * 0.5f);
            float dy = (float)fabs(box.row[0].y) * (box.halfSize.x * 0.5f) +
                       (float)fabs(box.row[1].y) * (box.halfSize.y * 0.5f) +
                       (float)fabs(box.row[2].y) * (box.halfSize.z * 0.5f);
            float dz = (float)fabs(box.row[0].z) * (box.halfSize.x * 0.5f) +
                       (float)fabs(box.row[1].z) * (box.halfSize.y * 0.5f) +
                       (float)fabs(box.row[2].z) * (box.halfSize.z * 0.5f);
            extentLow.Set(box.row[3].x - dx, box.row[3].y - dy, box.row[3].z - dz);
            extentHigh.Set(box.row[3].x + dx, box.row[3].y + dy, box.row[3].z + dz);
        } else {
            extentLow.Zero();
            extentHigh.Zero();
        }
    } else {
        extentLow.Zero();
        extentHigh.Zero();
    }
}

template <class T>
EClsnState TestCollisionWithTriGroups(const dwi::fast_vec<CDBTriGroup *> &groups, const T &volume, CCollision &collision, bool flag) {
    int result = 1;
    CDBTriGroup **end = groups.end();
    for (CDBTriGroup **it = groups.begin(); it != end; it++) {
        CDBTriGroup *group = *it;
        CVector3 normal(group->normal.x, group->normal.y, group->normal.z);
        CPlane plane(normal, group->distance);
        if (volume.TestCollision(plane, collision, false) != 1) {
            CDBTri **tris = group->tris;
            for (int i = 0; i < -group->mark; i++, tris++) {
                CDBTri *tri = *tris;
                if (g_bDisablePassThru && CSurfaceType::IsPassThru(tri->surface, tri->flags >= 0))
                    break;
                CCDBTriangle triangle(*tri);
                int r = triangle.TestCollision(volume, collision, tri, flag);
                if (r > result)
                    result = r;
            }
        }
    }
    return (EClsnState)result;
}

// The sphere tests each group's plane itself rather than through the virtual call.
template <> inline EClsnState TestCollisionWithTriGroups(const dwi::fast_vec<CDBTriGroup *> &groups, const CVolSphere &sphere, CCollision &collision, bool flag) {
    int result = 1;
    CDBTriGroup **end = groups.end();
    CDBTriGroup **it = groups.begin();
    if (it != end) {
        CVector3 center(sphere.center);
        float radius = sphere.radius;
        for (; it != end; it++) {
            CDBTriGroup *group = *it;
            CVector3 normal(group->normal.x, group->normal.y, group->normal.z);
            float dot = normal.x * center.x + normal.y * center.y;
            dot += normal.z * center.z;
            float dist = fabs(dot - group->distance);
            if (!(dist > radius)) {
                int count = group->mark;
                CDBTri **tris = group->tris;
                if (count != 0) {
                    count = -count;
                    do {
                        CDBTri *tri = *tris;
                        if (g_bDisablePassThru && CSurfaceType::IsPassThru(tri->surface, tri->flags >= 0))
                            break;
                        CCDBTriangle triangle(*tri);
                        int r = triangle.TestCollision(sphere, collision, tri, flag);
                        if (r > result)
                            result = r;
                        tris++;
                    } while (--count != 0);
                }
            }
        }
    }
    return (EClsnState)result;
}

CCDBObject::~CCDBObject() {}

// Stand-in: a 1.0f between the constants of Init and the sphere test.
static float RemovedFunction2(float value) { return value + 1.0f; }

EClsnState CCDBObject::TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CCDBObject::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    CDB *db = database;
    if (!db)
        return (EClsnState)1;
    CDBTriGroup *storage[2048];
    dwi::fast_vec<CDBTriGroup *> groups(storage, 2048);
    EClsnState result = (EClsnState)1;
    EClsnState node;
    if (db->branchCount > 0)
        node = TestCDBBranchNodeCollision(*db->branchRoot, other, collision, flag, groups);
    else
        node = TestCDBLeafNodeCollision(*db->leafRoot, other, collision, flag, groups);
    if (node != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    CDBTriGroup **end = groups.end();
    for (CDBTriGroup **group = groups.begin(); group != end; group++)
        (*group)->mark = -(*group)->mark;
    return result;
}

EClsnState CCDBObject::TestCollision(const CVolSphere &other, CCollision &collision, bool flag) const {
    CDB *db = database;
    if (!db)
        return (EClsnState)1;
    CDBTriGroup *storage[2048];
    dwi::fast_vec<CDBTriGroup *> groups(storage, 2048);
    EClsnState result = (EClsnState)1;
    EClsnState node;
    if (db->branchCount > 0)
        node = TestCDBBranchNodeCollision(*db->branchRoot, other, collision, flag, groups);
    else
        node = TestCDBLeafNodeCollision(*db->leafRoot, other, collision, flag, groups);
    if (node != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    CDBTriGroup **end = groups.end();
    for (CDBTriGroup **group = groups.begin(); group != end; group++)
        (*group)->mark = -(*group)->mark;
    return result;
}

EClsnState CCDBObject::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    CDB *db = database;
    if (!db)
        return (EClsnState)1;
    CDBTriGroup *storage[2048];
    dwi::fast_vec<CDBTriGroup *> groups(storage, 2048);
    EClsnState result = (EClsnState)1;
    EClsnState node;
    if (db->branchCount > 0)
        node = TestCDBBranchNodeCollision(*db->branchRoot, other, collision, flag, groups);
    else
        node = TestCDBLeafNodeCollision(*db->leafRoot, other, collision, flag, groups);
    if (node != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    CDBTriGroup **end = groups.end();
    for (CDBTriGroup **group = groups.begin(); group != end; group++)
        (*group)->mark = -(*group)->mark;
    return result;
}

EClsnState CCDBObject::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    CDB *db = database;
    if (!db)
        return (EClsnState)1;
    CDBTriGroup *storage[2048];
    dwi::fast_vec<CDBTriGroup *> groups(storage, 2048);
    EClsnState result = (EClsnState)1;
    EClsnState node;
    if (db->branchCount > 0)
        node = TestCDBBranchNodeCollision(*db->branchRoot, other, collision, flag, groups);
    else
        node = TestCDBLeafNodeCollision(*db->leafRoot, other, collision, flag, groups);
    if (node != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    CDBTriGroup **end = groups.end();
    for (CDBTriGroup **group = groups.begin(); group != end; group++)
        (*group)->mark = -(*group)->mark;
    return result;
}


EClsnState CCDBObject::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

void CCDBObject::GetExtents(CVector3 &low, CVector3 &high) const {
    low = extentLow;
    high = extentHigh;
}

EClsnState CCDBObject::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    EClsnState state = TestCollision(other.GetLine(), collision, flag);
    if (state == 2 && collision.contacts)
        collision.contacts->subVolume = (int)this;
    return state;
}

// The leaf node tests gather a leaf's unmarked tri groups when the volume reaches its box. These members are inline, and the
// original's object kept the out-of-line copies that this file's tests call.
typedef dwi::fast_vec<CDBTriGroup *> GroupList;

// The node tests are overloads in the original's symbols; this is their shared part.
static inline EClsnState GatherGroups(const CDBLeafNode &node, EClsnState result, GroupList &groups) {
    if (result != 1) {
        for (int i = 0; i < node.groupCount; i++) {
            CDBTriGroup *group = node.groups[i];
            if (group->mark > 0) {
                group->mark = -group->mark;
                groups.push_back(group);
            }
        }
    }
    return result;
}

// The original calls the base class's test here, not CCDBVolBox's override.
inline EClsnState CCDBObject::TestCDBLeafNodeCollision(const CDBLeafNode &node, const CVolBox &volume, CCollision &collision, bool, GroupList &groups) const {
    CCDBVolBox box(node.box);
    return GatherGroups(node, box.CVolBox::TestCollision(volume, collision, false), groups);
}

inline EClsnState CCDBObject::TestCDBLeafNodeCollision(const CDBLeafNode &node, const CVolSphere &volume, CCollision &collision, bool, GroupList &groups) const {
    CCDBVolBox box(node.box);
    return GatherGroups(node, box.TestCollision(volume, collision, false), groups);
}

inline EClsnState CCDBObject::TestCDBLeafNodeCollision(const CDBLeafNode &node, const CVolCapsule &volume, CCollision &collision, bool, GroupList &groups) const {
    CCDBVolBox box(node.box);
    return GatherGroups(node, box.TestCollision(volume, collision, false), groups);
}

inline EClsnState CCDBObject::TestCDBLeafNodeCollision(const CDBLeafNode &node, const CAnimatedVolume &volume, CCollision &collision, bool, GroupList &groups) const {
    CCDBVolBox box(node.box);
    return GatherGroups(node, box.TestCollision(volume, collision, false), groups);
}

// The class's forwarder, which cdbgeom_box_forward.cpp also compares out of line; the original expanded it here.
inline EClsnState CCDBVolBox::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    return CVolBox::TestCollision(other, collision, flag);
}

// Where a volume lies against a node's plane: the distance beyond its extent, or 0 when the plane crosses it.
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

inline EClsnState CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode &root, const CVolBox &volume,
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
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->front, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
        if (node->back && !(side > 0.0f)) {
            if (node->back->type == 1)
                stack.push_back(node->back);
            else {
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->back, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    return (EClsnState)result;
}

static inline float NodeSide(const CDBBranchNode &node, const CVolSphere &volume) {
    CVector3 normal(node.normal.x, node.normal.y, node.normal.z);
    const CVector3 &center = volume.center;
    return SideDistance(PlaneDistance(normal, node.distance, center), volume.radius);
}

inline EClsnState CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode &root, const CVolSphere &volume,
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
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->front, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
        if (node->back && !(side > 0.0f)) {
            if (node->back->type == 1)
                stack.push_back(node->back);
            else {
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->back, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    return (EClsnState)result;
}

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

inline EClsnState CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode &root, const CVolCapsule &volume,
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
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->front, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
        if (node->back && !(side > 0.0f)) {
            if (node->back->type == 1)
                stack.push_back(node->back);
            else {
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->back, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    return (EClsnState)result;
}

inline EClsnState CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode &root, const CAnimatedVolume &volume,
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
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->front, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
        if (node->back && !(side > 0.0f)) {
            if (node->back->type == 1)
                stack.push_back(node->back);
            else {
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)node->back, volume, collision, false, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    return (EClsnState)result;
}

// Descriptive local traversal frame: the target uses a 48-byte stride.
struct CollisionLineFrame {
    CVector3 start, end;
    const CDBBranchNode *node;
} __attribute__((aligned(16)));

// Tests the reached groups at once, unlike the other volumes' versions.
inline EClsnState CCDBObject::TestCDBLeafNodeCollision(const CDBLeafNode &leaf, const CLine3 &line, CCollision &collision, bool flag,
                           dwi::fast_vec<CDBTriGroup *> &groups) const {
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
    return (EClsnState)result;
}

static inline void PointAlong(CVector3 &r, const CVector3 &start, const CVector3 &end, float t) {
    CollisionSub(r, end, start);
    r *= t;
    r += start;
}

// Walks the tree with a plain array of frames. In the original the first
// frame's start is written through a second pointer to the array, as Frontline's `SLocalFrame *base = storage`.
inline EClsnState CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode &root, const CLine3 &line, CCollision &collision, bool flag,
                               dwi::fast_vec<CDBTriGroup *> &groups) const {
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
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)first, line, collision, flag, groups);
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
                r = TestCDBLeafNodeCollision(*(const CDBLeafNode *)second, line, collision, flag, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    return (EClsnState)result;
}

EClsnState CCDBObject::TestCollision(const CLine3 &line, CCollision &collision, bool flag) const {
    CDB *db = database;
    if (!db)
        return (EClsnState)1;
    CDBTriGroup *groupStorage[2048];
    dwi::fast_vec<CDBTriGroup *> groups(groupStorage, 2048);
    int result;
    if (db->branchCount > 0) {
        result = TestCDBBranchNodeCollision(*db->branchRoot, line, collision, flag, groups);
    } else {
        result = TestCDBLeafNodeCollision(*db->leafRoot, line, collision, flag, groups);
    }
    CDBTriGroup **end = groups.end();
    for (CDBTriGroup **p = groups.begin(); p != end; ++p)
        (*p)->mark = -(*p)->mark;
    return (EClsnState)result;
}

// Stand-ins: the pool has 1; 1, 0; 1; 1, 0 between the constants of the line test and the group tests. No function repeats a
// constant, so at least four were removed. Frontline has GetIntersectingTris here, with constants this pool lacks.
// The bodies are guesses.
static float RemovedFunction3(float value) { return value + 1.0f; }
static float RemovedFunction4(float value) { return value > 1.0f ? 0.0f : value; }
static float RemovedFunction5(float value) { return value + 1.0f; }
static float RemovedFunction6(float value) { return value > 1.0f ? 0.0f : value; }
