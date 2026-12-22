// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngInterpolation.h"

void FELerpInteger(long a, long b, float t, long *base, long *out) {
    *out = *base + a + (long)((b - a) * t + 0.5f);
}

void FELerpFloat(float a, float b, float t, float *base, float *out) {
    *out = *base + a + (b - a) * t;
}

void FELerpVector2(FEVector2 &a, FEVector2 &b, float t, FEVector2 *base, FEVector2 *out) {
    out->x = base->x + a.x + (b.x - a.x) * t;
    out->y = base->y + a.y + (b.y - a.y) * t;
}

void FELerpVector3(FEVector3 &a, FEVector3 &b, float t, FEVector3 *base, FEVector3 *out) {
    out->x = base->x + a.x + (b.x - a.x) * t;
    out->y = base->y + a.y + (b.y - a.y) * t;
    out->z = base->z + a.z + (b.z - a.z) * t;
}

// AI-assisted reconstruction from GR8E69; see docs/research/feng-animation-lists.md.
#include "FEngInterpolation.h"
#include <math.h>

// Inferred inline helpers.
static inline FEQuaternion FEQuatScale(const FEQuaternion &a, float scale) {
    FEQuaternion r;
    r.x = a.x * scale;
    r.y = a.y * scale;
    r.z = a.z * scale;
    r.w = a.w * scale;
    return r;
}
static inline FEQuaternion FEQuatAdd(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
}
static inline FEQuaternion FEQuatSubtract(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
}
static inline FEQuaternion FEQuatMultiply(const FEQuaternion &a, const FEQuaternion &b) {
    FEQuaternion r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    r.x += a.x * b.w + b.x * a.w;
    r.y += a.y * b.w + b.y * a.w;
    r.z += a.z * b.w + b.z * a.w;
    r.w = a.w * b.w - (a.x * b.x + a.y * b.y + a.z * b.z);
    return r;
}
static inline float FEQuatDot(const FEQuaternion &a, const FEQuaternion &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}
static inline void FEQuatAssign(FEQuaternion &out, const FEQuaternion &in) {
    out.x = in.x;
    out.y = in.y;
    out.z = in.z;
    out.w = in.w;
}

void FELerpQuaternion(FEQuaternion &a, FEQuaternion &b, float t,
                      FEQuaternion *base, FEQuaternion *out) {
    FEQuaternion next = b;
    float dot = FEQuatDot(a, next);
    if (!(dot >= 0.0f)) {
        next.x = -next.x;
        next.y = -next.y;
        next.z = -next.z;
        next.w = -next.w;
        dot = -dot;
    }
    if (!(dot >= 0.999f)) {
        float angle = acosf(dot);
        float sine = sinf(angle);
        float right = sinf(angle * t);
        float left = sinf(angle * (1.0f - t));
        FEQuaternion value = FEQuatScale(FEQuatAdd(FEQuatScale(a, left), FEQuatScale(next, right)), 1.0f / sine);
        next.x = value.x;
        next.y = value.y;
        next.z = value.z;
        next.w = value.w;
    } else {
        // The target uses the original b here, even after negating next above.
        float one = 1.0f;
        FEQuaternion value = FEQuatAdd(a, FEQuatScale(FEQuatSubtract(b, a), t));
        float inverse = one / sqrtf(FEQuatDot(value, value));
        if (!(inverse <= 0.00001f)) {
            value.x *= inverse;
            value.y *= inverse;
            value.z *= inverse;
            value.w *= inverse;
        } else {
            value.x = value.y = value.z = 0.0f;
            value.w = one;
        }
        next.x = value.x;
        next.y = value.y;
        next.z = value.z;
        next.w = value.w;
    }
    FEQuatAssign(*out, FEQuatMultiply(next, *base));
}
