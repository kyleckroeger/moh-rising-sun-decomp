// AI-assisted reconstruction using CC0 Frontline references and GR8E69
// evidence. Provenance and validation:
// docs/research/collision-distance-traversal.md.

#include "Capsule.h"
#include "Camera.h"
#include "CollisionMath.h"
#include "CollisionProjection.h"
#include "DrawContext.h"

#ifdef DECOMP_COMPARE
static inline CVector3 Copy(const CVector3 &v) { return v; }
static inline CVector3 XYZ(const ClipPoint &p) { return CVector3(p.x, p.y, p.z); }
static inline void AddCode(int &code, const ClipPoint &p, int shift) {
    float limit = (float)fabs(p.w);
    if (!(p.x <= limit))
        code |= 1 << shift;
    if (!(p.x >= -limit))
        code |= 2 << shift;
    if (!(p.y <= limit))
        code |= 4 << shift;
    if (!(p.y >= -limit))
        code |= 8 << shift;
    if (!(p.z <= limit))
        code |= 16 << shift;
    if (!(p.z >= -limit))
        code |= 32 << shift;
}
static inline void FirstCode(int &code, const ClipPoint &p) {
    float limit = (float)fabs(p.w);
    code = p.x > limit;
    if (!(p.x >= -limit))
        code |= 2;
    if (!(p.y <= limit))
        code |= 4;
    if (!(p.y >= -limit))
        code |= 8;
    if (!(p.z <= limit))
        code |= 16;
    if (!(p.z >= -limit))
        code |= 32;
}
static inline void Scale(ClipPoint &p, float s) {
    p.x *= s;
    p.y *= s;
    p.z *= s;
    p.w *= s;
}
static inline void Homog(ClipPoint &p) {
    float s = 1.0f / p.w;
    p.x *= s;
    p.y *= s;
    p.z *= s;
    p.w *= s;
}
static inline void HomogR(ClipPoint &p) {
    const float &w = p.w;
    float s = 1.0f / w;
    Scale(p, s);
}
static inline float MinF(float a, float b) { if (!(b <= a)) b = a; return b; }
static inline float MaxF(float a, float b) { if (!(b >= a)) b = a; return b; }
static inline void Minimum(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = MinF(a.x, b.x);
    r.y = MinF(a.y, b.y);
    r.z = MinF(a.z, b.z);
}
static inline void Maximum(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = MaxF(a.x, b.x);
    r.y = MaxF(a.y, b.y);
    r.z = MaxF(a.z, b.z);
}
int CVolCapsule::TestVisibility(CDrawContext &context) const {
    CVector3 extent(radius, radius, 0.0f);
    CVector3 point, lowStart, highStart, lowEnd, highEnd;
    const CCamera &camera = *context.sceneCamera;
    CollisionViewPoint(point, camera.worldToCamera, Copy(line.GetStart()));
    CollisionSub(lowStart, point, extent);
    CollisionSum(highStart, point, extent);
    CollisionViewPoint(point, camera.worldToCamera, Copy(line.GetEnd()));
    CollisionSub(lowEnd, point, extent);
    CollisionSum(highEnd, point, extent);
    ClipPoint a, b, c, d;
    CollisionClipPoint(a, camera.cameraToClip, lowStart);
    CollisionClipPoint(b, camera.cameraToClip, highStart);
    CollisionClipPoint(c, camera.cameraToClip, lowEnd);
    CollisionClipPoint(d, camera.cameraToClip, highEnd);
    int code;
    FirstCode(code, d);
    AddCode(code, c, 6);
    AddCode(code, b, 12);
    AddCode(code, a, 18);
    int visible = 1;
    if (code) {
        int codeD = code & 63;
        code >>= 6;
        int codeC = code & 63;
        code >>= 6;
        int codeB = code & 63;
        code >>= 6;
        int codeA = code & 63;
        if ((codeA & codeB & codeC & codeD) == (codeA | codeB | codeC | codeD))
            visible = 0;
    }
    Scale(a, 1.0f / a.w);
    Scale(b, 1.0f / b.w);
    Scale(d, 1.0f / d.w);
    Scale(c, 1.0f / c.w);
    Minimum(point, XYZ(a), XYZ(c));
    context.screenLowX = point.x;
    context.screenLowY = point.y;
    Maximum(point, XYZ(b), XYZ(d));
    context.screenHighX = point.x;
    context.screenHighY = point.y;
    return visible;
}

#endif
