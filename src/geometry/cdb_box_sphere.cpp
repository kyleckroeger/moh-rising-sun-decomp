// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "CDBGeom.h"
#include "CollisionVector.h"
#include "Sphere.h"

EClsnState CCDBVolBox::TestCollision(const CVolSphere &sphere, CCollision &, bool) const {
    CVector3 p;
    CVector3 diff;
    CollisionSub(diff, sphere.GetCenter(), center);
    DotDotDot(p, axisX, axisY, axisZ, diff);
    float remaining = sphere.radius;
    remaining *= remaining;
    float d = (float)fabs(Component(p, 0));
    if (!(d <= halfWidth)) {
        d -= halfWidth;
        remaining -= d * d;
    }
    d = (float)fabs(Component(p, 1));
    if (!(d <= halfDepth)) {
        d -= halfDepth;
        remaining -= d * d;
    }
    d = (float)fabs(Component(p, 2));
    if (!(d <= halfHeight)) {
        d -= halfHeight;
        remaining -= d * d;
    }
    int result = 2;
    if (!(remaining > 0.0f))
        result = 1;
    return (EClsnState)result;
}
