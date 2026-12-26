// AI-assisted reconstruction from GR8E69 capsule.cpp.
#include "DwiContainers.h"
#include "profile.h"
#include <map>
#include "Sphere.h"
#include "CRC.h"
#include "Capsule.h"
#include "AnimatedVolume.h"
#include "Box.h"
#include "CDBObject.h"
#include "CMatrix.h"
#include "CSGVolume.h"
#include "Camera.h"
#include "CollisionMath.h"
#include "CollisionProjection.h"
#include "DrawContext.h"
#include "Fiber.h"
#include "Frustum.h"
#include "WorldVolume.h"
#include <math.h>

// Stand-ins: the literals before the sphere test hold two more 1.0f than the functions here explain, so the linker
// removed two functions, each probably copying a vector. They may be constructors like the fiber's; that is a guess.
static CVector3 RemovedFunction1(const CVolCapsule &capsule) { return capsule.line.start; }
static CVector3 RemovedFunction2(const CVolCapsule &capsule) { return capsule.line.end; }

CVolCapsule::~CVolCapsule() {}

// Create allocates a default-constructed capsule.
IVolume *CVolCapsule::Create() const { return new CVolCapsule; }

// The radius is copied, then the line's ends are transformed and
// the line set from them.
static inline CVector3 StartCopy(const CLine3 &line) { return CVector3(line.start); }

static inline CVector3 EndCopy(const CLine3 &line) { return CVector3(line.end); }

static inline void TransformTo(CVector3 &out, const CMatrix &m, CVector3 p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

void CVolCapsule::TransformedCopy(const IVolume &volume, const CMatrix &m) {
    const CVolCapsule &other = (const CVolCapsule &)volume;
    radius = other.radius;
    line = other.line;
    CVector3 a;
    CVector3 b;
    TransformTo(a, m, StartCopy(other.line));
    TransformTo(b, m, EndCopy(other.line));
    line.Set(a, b);
}

// The order-swapping tests of a generic volume and a box.
EClsnState CVolCapsule::TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolCapsule::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

// A sphere is tested from its centre to the nearest point on the
// line.
extern "C" float sqrtf(float);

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

static inline void SetScaled(CVector3 &r, const CVector3 &a, float s) {
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
}

EClsnState CVolCapsule::TestCollision(const CVolSphere &sphere, CCollision &collision, bool flag) const {
    CVector3 nearest;
    CVector3 point = sphere.center;
    CVector3 direction;
    float t;
    line.GetProjection(point, nearest, t);
    if (!(t >= 0.0f)) {
        t = 0.0f;
        nearest = StartCopy(line);
    } else if (!(t <= 1.0f)) {
        t = 1.0f;
        nearest = EndCopy(line);
    }
    SetSub(direction, point, nearest);
    float distance = sqrtf(direction.LengthSquared());
    float separation = distance - radius - sphere.GetRadius();
    int result = 2;
    if (!(separation < 0.0f))
        result = 1;
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            CVector3 offset;
            float length = sqrtf(direction.LengthSquared());
            if (length != 0.0f)
                direction *= 1.0f / length;
            SetScaled(offset, direction, radius);
            SClsnContact contact;
            contact.separation = separation;
            SetSum(contact.position, nearest, offset);
            contact.normal = direction;
            contact.feature = 0;
            contact.subVolume = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

static inline CVector3 DirectionCopy(const CLine3 &line) { return CVector3(line.direction); }

EClsnState CVolCapsule::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    float otherRadius = other.GetRadius();
    // Plain reference: reproduces the code shape.
    const CLine3 &source = other.line;
    CLine3 otherLine = source;
    float radiiSq = radius + otherRadius;
    radiiSq *= radiiSq;
    int alongAxis = 1;
    int pastEnd = 0;
    CVector3 p0;
    CVector3 p1;
    float t0;
    float t1;
    line.GetProjection(StartCopy(otherLine), p0, t0);
    line.GetProjection(EndCopy(otherLine), p1, t1);
    float s;
    float t;
    float distSq;
    line.GetSquaredDistanceBetweenSegments(other.line, s, t, &distSq);
    float length = line.CachedLength();
    if (!(distSq > radiiSq)) {
        float separation;
        if (!(t0 <= 1.0f) && !(t1 <= 1.0f)) {
            float a = (t0 - 1.0f) * length;
            float b = (t1 - 1.0f) * length;
            separation = a;
            if (!(a <= b))
                separation = b;
            pastEnd = 1;
        } else if (!(t0 >= 0.0f) && !(t1 >= 0.0f)) {
            float a = -t0 * length;
            float b = -t1 * length;
            separation = a;
            if (!(a <= b))
                separation = b;
        } else {
            alongAxis = 0;
            float radius2 = other.GetRadius();
            separation = sqrtf(distSq) - (radius + radius2);
        }
        int result = 2;
        if (!(separation < 0.0f))
            result = 1;
        if (flag && result != 1) {
            CVector3 normal;
            CVector3 point;
            if (alongAxis) {
                normal = DirectionCopy(line);
                if (pastEnd) {
                    normal *= -1.0f;
                    point = StartCopy(line);
                } else {
                    point = EndCopy(line);
                }
            } else {
                normal = StartCopy(otherLine);
                normal -= p0;
                float len = sqrtf(normal.LengthSquared());
                if (len != 0.0f)
                    normal *= 1.0f / len;
                SetScaled(point, normal, radius);
                point += p0;
            }
            collision.RaiseResult(result);
            if (result == 2) {
                SClsnContact contact;
                contact.separation = separation;
                contact.position = point;
                contact.normal = normal;
                contact.feature = 0;
                contact.subVolume = 0;
                collision.AddContact(contact);
            }
        }
        return (EClsnState)result;
    }
    return (EClsnState)1;
}

// Double-dispatch tests. A fiber is tested as its line and
// an animated volume as a sphere.
EClsnState CVolCapsule::TestCollision(const CCDBObject &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolCapsule::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    const CLine3 &line = other.GetLine();
    collision.lineTest = 1;
    return TestCollision(line, collision, flag);
}

EClsnState CVolCapsule::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    return TestCollision((const CVolSphere &)other, collision, flag);
}

