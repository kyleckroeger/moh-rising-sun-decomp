// AI-assisted partial GR8E69 reconstruction. See docs/Geometry.md.
#ifdef DECOMP_COMPARE
#include "CQuaternion.h"

static inline CVector3 CrossProduct(const CVector3 &a, const CVector3 &b) {
    CVector3 result;
    result.x = a.y * b.z - a.z * b.y;
    result.y = a.z * b.x - a.x * b.z;
    result.z = a.x * b.y - a.y * b.x;
    return result;
}
static inline float Dot(const CVector3 &a, const CVector3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

void CQuaternion::Multiply(CQuaternion other) {
    CVector3 a(x, y, z), b(other.x, other.y, other.z);
    // Save the original scalar for the second vector after the scalar update.
    float scalar = w;
    w = w * other.w - Dot(a, b);
    CVector3 v = CrossProduct(a, b);
    a *= other.w;
    b *= scalar;
    v += a;
    v += b;
    x = v.x;
    y = v.y;
    z = v.z;
}

#endif
