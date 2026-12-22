// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "Box.h"
#include "CollisionVector.h"
#include "Frustum.h"

// The signed distance of a point from the plane; out receives its projection.
static inline float Project(const CPlane &plane, const CVector3 &point, CVector3 &out) {
    float distance = VisibilityDot(plane.normal, point) - plane.distance;
    CollisionScale(out, plane.normal, -distance);
    CollisionAdd(out, point);
    return distance;
}
EClsnState CVolBox::TestCollision(const CPlane &plane, CCollision &collision, bool flag) const {
    CVector3 a, b, c;
    CollisionScale(a, axisX, halfWidth);
    CollisionScale(b, axisY, halfDepth);
    CollisionScale(c, axisZ, halfHeight);
    SClsnContact contact;
    contact.normal.Set(-plane.normal.x, -plane.normal.y, -plane.normal.z);
    CVector3 point;
    CVector3 corner;
    corner = center;
    corner -= a;
    corner -= b;
    corner -= c;
    contact.separation = Project(plane, corner, point);
    contact.position = point;
    float distance;
#define STEP(v, op)                                                                                          \
    corner op v;                                                                                             \
    corner op v;                                                                                             \
    distance = Project(plane, corner, point);                                                                \
    if (!(distance >= contact.separation)) {                                                                 \
        contact.separation = distance;                                                                       \
        contact.position = point;                                                                            \
    }
    STEP(a, +=)
    STEP(b, +=)
    STEP(a, -=)
    STEP(c, +=)
    STEP(b, -=)
    STEP(a, +=)
    STEP(b, +=)
    int result = CollisionClassify(contact.separation);
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}
