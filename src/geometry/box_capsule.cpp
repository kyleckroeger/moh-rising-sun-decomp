// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "Box.h"
#include "Capsule.h"
#include "CollisionVector.h"

// Local helper's name/signature are preserved in box.cpp's symbols.
extern bool boxcapsule_testaxis(float, float, float, float);
extern float BoxSegmentSqrDistance(const CLine3 &, const CVolBox &, float *, float *, float *, float *);
// Frontline's CLine3 accessors return copies.
static inline CVector3 Copy(const CVector3 &v) { return v; }
// r = a + v * k.
static inline void AddScaled(CVector3 &r, const CVector3 &a, const CVector3 &v, float k) {
    r.x = a.x + v.x * k;
    r.y = a.y + v.y * k;
    r.z = a.z + v.z * k;
}
EClsnState CVolBox::TestCollision(const CVolCapsule &capsule, CCollision &collision, bool flag) const {
    float radius = capsule.GetRadius();
    const CLine3 &line = capsule.line;
    CVector3 start = Copy(line.start);
    CVector3 dir = Copy(line.direction);
    CVector3 diff, projected, delta;
    CollisionSub(diff, start, center);
    float z, t, x, y;
    float squared, distance;
    int result;
    if (boxcapsule_testaxis(VisibilityDot(diff, axisX), VisibilityDot(dir, axisX), halfWidth, radius)) {
        if (flag)
            collision.RaiseResult(1);
        result = 1;
    } else if (boxcapsule_testaxis(VisibilityDot(diff, axisY), VisibilityDot(dir, axisY), halfDepth, radius)) {
        if (flag)
            collision.RaiseResult(1);
        result = 1;
    } else if (boxcapsule_testaxis(VisibilityDot(diff, axisZ), VisibilityDot(dir, axisZ), halfHeight, radius)) {
        if (flag)
            collision.RaiseResult(1);
        result = 1;
    } else {
        line.GetProjection(center, projected, z);
        CollisionSub(delta, projected, center);
        squared = VisibilityDot(delta, delta);
        if (!(squared <= radius * radius)) {
            distance = sqrtf(squared);
            delta *= 1.0f / distance;
            CVector3 a, b, c;
            CollisionScale(a, axisX, halfWidth);
            CollisionScale(b, axisY, halfDepth);
            CollisionScale(c, axisZ, halfHeight);
            CVector3 p;
            DotDotDot(p, a, b, c, delta);
            p.Set((float)fabs(p.x), (float)fabs(p.y), (float)fabs(p.z));
            if (!(distance - (p.x + p.y + p.z) <= radius)) {
                if (flag)
                    collision.RaiseResult(1);
                result = 1;
                goto done;
            }
        }
        squared = BoxSegmentSqrDistance(line, *this, &t, &x, &y, &z);
        result = 2;
        distance = sqrtf(squared) - capsule.GetRadius();
        if (!(distance < 0.0f))
            result = 1;
        if (flag) {
            collision.RaiseResult(result);
            if (result == 2) {
                CVector3 position, normal, onLine, onBox, scaled;
                CollisionScale(scaled, Copy(line.direction), t);
                CollisionSum(onLine, Copy(line.start), scaled);
                CollisionScale(scaled, axisX, x);
                CollisionSum(onBox, center, scaled);
                AddScaled(onBox, onBox, axisY, y);
                CollisionScale(scaled, axisZ, z);
                CollisionAdd(onBox, scaled);
                CollisionSub(normal, onLine, onBox);
                CollisionNormalize(normal);
                CollisionScale(scaled, normal, -capsule.GetRadius());
                CollisionSum(position, onLine, scaled);
                SClsnContact contact;
                contact.separation = distance;
                contact.position = position;
                contact.normal = normal;
                contact.feature = 0;
                collision.AddContact(contact);
            }
        }
    }
done:
    return (EClsnState)result;
}
