// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#ifndef MOH_CHARACTER_PLAYBACK_MATH_H
#define MOH_CHARACTER_PLAYBACK_MATH_H
#include "EAGLTransform.h"

namespace EALA {
namespace Character {
static inline void InvertRotation(COORD4 &q) {
    float len2 = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    q.x /= -len2;
    q.y /= -len2;
    q.z /= -len2;
    q.w /= len2;
}

// This product applies a first, then b. The component order is significant.
static inline void Product(COORD4 &out, const COORD4 &a, const COORD4 &b) {
    out.x = a.x * b.w - a.y * b.z + a.z * b.y + a.w * b.x;
    out.y = a.x * b.z + a.y * b.w - a.z * b.x + a.w * b.y;
    out.z = -a.x * b.y + a.y * b.x + a.z * b.w + a.w * b.z;
    out.w = -a.x * b.x - a.y * b.y - a.z * b.z + a.w * b.w;
}

static inline void Rotate(COORD3 &out, const COORD3 &v, const COORD4 &q) {
    float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z;
    float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    float xx = q.x * x2, xy = q.x * y2, xz = q.x * z2;
    float yy = q.y * y2, yz = q.y * z2, zz = q.z * z2;
    out.x = v.x * (1.0f - (yy + zz)) + v.y * (xy - wz) + v.z * (xz + wy);
    out.y = v.x * (xy + wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz - wx);
    out.z = v.x * (xz - wy) + v.y * (yz + wx) + v.z * (1.0f - (xx + yy));
}

} // namespace Character
} // namespace EALA
#endif
