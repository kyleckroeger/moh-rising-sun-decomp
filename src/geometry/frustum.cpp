// AI-assisted reconstruction from GR8E69 frustum.cpp.
#include "DwiContainers.h"
#include "profile.h"
#include <map>
#include "VolFrustum.h"
#include "Box.h"
#include "CLine3.h"
#include "CMatrix.h"
#include "DrawContext.h"
#include "Frustum.h"
#include <math.h>

static inline CVector3 StartCopy(const CLine3 &line) { return CVector3(line.start); }

static inline CVector3 DirectionCopy(const CLine3 &line) { return CVector3(line.direction); }

static inline void SetScaled(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

bool FindIntersection(const CPlane &plane, const CLine3 &line, CVector3 &point) {
    CVector3 direction;
    direction = DirectionCopy(line);
    const CVector3 &d = direction;
    const CVector3 &n = plane.normal;
    float denominator = n.x * d.x + n.y * d.y;
    denominator += n.z * d.z;
    float numerator;
    {
        CVector3 start(line.start);
        numerator = n.x * start.x + n.y * start.y;
        numerator += n.z * start.z;
    }
    float t;
    float absolute = fabs(denominator);
    if (!(absolute <= line.CachedLength() * 0.00174532796f)) {
        t = (plane.distance - numerator) / denominator;
    } else {
        float limit = sqrtf(StartCopy(line).LengthSquared()) * 0.00174532796f;
        if (!((float)fabs(numerator) <= limit))
            t = -1.0f;
        else
            t = 1.0f;
    }
    SetScaled(point, direction, t);
    point += StartCopy(line);
    return true;
}

CVolFrustum::CVolFrustum(const CVolFrustum &other) {
    for (int i = 0; i < 6; i++)
        planes[i] = other.planes[i];
}

CVolFrustum::~CVolFrustum() {
}

CVolFrustum &CVolFrustum::operator=(const CVolFrustum &other) {
    for (int i = 0; i < 6; i++)
        planes[i] = other.planes[i];
    return *this;
}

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

static inline void TransformPoint(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

void CVolFrustum::Transform(const CMatrix &m) {
    for (int i = 0; i < 6; i++)
        planes[i].Transform(m);
    {
        CVector3 origin(0.0f, 0.0f, 0.0f);
        TransformPoint(point16, m, origin);
    }
    {
        CVector3 ahead(0.0f, 1.0f, 0.0f);
        TransformPoint(point32, m, ahead);
    }
    TransformPoint(boundCenter, m, point48);
}

IVolume *CVolFrustum::Create() const {
    return new CVolFrustum;
}

void DebugMsg(const char *, ...);

void CVolFrustum::TransformedCopy(const IVolume &other, const CMatrix &matrix) {
    CVolFrustum source = (const CVolFrustum &)other;
    for (int i = 0; i < 6; i++) {
        planes[i] = source.planes[i];
        planes[i].Transform(matrix);
    }
}

EClsnState CVolFrustum::TestCollision(const IVolume &, CCollision &, bool) const {
    DebugMsg("Undefined: CVolFrustum::TestCollision(const IVolume& volume, CCollision& context, bool findContacts)\n");
    return (EClsnState)0;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

// The box's projected half extent on each plane's normal against the center's distance.
EClsnState CVolFrustum::TestCollision(const CVolBox &box, CCollision &, bool) const {
    CVector3 half(box.halfWidth, box.halfDepth, box.halfHeight);
    CVector3 axisX(box.axisX), axisY(box.axisY), axisZ(box.axisZ), center(box.center);
    const CPlane *plane = planes;
    for (int i = 0; i < 6; i++, plane++) {
        CVector3 projected;
        projected.x = fabsf(Dot(axisX, plane->normal));
        projected.y = fabsf(Dot(axisY, plane->normal));
        projected.z = fabsf(Dot(axisZ, plane->normal));
        float reach = Dot(projected, half);
        float distance = Dot(plane->normal, center) - plane->distance;
        if (!(distance <= reach))
            return (EClsnState)1;
    }
    return (EClsnState)2;
}

static inline float SignedDistance(const CPlane &plane, const CVector3 &point) {
    float sum = plane.normal.x * point.x + plane.normal.y * point.y;
    sum += plane.normal.z * point.z;
    return sum - plane.distance;
}

// The bounding sphere against each plane: apart when beyond any plane, otherwise touching.
EClsnState CVolFrustum::TestCollision(const CVolSphere &sphere, CCollision &, bool) const {
    float radius = sphere.GetRadius();
    for (int i = 0; i < 6; i++) {
        const CVector3 &center = sphere.GetCenter();
        float distance = SignedDistance(planes[i], center);
        if (!(distance <= radius))
            return (EClsnState)1;
        if (!(distance >= radius) && distance > -radius)
            break;
    }
    return (EClsnState)2;
}

EClsnState CVolFrustum::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CWorldVolume &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CCDBObject &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CVector3 &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CLine3 &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CPlane &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CVolFrustum::TestCollision(const CTriangle &other, CCollision &collision, bool flag) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return bound->CVolSphere::TestCollision(other, collision, flag);
}

int CVolFrustum::TestVisibility(CDrawContext &context) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    return context.IsSphereVisible(*(const COORD3 *)&(const CVector3 &)bound->GetCenter(), bound->radius);
}

void CVolFrustum::GetExtents(CVector3 &low, CVector3 &high) const {
    CVolSphere sphere;
    CVolSphere *bound = &sphere;
    bound->center = boundCenter;
    bound->SetRadius(boundRadius);
    bound->CVolSphere::GetExtents(low, high);
}

// Stand-in for a function the original linker dropped. Proven: this file's literals hold a -1.0f and a 1.0f after
// GetExtents' own and before the default constructor's, and nothing left in the game uses them. That one function
// held both, and its name, place in the class and body, are guesses.
CVector3 CVolFrustum::UnknownAfterGetExtents() const { return CVector3(-1.0f, -1.0f, -1.0f); }
