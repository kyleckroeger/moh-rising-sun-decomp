// AI-assisted reconstruction from GR8E69 sphere.cpp. See docs/Collision.md. The visibility test also uses CC0
// Frontline references: docs/research/collision-distance-traversal.md.
#include "DwiContainers.h"
#include "Sphere.h"
#include "profile.h"
#include <map>
#include "CRC.h"
#include "AnimatedVolume.h"
#include "Box.h"
#include "CDBObject.h"
#include "CLine3.h"
#include "CMatrix.h"
#include "CSGVolume.h"
#include "Camera.h"
#include "Capsule.h"
#include "CollisionMath.h"
#include "CollisionProjection.h"
#include "DrawContext.h"
#include "Fiber.h"
#include "Frustum.h"
#include "WorldVolume.h"

IVolume *CVolSphere::Create() const { return new CVolSphere; }

// The centre is transformed and the radius scaled by the matrix's first row.

static inline void TransformTo(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

void CVolSphere::TransformedCopy(const IVolume &volume, const CMatrix &m) {
    const CVolSphere &other = (const CVolSphere &)volume;
    TransformTo(center, m, other.center);
    radius = sqrtf(((const CVector3 &)m.row[0]).LengthSquared()) * other.radius;
}

// A sphere swaps the collision order and lets a generic volume or box run the test.
EClsnState CVolSphere::TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolSphere::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

static inline void SetSub(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
}

EClsnState CVolSphere::TestCollision(const CVolSphere &other, CCollision &collision, bool flag) const {
    CVector3 direction;
    SetSub(direction, other.center, center);
    float distance = sqrtf(direction.LengthSquared());
    if (distance != 0.0f)
        direction *= 1.0f / distance;
    float separation = distance - (radius + other.radius);
    int result = 2;
    if (!(separation < 0.0f))
        result = 1;
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            SClsnContact contact;
            contact.separation = separation;
            contact.normal = direction;
            direction *= radius;
            SetSum(contact.position, center, direction);
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// A sphere's double-dispatch tests. An animated volume is tested
// as a sphere and a fiber as its line.
EClsnState CVolSphere::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    return TestCollision((const CVolSphere &)other, collision, flag);
}

EClsnState CVolSphere::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolSphere::TestCollision(const CWorldVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolSphere::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolSphere::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

EClsnState CVolSphere::TestCollision(const CCDBObject &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolSphere::TestCollision(const CVector3 &point, CCollision &collision, bool flag) const {
    CVector3 direction;
    SetSub(direction, point, center);
    float distance = sqrtf(direction.LengthSquared());
    if (distance != 0.0f)
        direction *= 1.0f / distance;
    float separation = distance - radius;
    int result = 2;
    if (!(separation < 0.0f))
        result = 1;
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            SClsnContact contact;
            contact.separation = separation;
            contact.normal = direction;
            direction *= radius;
            SetSum(contact.position, center, direction);
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// The line test solves the quadratic for the entry point, and a
// degenerate line is a point test at its end.
static inline CVector3 StartCopy(const CLine3 &line) { return CVector3(line.start); }

static inline CVector3 EndCopy(const CLine3 &line) { return CVector3(line.end); }

static inline CVector3 DirectionCopy(const CLine3 &line) { return CVector3(line.direction); }

static inline float DotOf(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

static inline float SumSquares(const CVector3 &v) {
    float sum = v.x * v.x;
    sum += v.y * v.y;
    sum += v.z * v.z;
    return sum;
}

static inline void AddScaled(CVector3 &r, const CVector3 &a, const CVector3 &v, float s) {
    r.x = v.x * s + a.x;
    r.y = v.y * s + a.y;
    r.z = v.z * s + a.z;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

EClsnState CVolSphere::TestCollision(const CLine3 &line, CCollision &collision, bool flag) const {
    const float epsilon = 1e-5f;
    CVector3 direction;
    direction = DirectionCopy(line);
    CVector3 diff;
    SetSub(diff, StartCopy(line), center);
    float t;
    float distSq;
    // Plain reference: reproduces the code shape.
    const CVector3 &dir = direction;
    float a = dir.x * dir.x + dir.y * dir.y;
    a += dir.z * dir.z;
    float dot = DotOf(direction, diff);
    float b = dot + dot;
    float c = SumSquares(diff) - radius * radius;

    if (!(a <= epsilon)) {
        float discriminant = b * b - a * (c * 4.0f);
        if (discriminant < 0.0f) {
            if (flag)
                collision.RaiseResult(1);
            return (EClsnState)1;
        }
        if (!(discriminant <= epsilon)) {
            float root = sqrtf(discriminant);
            float inv = 0.5f / a;
            float t0 = (-b - root) * inv;
            float t1 = (-b + root) * inv;
            if (t0 > 1.0f || t1 < 0.0f) {
                if (flag)
                    collision.RaiseResult(1);
                return (EClsnState)1;
            }
            if (!(t0 < 0.0f)) {
                t = t0;
            } else if (collision.lineTest) {
                t = 0.0f;
            } else {
                if (flag)
                    collision.RaiseResult(2);
                return (EClsnState)2;
            }
        } else {
            t = -b / (a + a);
        }
    } else {
        t = 1.0f;
        collision.depth = t;
        float separation = sqrtf(SumSquares(diff)) - radius;
        int code = 2;
        if (!(separation < 0.0f))
            code = 1;
        if (flag) {
            collision.RaiseResult(code);
            if (code == 2) {
                SClsnContact contact;
                contact.separation = separation;
                contact.position = EndCopy(line);
                contact.normal = diff;
                Normalize(contact.normal);
                contact.feature = 0;
                collision.AddContact(contact);
            }
        }
        return (EClsnState)code;
    }
    if (t < 0.0f || !(t <= 1.0f)) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    collision.depth = t;
    CVector3 point;
    AddScaled(point, StartCopy(line), direction, t);
    int result;
    if (collision.lineTest) {
        distSq = 0.0f;
        result = 2;
    } else {
        SetSub(diff, EndCopy(line), point);
        distSq = diff.LengthSquared();
        result = 2;
    }
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            CVector3 normal;
            SetSub(normal, point, center);
            Normalize(normal);
            SClsnContact contact;
            contact.separation = -sqrtf(distSq);
            contact.position = point;
            contact.normal = normal;
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// The plane test. A contact's position is the center moved along
// the plane normal by the penetration depth.
static inline float PlaneDistance(const CPlane &plane, const CVector3 &point) {
    float sum = plane.normal.x * point.x + plane.normal.y * point.y;
    sum += plane.normal.z * point.z;
    return sum - plane.distance;
}

EClsnState CVolSphere::TestCollision(const CPlane &plane, CCollision &collision, bool flag) const {
    float separation = PlaneDistance(plane, center) - radius;
    int result = 2;
    if (!(separation < 0.0f))
        result = 1;
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            float depth = -separation;
            SClsnContact contact;
            contact.position.x = plane.normal.x * depth;
            contact.position.y = plane.normal.y * depth;
            contact.position.z = plane.normal.z * depth;
            contact.position += center;
            CVector3 &normal = contact.normal; // Plain reference: reproduces the code shape.
            normal.x = -plane.normal.x;
            normal.y = -plane.normal.y;
            normal.z = -plane.normal.z;
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// Sphere-triangle tests are not implemented and return zero.
EClsnState CVolSphere::TestCollision(const CTriangle &, CCollision &, bool) const { return (EClsnState)0; }

// Read through an accessor, so the second use loads it again. Inferred.
static inline float VectorZ(const CVector3 &v) { return v.z; }

// One bit per frustum plane, in the plane array's order. Positions observed, names descriptive.
union SphereClipFlags {
    struct {
        unsigned int plane3 : 1, plane2 : 1, plane4 : 1, plane5 : 1, plane1 : 1, plane0 : 1, unused : 26;
    } bits;
    unsigned int all;
};

// Unlike PlaneDistance, this accumulates one component at a time, as the frustum loops do.
static inline float VisibilityPlaneDistance(const CPlane &plane, const CVector3 &p) {
    return VisibilityDot(plane.normal, p) - plane.distance;
}

int CVolSphere::TestVisibility(CDrawContext &context) const {
    const CCamera &camera = *context.sceneCamera;
    CVector3 view, low, high;
    CollisionViewPoint(view, camera.worldToCamera, center);
    low.x = view.x - radius;
    low.y = view.y - radius;
    low.z = VectorZ(view);
    high.x = view.x + radius;
    high.y = view.y + radius;
    high.z = VectorZ(view);
    ClipPoint clipLow, clipHigh;
    CollisionClipPoint(clipLow, camera.cameraToClip, low);
    CollisionClipPoint(clipHigh, camera.cameraToClip, high);
    float inverse = 1.0f / clipLow.w;
    context.screenLow[0] = clipLow.x * inverse;
    context.screenLow[1] = clipLow.y * inverse;
    inverse = 1.0f / clipHigh.w;
    context.screenHigh[0] = clipHigh.x * inverse;
    context.screenHigh[1] = clipHigh.y * inverse;
    SphereClipFlags outside;
    outside.all = 0;
    SphereClipFlags &inside = *(SphereClipFlags *)&context.clipFlags;
    inside.all = 0;
    float d;
    d = VisibilityPlaneDistance(camera.frustum.planes[0], center);
    outside.bits.plane0 = d - radius > 0.0f;
    inside.bits.plane0 = d + radius > 0.0f;
    d = VisibilityPlaneDistance(camera.frustum.planes[1], center);
    outside.bits.plane1 = d - radius > 0.0f;
    inside.bits.plane1 = d + radius > 0.0f;
    d = VisibilityPlaneDistance(camera.frustum.planes[2], center);
    outside.bits.plane2 = d - radius > 0.0f;
    inside.bits.plane2 = d + radius > 0.0f;
    d = VisibilityPlaneDistance(camera.frustum.planes[3], center);
    outside.bits.plane3 = d - radius > 0.0f;
    inside.bits.plane3 = d + radius > 0.0f;
    d = VisibilityPlaneDistance(camera.frustum.planes[4], center);
    outside.bits.plane4 = d - radius > 0.0f;
    inside.bits.plane4 = d + radius > 0.0f;
    d = VisibilityPlaneDistance(camera.frustum.planes[5], center);
    outside.bits.plane5 = d - radius > 0.0f;
    inside.bits.plane5 = d + radius > 0.0f;
    return outside.all == 0;
}

// The bounding box is the center less and plus the radius.
void CVolSphere::GetExtents(CVector3 &low, CVector3 &high) const {
    const float r = radius;
    CVector3 extent(r, r, r);
    CVector3 &e = extent; // Plain reference: reproduces the code shape.
    const CVector3 &c = center; // Plain reference: reproduces the code shape.
    low.x = center.x - e.x;
    low.y = c.y - e.y;
    low.z = c.z - e.z;
    high.x = center.x + e.x;
    high.y = c.y + e.y;
    high.z = c.z + e.z;
}