EClsnState CVolCapsule::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolCapsule::TestCollision(const CWorldVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolCapsule::TestCollision(const CVector3 &point, CCollision &collision, bool flag) const {
    CVector3 nearest;
    CVector3 direction;
    float t;
    line.GetProjection(point, nearest, t);
    if (!(t >= 0.0f)) {
        t = 0.0f;
        nearest = StartCopy(line);
    } else if (!(t <= 1.0f)) {
        t = 1.0f;
        nearest = EndCopy(line);
    }
    SetSub(direction, point, nearest);
    float separation = sqrtf(direction.LengthSquared()) - radius;
    int result = 2;
    if (!(separation < 0.0f))
        result = 1;
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            CVector3 offset;
            float length = sqrtf(direction.LengthSquared());
            if (length != 0.0f)
                direction *= 1.0f / length;
            SetScaled(offset, direction, radius);
            SClsnContact contact;
            contact.separation = separation;
            SetSum(contact.position, nearest, offset);
            contact.normal = direction;
            contact.feature = 0;
            contact.subVolume = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

static inline float NormalizeOf(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
    return length;
}

static inline float DotOf(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

// The structure follows the standard quadratic for a line against a capsule: the infinite
// cylinder, then each end's hemisphere. Local names are descriptive.
static int FindIntersection(const CLine3 &line, const CVolCapsule &capsule, float *t) {
    CVector3 origin = StartCopy(line);
    CVector3 lineDirection = DirectionCopy(line);
    CVector3 u;
    CVector3 v;
    CVector3 w = DirectionCopy(capsule.line);
    float wLength = NormalizeOf(w);
    if (!((float)fabs(w.x) < (float)fabs(w.y))) {
        float inv = 1.0f / sqrtf(w.x * w.x + w.z * w.z);
        u.x = -w.z * inv;
        u.y = 0.0f;
        u.z = w.x * inv;
    } else {
        float inv = 1.0f / sqrtf(w.y * w.y + w.z * w.z);
        u.x = 0.0f;
        u.y = w.z * inv;
        u.z = -w.y * inv;
    }
    v.x = w.y * u.z - w.z * u.y;
    v.y = w.z * u.x - w.x * u.z;
    v.z = w.x * u.y - w.y * u.x;
    CVector3 d;
    d.x = DotOf(u, lineDirection);
    d.y = DotOf(v, lineDirection);
    d.z = DotOf(w, lineDirection);
    float dLength = NormalizeOf(d);
    float invDLength = 1.0f / dLength;
    CVector3 diff;
    SetSub(diff, origin, StartCopy(capsule.line));
    CVector3 p;
    p.x = DotOf(u, diff);
    p.y = DotOf(v, diff);
    p.z = DotOf(w, diff);
    float radiusSquared = capsule.GetRadius();
    radiusSquared *= radiusSquared;
    float a, b, c, discriminant, root, r, height, inv;
    const float epsilon = 1e-5f;
    if (!((float)fabs(d.z) < 1.0f - epsilon)) {
        float axial = radiusSquared - (p.x * p.x + p.y * p.y);
        if (axial < 0.0f)
            return 0;
        root = sqrtf(axial);
        t[0] = -(p.z + root) * invDLength;
        t[1] = (wLength - p.z + root) * invDLength;
        return 2;
    }
    a = d.x * d.x + d.y * d.y;
    b = p.x * d.x + p.y * d.y;
    c = p.x * p.x + p.y * p.y - radiusSquared;
    discriminant = b * b - a * c;
    if (!(discriminant >= 0.0f))
        return 0;
    int count = 0;
    if (!(discriminant <= epsilon)) {
        root = sqrtf(discriminant);
        inv = 1.0f / a;
        r = (-b - root) * inv;
        height = r * d.z + p.z;
        if (!(height < 0.0f) && !(height > wLength))
            t[count++] = r * invDLength;
        r = (-b + root) * inv;
        height = r * d.z + p.z;
        if (!(height < 0.0f) && !(height > wLength))
            t[count++] = r * invDLength;
        if (count == 2)
            return 2;
    } else {
        r = -b / a;
        height = r * d.z + p.z;
        if (!(height < 0.0f) && !(height > wLength)) {
            t[0] = r * invDLength;
            return 1;
        }
    }
    c += p.z * p.z;
    b += p.z * d.z;
    discriminant = b * b - c;
    if (!(discriminant <= epsilon)) {
        root = sqrtf(discriminant);
        r = -b - root;
        height = r * d.z + p.z;
        if (!(height > 0.0f)) {
            t[count++] = r * invDLength;
            if (count == 2)
                return 2;
        }
        r = -b + root;
        height = r * d.z + p.z;
        if (!(height > 0.0f)) {
            t[count++] = r * invDLength;
            if (count == 2)
                return 2;
        }
    } else if (!(discriminant < 0.0f)) {
        r = -b;
        height = r * d.z + p.z;
        if (!(height > 0.0f)) {
            t[count++] = r * invDLength;
            if (count == 2)
                return 2;
        }
    }
    b -= d.z * wLength;
    c += wLength * (wLength - (p.z + p.z));
    discriminant = b * b - c;
    if (!(discriminant <= epsilon)) {
        root = sqrtf(discriminant);
        r = -b - root;
        height = r * d.z + p.z;
        if (!(height < wLength)) {
            t[count++] = r * invDLength;
            if (count == 2)
                return 2;
        }
        r = -b + root;
        height = r * d.z + p.z;
        if (!(height < wLength)) {
            t[count++] = r * invDLength;
            if (count == 2)
                return 2;
        }
    } else if (!(discriminant < 0.0f)) {
        r = -b;
        height = r * d.z + p.z;
        if (!(height < wLength)) {
            t[count++] = r * invDLength;
            if (count == 2)
                return 2;
        }
    }
    return count;
}

EClsnState CVolCapsule::TestCollision(const CLine3 &other, CCollision &collision, bool flag) const {
    if (line.IsDegenerate()) {
        CVolSphere sphere(radius, StartCopy(line));
        return sphere.CVolSphere::TestCollision(other, collision, flag);
    }
    float roots[2];
    float t = 0.0f;
    switch (FindIntersection(other, *this, roots)) {
    case 0:
        t = -1.0f;
        break;
    case 1:
        t = roots[0];
        break;
    case 2:
        if (!(roots[0] >= roots[1]) && !(roots[0] < t))
            t = roots[0];
        else
            t = roots[1];
        break;
    }
    if (t < 0.0f || !(t <= 1.0f)) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    collision.depth = t;
    CVector3 point;
    SetScaled(point, DirectionCopy(other), t);
    point += StartCopy(other);
    CVector3 delta;
    float squared;
    int result;
    if (collision.lineTest) {
        squared = 0.0f;
        result = 2;
    } else {
        SetSub(delta, point, EndCopy(other));
        squared = delta.LengthSquared();
        result = 2;
    }
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            CVector3 nearest;
            float s;
            line.GetProjection(point, nearest, s);
            if (!(s >= 0.0f))
                nearest = StartCopy(line);
            else if (!(s <= 1.0f))
                nearest = EndCopy(line);
            SetSub(delta, point, nearest);
            float length = sqrtf(delta.LengthSquared());
            if (length != 0.0f)
                delta *= 1.0f / length;
            SClsnContact contact;
            contact.separation = -sqrtf(squared);
            contact.normal = delta;
            contact.position = point;
            contact.feature = 0;
            contact.subVolume = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// The plane test, which tests a sphere at the nearer end when the
// line stays on one side.
static inline float PlaneDist(const CPlane &plane, const CVector3 &point) {
    float sum = point.x * plane.normal.x + point.y * plane.normal.y;
    sum += point.z * plane.normal.z;
    return sum - plane.distance;
}

static inline CVector3 StartOf(const CLine3 &line) { return line.GetStart(); }

static inline CVector3 EndOf(const CLine3 &line) { return line.GetEnd(); }

EClsnState CVolCapsule::TestCollision(const CPlane &plane, CCollision &collision, bool flag) const {
    CVector3 start = StartOf(line);
    CVector3 end = EndOf(line);
    float b = PlaneDist(plane, end);
    // Plain reference: reproduces the code shape.
    const CVector3 &s = start;
    float a = PlaneDist(plane, s);
    if (!(a * b <= radius * radius)) {
        float absA = fabs(a);
        float absB = fabs(b);
        if (!(absA > absB)) {
            CVolSphere sphere(radius, start);
            return sphere.CVolSphere::TestCollision(plane, collision, flag);
        }
        CVolSphere sphere(radius, end);
        return sphere.CVolSphere::TestCollision(plane, collision, flag);
    }
    if (flag)
        collision.RaiseResult(2);
    return (EClsnState)2;
}

// Capsule-triangle tests are not implemented and return zero.
EClsnState CVolCapsule::TestCollision(const CTriangle &, CCollision &, bool) const { return (EClsnState)0; }

static inline CVector3 Copy(const CVector3 &v) { return v; }

static inline CVector3 XYZ(const ClipPoint &p) { return CVector3(p.x, p.y, p.z); }

static inline void AddCode(int &code, const ClipPoint &p, int shift, float limit) {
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

static inline void FirstCode(int &code, const ClipPoint &p, float limit) {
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

static inline void StoreXY(float *out, const CVector3 &point) {
    out[0] = point.x;
    out[1] = point.y;
}

static inline void Scale(ClipPoint &p, float s) {
    p.x *= s;
    p.y *= s;
    p.z *= s;
    p.w *= s;
}

static inline float MinF(const float &a, float b) {
    if (!(b <= a))
        b = a;
    return b;
}

static inline float MaxF(const float &a, float b) {
    if (!(b >= a))
        b = a;
    return b;
}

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
    float limit = (float)fabs(d.w);
    FirstCode(code, d, limit);
    limit = (float)fabs(c.w);
    AddCode(code, c, 6, limit);
    limit = (float)fabs(b.w);
    AddCode(code, b, 12, limit);
    limit = (float)fabs(a.w);
    AddCode(code, a, 18, limit);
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
    Scale(c, 1.0f / c.w);
    Scale(d, 1.0f / d.w);
    Minimum(point, XYZ(a), XYZ(c));
    StoreXY(context.screenLow, point);
    Maximum(point, XYZ(b), XYZ(d));
    StoreXY(context.screenHigh, point);
    return visible;
}

static inline CVector3 Start(const CLine3 &l) {
    return l.start;
}

static inline CVector3 End(const CLine3 &l) {
    return l.end;
}

static inline void Add(CVector3 &o, const CVector3 &a, const CVector3 &b) {
    o.x = a.x + b.x;
    o.y = a.y + b.y;
    o.z = a.z + b.z;
}

static inline void Sub(CVector3 &o, const CVector3 &a, const CVector3 &b) {
    o.x = a.x - b.x;
    o.y = a.y - b.y;
    o.z = a.z - b.z;
}

static inline float Max(const float &a, const float &b) {
    float q = b;
    if (!(q >= a)) {
        q = a;
    }
    return q;
}

static inline float Min(const float &a, const float &b) {
    float q = b;
    if (!(q <= a)) {
        q = a;
    }
    return q;
}

void CVolCapsule::GetExtents(CVector3 &low, CVector3 &high) const {
    CVector3 amount(radius, radius, radius), a, b;
    const CVector3 &r = amount;
    Sub(a, Start(line), r);
    Sub(b, End(line), r);
    low.x = Min(a.x, b.x);
    low.y = Min(a.y, b.y);
    low.z = Min(a.z, b.z);
    Add(a, Start(line), r);
    Add(b, End(line), r);
    high.x = Max(a.x, b.x);
    high.y = Max(a.y, b.y);
    high.z = Max(a.z, b.z);
}

void CVolCapsule::SetRadius(float r) { radius = r; }

float CVolCapsule::GetRadius() const { return radius; }
