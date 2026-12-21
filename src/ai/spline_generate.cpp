// AI-assisted reconstruction from GR8E69. See docs/Paths.md.
#include "AISplinePath.h"
extern "C" float sqrtf(float);
extern "C" void *DWI_alloc(const char *, int, int);
inline void *operator new[](unsigned int n, const char *label) { return DWI_alloc(label, n, 1024); }

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

void CAISplinePath::GenerateTestSplinePath(const CAISplinePathManager &manager, unsigned int count,
                                           const PropVec3 *points, bool reverse) {
    CVector3 *p = (CVector3 *)manager.buffer08;
    float *weight = (float *)manager.buffer0c;
    CVector3 *delta = (CVector3 *)manager.buffer10;
    CVector3 *tangent = (CVector3 *)manager.buffer14;
    unsigned int n = count - 1;
    unsigned int i;
    CVector3 d, c, b, a;
    lastSegment = n;
    segments = new ("source/ai_core/AI_side/AISplinePath.cpp:379") CAISplinePathSegment[count];
    if (reverse) {
        for (i = 0; i < count; ++i) {
            const PropVec3 &src = points[count - i - 1];
            p[i].x = src.x;
            p[i].y = src.y;
            p[i].z = src.z;
        }
    } else {
        for (i = 0; i < count; ++i) {
            p[i].x = points[i].x;
            p[i].y = points[i].y;
            p[i].z = points[i].z;
        }
    }

    // Solve the tridiagonal system for the knot tangents.
    weight[0] = 0.5f;
    for (i = 1; i < n; ++i)
        weight[i] = 1.0f / (4.0f - weight[i - 1]);
    weight[n] = 1.0f / (2.0f - weight[n - 1]);
    Subtract(delta[0], p[1], p[0]);
    delta[0] *= 3.0f * weight[0];
    for (i = 1; i < n; ++i) {
        Subtract(delta[i], p[i + 1], p[i - 1]);
        delta[i] *= 3.0f;
        delta[i] -= delta[i - 1];
        delta[i] *= weight[i];
    }
    Subtract(delta[n], p[n], p[n - 1]);
    delta[n] *= 3.0f;
    delta[n] -= delta[n - 1];
    delta[n] *= weight[n];
    tangent[n] = delta[n];
    for (i = n - 1; i != (unsigned int)-1; --i) {
        Scale(tangent[i], tangent[i + 1], -weight[i]);
        tangent[i] += delta[i];
    }

    CVector3 zero;
    zero.Zero();
    for (i = 0; i < n; ++i) {
        d = p[i];
        c = tangent[i];
        Subtract(b, p[i + 1], p[i]);
        b *= 3.0f;
        CVector3 tmp;
        Scale(tmp, tangent[i], 2.0f);
        tmp += tangent[i + 1];
        b -= tmp;
        Subtract(a, p[i], p[i + 1]);
        a *= 2.0f;
        a += tangent[i];
        a += tangent[i + 1];

        float speed = Dot(a, a) * 1.8f + 3.0f * Dot(a, b) + 2.0f * Dot(a, c) +
                      Dot(b, b) * 1.33333325f + 2.0f * Dot(b, c) + Dot(c, c);
        if (!(speed >= 1.0f)) {
            Subtract(c, p[i + 1], p[i]);
            segments[i].Set(0.25f, zero, zero, c, d);
        } else {
            float step = 0.25f / sqrtf(speed);
            segments[i].Set(step, a, b, c, d);
        }
    }
    segments[n].Set(0.25f, zero, zero, tangent[n], p[n]);
    for (i = 0; i < count; ++i)
        segments[i].next = &segments[i + 1];
    segments[n].next = 0;
}
