// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_BULLET_REFLECTION_H
#define GAME_BULLET_REFLECTION_H
#include "CVector3.h"

extern "C" float sqrtf(float);
static inline float Dot(const CVector3 &a, const CVector3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 v;
    v.x = a.y * b.z - a.z * b.y;
    v.y = a.z * b.x - a.x * b.z;
    v.z = a.x * b.y - a.y * b.x;
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
}

#endif
