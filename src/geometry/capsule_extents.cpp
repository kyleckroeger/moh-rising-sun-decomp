// AI-assisted GR8E69 reconstruction. See docs/Collision.md.
#include "Capsule.h"
static inline CVector3 Start(const CLine3 &l) {
    return l.start;
}
static inline CVector3 End(const CLine3 &l) {
    return l.end;
}
static inline void Add(CVector3 &o, const CVector3 &a, const CVector3 &b) {
    o.x = a.x + b.x;
    o.y = a.y + b.y;
    o.z = a.z + b.z;
}
static inline void Sub(CVector3 &o, const CVector3 &a, const CVector3 &b) {
    o.x = a.x - b.x;
    o.y = a.y - b.y;
    o.z = a.z - b.z;
}
static inline float Max(const float &a, const float &b) {
    float q = b;
    if (!(q >= a)) {
        q = a;
    }
    return q;
}
static inline float Min(const float &a, const float &b) {
    float q = b;
    if (!(q <= a)) {
        q = a;
    }
    return q;
}
void CVolCapsule::GetExtents(CVector3 &low, CVector3 &high) const {
    CVector3 amount(radius, radius, radius), a, b;
    const CVector3 &r = amount;
    Sub(a, Start(line), r);
    Sub(b, End(line), r);
    low.x = Min(a.x, b.x);
    low.y = Min(a.y, b.y);
    low.z = Min(a.z, b.z);
    Add(a, Start(line), r);
    Add(b, End(line), r);
    high.x = Max(a.x, b.x);
    high.y = Max(a.y, b.y);
    high.z = Max(a.z, b.z);
}
