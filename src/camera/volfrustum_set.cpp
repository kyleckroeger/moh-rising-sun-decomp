// AI-assisted partial GR8E69 reconstruction. See docs/Rendering.md.
#include "VolFrustum.h"
#include "CLine3.h"
bool FindIntersection(const CPlane &, const CLine3 &, CVector3 &);
static inline void NormalizeXY(CVector3 &v) {
    float length = sqrtf(v.LengthSquaredXY());
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    }
}
static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    }
}
static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 v;
    v.x = a.y * b.z - a.z * b.y;
    v.y = a.z * b.x - a.x * b.z;
    v.z = a.x * b.y - a.y * b.x;
    out.Set(v.x, v.y, v.z);
}
static inline void Add(CVector3 &sum, const CVector3 &a, const CVector3 &b) {
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    sum.z = a.z + b.z;
}
static inline void SetRay(CLine3 &ray, const CVector3 &origin, const CVector3 &direction) {
    ray.start = origin;
    ray.direction = direction;
    Add(ray.end, origin, direction);
    ray.lengthValid = 0;
    ray.lengthSquaredValid = 0;
}
void CVolFrustum::Set(float x, float y, float n, float f) {
    if (x == 0.0f) {
        x = 0.1f;
    }
    if (y == 0.0f) {
        y = 0.1f;
    }
    if (!(n >= 0.0f)) {
        n = 0.1f;
    }
    if (!(f >= n)) {
        f = n + 1.0f;
    }
    projectionX = x;
    projectionY = y;
    nearClip = n;
    farClip = f;
    float halfX = x * 0.5f, halfY = y * 0.5f;
    planes[0].normal.Set(0.0f, -1.0f, 0.0f);
    planes[0].distance = -n;
    planes[1].normal.Set(0.0f, 1.0f, 0.0f);
    planes[1].distance = f;
    planes[2].normal.Set(-1.0f, -halfX, 0.0f);
    NormalizeXY(planes[2].normal);
    planes[2].distance = 0.0f;
    planes[3].normal.Set(1.0f, -halfX, 0.0f);
    NormalizeXY(planes[3].normal);
    planes[3].distance = 0.0f;
    planes[4].normal.Set(0.0f, -halfY, 1.0f);
    Normalize(planes[4].normal);
    planes[4].distance = 0.0f;
    planes[5].normal.Set(0.0f, -halfY, -1.0f);
    Normalize(planes[5].normal);
    planes[5].distance = 0.0f;

    point48.Set(0.0f, nearClip + (farClip - nearClip) * 0.5f, 0.0f);
    CLine3 ray;
    CVector3 direction, corner;
    Cross(direction, planes[5].normal, planes[2].normal);
    SetRay(ray, point16, direction);
    FindIntersection(planes[1], ray, corner);
    boundRadius = point48.Distance(corner);
}
