// AI-assisted GR8E69 reconstruction. See docs/Collision.md.
#include "Box.h"
#include <math.h>
static inline void Scale(CVector3 &o, const CVector3 &a, float f) {
    o.x = a.x * f;
    o.y = a.y * f;
    o.z = a.z * f;
}
static inline void Absolute(CVector3 &v) {
    v.x = fabsf(v.x);
    v.y = fabsf(v.y);
    v.z = fabsf(v.z);
}
static inline float Max(float a, float b) {
    if (!(b >= a)) {
        b = a;
    }
    return b;
}
static inline float Min(float a, float b) {
    if (!(b <= a)) {
        b = a;
    }
    return b;
}
void CVolBox::GetExtents(CVector3 &low, CVector3 &high) const {
    CVector3 x, y, z;
    Scale(x, axisX, halfSize[0]);
    Absolute(x);
    Scale(y, axisY, halfSize[1]);
    Absolute(y);
    Scale(z, axisZ, halfSize[2]);
    Absolute(z);
    CVector3 a(center), b(center);
    a -= x;
    a -= y;
    a -= z;
    b += x;
    b += y;
    b += z;
    low.x = Min(a.x, b.x);
    low.y = Min(a.y, b.y);
    low.z = Min(a.z, b.z);
    high.x = Max(a.x, b.x);
    high.y = Max(a.y, b.y);
    high.z = Max(a.z, b.z);
}
