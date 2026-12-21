// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#include "AISplinePath.h"

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

static inline const float &Min(const float &a, const float &b) {
    if (!(a >= b))
        return a;
    return b;
}

float CAISplinePathSegment::GetClosestParameter(float start, const CVector3 &point) {
    CVector3 offset, tangent, acceleration;
    float t = start;
    for (int i = 0; i < 8; ++i) {
        Expand(t, offset);
        offset -= point;
        ExpandDerivative(t, tangent);
        ExpandSecondDerivative(t, acceleration);
        float slope = Dot(offset, tangent);
        float curvature = Dot(tangent, tangent) + Dot(offset, acceleration);
        if (__builtin_fabsf(curvature) <= __builtin_fabsf(slope * 0.0001f))
            break;
        float next = t - slope / curvature;
        if (!(__builtin_fabsf(next - t) >= parameterStep * 0.125f)) {
            if (next < start || next >= 1.0f)
                break;
            return next;
        }
        t = next;
    }

    // Fall back to a bounded scan when the Newton step fails.
    Expand(start, offset);
    offset -= point;
    float best = start;
    float distance = Dot(offset, offset);
    float end = Min(parameterStep + 1.0f, start + parameterStep * 16.0f);
    t = start + parameterStep;
    if (t >= end)
        return best;
    do {
        Expand(t, offset);
        offset -= point;
        float d = Dot(offset, offset);
        if (!(d >= distance)) {
            distance = d;
            best = t;
        }
        t += parameterStep;
    } while (t < end);
    return best;
}
