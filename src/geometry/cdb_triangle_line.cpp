// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "CDBGeom.h"
#include "CLine3.h"
#include "CollisionVector.h"

#define MISS()                                                                                               \
    {                                                                                                        \
        if (flag)                                                                                            \
            collision.RaiseResult(1);                                                                        \
        return (EClsnState)1;                                                                                \
    }
EClsnState CCDBTriangle::TestCollision(const CLine3 &line, CCollision &collision, const CDBTri *tri,
                                       bool flag) const {
    const float parallelTolerance = 1e-5f;
    CVector3 e1, e2, s, p, q, dir;
    if (!collision.lineTest && CSurfaceType::IsSeeThru(tri->surface, false))
        return (EClsnState)1;
    CollisionSub(e1, b, a);
    CollisionSub(e2, c, a);
    dir = CVector3(line.direction);
    CrossProduct(p, dir, e2);
    float det = VisibilityDot(e1, p);
    if (!((float)fabs(det) >= parallelTolerance))
        MISS()
    float inv = 1.0f / det;
    CollisionSub(s, line.GetStart(), a);
    float u = VisibilityDot(s, p) * inv;
    if (u < 0.0f || !(u <= 1.0f))
        MISS()
    CrossProduct(q, s, e1);
    float v = VisibilityDot(dir, q) * inv;
    if (v < 0.0f || !(u + v <= 1.0f))
        MISS()
    float t = VisibilityDot(e2, q) * inv;
    if (t < 0.0f || !(t <= 1.0f))
        MISS()
    CVector3 point;
    CollisionScale(point, dir, t);
    CollisionAdd(point, line.GetStart());
    collision.depth = t;
    CVector3 rest;
    CollisionSub(rest, point, line.GetEnd());
    dir *= 1.0f / line.CachedLength();
    float separation = VisibilityDot(dir, rest);
    int result = 2;
    if (!(separation < 0.0f))
        result = 1;
    if (flag) {
        if (collision.lineTest) {
            result = 2;
            separation = 0.0f;
        }
        collision.RaiseResult(result);
        if (result == 2) {
            SClsnContact contact;
            contact.position = point;
            CrossProduct(contact.normal, e1, e2);
            CollisionNormalize(contact.normal);
            contact.separation = separation;
            contact.feature = (int)tri;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}
