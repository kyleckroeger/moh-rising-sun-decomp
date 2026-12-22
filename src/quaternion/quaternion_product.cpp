#ifdef DECOMP_COMPARE
#include "CQuaternion.h"
#include "CollisionVector.h"

void CQuaternion::Multiply(CQuaternion other) {
    float scalar = w;
    float otherScalar = other.w;
    CVector3 a(x, y, z), b(other.x, other.y, other.z);
    w = scalar * otherScalar - VisibilityDot(a, b);
    CVector3 v;
    CrossProduct(v, a, b);
    a *= otherScalar;
    b *= scalar;
    v += a;
    v += b;
    x = v.x;
    y = v.y;
    z = v.z;
}

#endif
