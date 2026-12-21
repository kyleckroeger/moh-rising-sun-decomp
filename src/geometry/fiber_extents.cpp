// AI-assisted GR8E69 reconstruction. See docs/Collision.md.
#include "Fiber.h"
static inline CVector3 Start(const CLine3 &l) {
    return l.start;
}
static inline CVector3 End(const CLine3 &l) {
    return l.end;
}
static inline float GetX(const CVector3 &v) {
    return v.x;
}
static inline float GetY(const CVector3 &v) {
    return v.y;
}
static inline float GetZ(const CVector3 &v) {
    return v.z;
}
void CVolFiber::GetExtents(CVector3 &low, CVector3 &high) const {
    if (!(GetX(Start(line)) >= GetX(End(line)))) {
        low.x = GetX(Start(line));
        high.x = GetX(End(line));
    } else {
        high.x = GetX(Start(line));
        low.x = GetX(End(line));
    }
    if (!(GetY(Start(line)) >= GetY(End(line)))) {
        low.y = GetY(Start(line));
        high.y = GetY(End(line));
    } else {
        high.y = GetY(Start(line));
        low.y = GetY(End(line));
    }
    if (!(GetZ(Start(line)) >= GetZ(End(line)))) {
        low.z = GetZ(Start(line));
        high.z = GetZ(End(line));
    } else {
        high.z = GetZ(Start(line));
        low.z = GetZ(End(line));
    }
}
