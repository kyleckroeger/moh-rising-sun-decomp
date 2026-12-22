// AI-assisted reconstruction of the vector operations shared by the volume tests from GR8E69.
// The forms follow Frontline's CVector3 members (CC0): DotDotDot, Add and Abs. As free functions here, the names are
// inferred, and the row helpers and CollisionSign have no recovered name.
#ifndef GAME_COLLISIONVECTOR_H
#define GAME_COLLISIONVECTOR_H
#include "CollisionMath.h"

// Each component of r is one vector's dot product with v.
static inline void DotDotDot(CVector3 &r, const CVector3 &a, const CVector3 &b, const CVector3 &c, const CVector3 &v) {
    r.Set(VisibilityDot(a, v), VisibilityDot(b, v), VisibilityDot(c, v));
}
// The product is built in a temporary first, so r may be one of the operands (Frontline's CVector3::Cross writes directly).
static inline void CrossProduct(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    CVector3 t;
    t.x = a.y * b.z - a.z * b.y;
    t.y = a.z * b.x - a.x * b.z;
    t.z = a.x * b.y - a.y * b.x;
    r.Set(t.x, t.y, t.z);
}
static inline void CollisionAdd(CVector3 &r, const CVector3 &o) {
    r.x += o.x;
    r.y += o.y;
    r.z += o.z;
}
static inline void CollisionAbs(CVector3 &r, const CVector3 &o) {
    r.x = (float)fabs(o.x);
    r.y = (float)fabs(o.y);
    r.z = (float)fabs(o.z);
}
// Frontline's CVector3::operator[].
static inline float Component(const CVector3 &v, int i) { return (&v.x)[i]; }
// The rows of the matrix whose columns are three axes.
static inline CVector3 RowX(const CVector3 &a, const CVector3 &b, const CVector3 &c) { return CVector3(a.x, b.x, c.x); }
static inline CVector3 RowY(const CVector3 &a, const CVector3 &b, const CVector3 &c) { return CVector3(a.y, b.y, c.y); }
static inline CVector3 RowZ(const CVector3 &a, const CVector3 &b, const CVector3 &c) { return CVector3(a.z, b.z, c.z); }

// -1, 0 or 1 by the bits of x. Every expansion in the original keeps x in memory, stores the result back to it and never
// reloads it, which a volatile read of the bits reproduces (inferred).
static inline float CollisionSign(float x) {
    unsigned int bits = *(volatile unsigned int *)&x;
    if (bits & 0x7f800000)
        bits = (bits & 0x80000000) | 0x3f800000;
    else
        bits = 0;
    x = *(float *)&bits;
    return x;
}
#endif
