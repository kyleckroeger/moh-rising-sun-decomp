// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "CDBGeom.h"
#include "CollisionMath.h"
#include "Sphere.h"

#ifdef DECOMP_COMPARE
EClsnState CCDBTriangle::TestCollision(const CVolSphere &sphere, CCollision &collision, const CDBTri *tri,
                                       bool flag) const {
    CVector3 nearest = GetNearestPoint(sphere.GetCenter(), 0, 0);
    CVector3 diff;
    CollisionSub(diff, sphere.GetCenter(), nearest);
    float distance = sqrtf(diff.LengthSquared());
    float separation = distance - sphere.radius;
    int result = CollisionClassify(separation);
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            float scale = 1.0f / distance;
            SClsnContact contact;
            CollisionScale(contact.normal, diff, scale);
            contact.position = nearest;
            contact.separation = separation;
            contact.feature = (int)tri;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

#endif
