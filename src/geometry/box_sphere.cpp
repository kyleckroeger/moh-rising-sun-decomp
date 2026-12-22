// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "Box.h"
#include "CollisionVector.h"
#include "Sphere.h"

EClsnState CVolBox::TestCollision(const CVolSphere &sphere, CCollision &collision, bool flag) const {
    CVector3 diff;
    CollisionSub(diff, sphere.GetCenter(), center);
    CVector3 local;
    DotDotDot(local, axisX, axisY, axisZ, diff);
    CVector3 abs;
    CollisionAbs(abs, local);
    CVector3 normal, closest;
    bool outside = false;
    float maxDist = -3.402823466e38f;
    float distSq = 0.0f;
    float d;
    if (flag) {
        normal.Zero();
        closest = local;
        d = abs.x - halfWidth;
        if (!(d <= 0.0f)) {
            distSq = d * d;
            outside = true;
            float s = CollisionSign(local.x);
            CollisionAdd(normal, CVector3(s * d, 0.0f, 0.0f));
            closest.x = s * halfWidth;
        } else
            maxDist = d;
        d = abs.y - halfDepth;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
            float s = CollisionSign(local.y);
            CollisionAdd(normal, CVector3(0.0f, s * d, 0.0f));
            closest.y = s * halfDepth;
        } else if (!(d <= maxDist))
            maxDist = d;
        d = abs.z - halfHeight;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
            float s = CollisionSign(local.z);
            CollisionAdd(normal, CVector3(0.0f, 0.0f, s * d));
            closest.z = s * halfHeight;
        } else if (!(d <= maxDist))
            maxDist = d;
    } else {
        d = abs.x - halfWidth;
        if (!(d <= 0.0f)) {
            distSq = d * d;
            outside = true;
        } else
            maxDist = d;
        d = abs.y - halfDepth;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
        } else if (!(d <= maxDist))
            maxDist = d;
        d = abs.z - halfHeight;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
        } else if (!(d <= maxDist))
            maxDist = d;
    }
    float separation;
    if (outside)
        separation = sqrtf(distSq) - sphere.GetRadius();
    else
        separation = maxDist - sphere.GetRadius();
    int result = CollisionClassify(separation);
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            SClsnContact contact;
            contact.separation = separation;
            CVector3 rowX(RowX(axisX, axisY, axisZ));
            CVector3 rowY(RowY(axisX, axisY, axisZ));
            CVector3 rowZ(RowZ(axisX, axisY, axisZ));
            DotDotDot(contact.normal, rowX, rowY, rowZ, normal);
            CollisionNormalize(contact.normal);
            DotDotDot(contact.position, rowX, rowY, rowZ, closest);
            CollisionAdd(contact.position, center);
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}
