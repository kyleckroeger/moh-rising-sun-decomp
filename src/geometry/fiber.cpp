// AI-assisted reconstruction from GR8E69 fiber.cpp.
#include "DwiContainers.h"
#include "Sphere.h"
#include "profile.h"
#include <map>
#include "CRC.h"
#include "Fiber.h"
#include "AnimatedVolume.h"
#include "Box.h"
#include "CDBObject.h"
#include "CMatrix.h"
#include "CSGVolume.h"
#include "Capsule.h"
#include "Frustum.h"
#include "WorldVolume.h"
#include <math.h>

CVolFiber::CVolFiber(const CVolFiber &other) : line(other.line) {}

CVolFiber::CVolFiber(const CVector3 &start, const CVector3 &end) : line(start, end) {}

CVolFiber::CVolFiber(const CLine3 &source) : line(source) {}

// Stand-in: a 1.0f lies between the line constructor's and Create's, so the linker removed a function here, probably one
// that copied a vector. What it did is unknown.
static CVector3 RemovedFunction(const CVolFiber &fiber) { return fiber.line.start; }

CVolFiber::~CVolFiber() {}

// Create allocates a default-constructed fiber.
IVolume *CVolFiber::Create() const { return new CVolFiber; }

// The line's ends are transformed and the line set from them.
static inline CVector3 StartCopy(const CLine3 &line) { return CVector3(line.start); }

static inline CVector3 EndCopy(const CLine3 &line) { return CVector3(line.end); }

static inline void TransformTo(CVector3 &out, const CMatrix &m, CVector3 p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

void CVolFiber::TransformedCopy(const IVolume &volume, const CMatrix &m) {
    const CVolFiber &other = (const CVolFiber &)volume;
    line = other.line;
    CVector3 a;
    CVector3 b;
    TransformTo(a, m, StartCopy(other.line));
    TransformTo(b, m, EndCopy(other.line));
    line.Set(a, b);
}

void CVolFiber::Set(const CVector3 &a, const CVector3 &b) { line.Set(a, b); }

CVector3 CVolFiber::GetStart() const { return line.GetStart(); }

CVector3 CVolFiber::GetEnd() const { return line.GetEnd(); }

const CLine3 &CVolFiber::GetLine() const { return line; }

// In these tests the other volume tests against this fiber's line.
EClsnState CVolFiber::TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolFiber::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    collision.lineTest = 1;
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolFiber::TestCollision(const CVolSphere &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    collision.lineTest = 1;
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolFiber::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    collision.lineTest = 1;
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolFiber::TestCollision(const CCDBObject &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    collision.lineTest = 1;
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolFiber::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    collision.lineTest = 1;
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolFiber::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    collision.lineTest = 1;
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolFiber::TestCollision(const CWorldVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    collision.lineTest = 1;
    return other.TestCollision(*this, collision, flag);
}

static inline CVector3 DirectionCopy(const CLine3 &line) { return CVector3(line.direction); }

static inline void SetSub(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline float DotOf(const CVector3 &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static inline float MagnitudeZ(const CVector3 &v) { return fabs(v.z); }

static inline void SetCross(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    CVector3 c;
    c.x = a.y * b.z - a.z * b.y;
    c.y = a.z * b.x - a.x * b.z;
    c.z = a.x * b.y - a.y * b.x;
    r.x = c.x;
    r.y = c.y;
    r.z = c.z;
}

EClsnState CVolFiber::TestCollision(const CVector3 &point, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    CVector3 direction;
    CVector3 toPoint;
    direction = DirectionCopy(line);
    SetSub(toPoint, point, StartCopy(line));
    float projection = DotOf(direction, toPoint);
    float distance = sqrtf(toPoint.LengthSquared());
    if (projection < distance - 1e-12f || projection > distance + 1e-12f) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    float length = line.CachedLength();
    if (projection < 0.0f || !(projection <= length)) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    if (flag) {
        collision.RaiseResult(2);
        SClsnContact contact;
        if (!(length <= 1e-12f))
            collision.depth = projection / length;
        else
            collision.depth = 0.0f;
        contact.separation = projection;
        float absX = fabs(direction.x);
        float absY = fabs(direction.y);
        if (!(absX >= absY))
            SetCross(contact.normal, direction, CVector3(1.0f, 0.0f, 0.0f));
        else if (!(absY >= MagnitudeZ(direction)))
            SetCross(contact.normal, direction, CVector3(0.0f, 1.0f, 0.0f));
        else
            SetCross(contact.normal, direction, CVector3(0.0f, 0.0f, 1.0f));
        contact.position = point;
        contact.feature = 0;
        collision.AddContact(contact);
    }
    return (EClsnState)2;
}

// A fiber is tested as its line.
EClsnState CVolFiber::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

static inline void SetScaled(CVector3 &r, const CVector3 &a, float s) {
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
}

EClsnState CVolFiber::TestCollision(const CLine3 &other, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    CVector3 p21;
    CVector3 p43;
    CVector3 p13;
    SetSub(p21, EndCopy(line), StartCopy(line));
    SetSub(p43, EndCopy(other), StartCopy(other));
    SetSub(p13, StartCopy(line), StartCopy(other));
    if (!((float)fabs(p21.x) >= 1e-12f) && !((float)fabs(p21.y) >= 1e-12f) && MagnitudeZ(p21) < 1e-12f) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    if (!((float)fabs(p43.x) >= 1e-12f) && !((float)fabs(p43.y) >= 1e-12f) && (float)fabs(p43.z) < 1e-12f) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    float d4321 = DotOf(p43, p21);
    float d4343 = p43.LengthSquared();
    float d2121 = p21.LengthSquared();
    float denom = d2121 * d4343 - d4321 * d4321;
    if ((float)fabs(denom) < 1e-12f) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    float inv = 1.0f / denom;
    float d1321 = DotOf(p13, p21);
    float d1343 = DotOf(p13, p43);
    float mua = (d1343 * d4321 - d1321 * d4343) * inv;
    if (mua < 0.0f || mua > 1.0f) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    float mub = (d4321 * mua + d1343) * inv;
    if (mub < 0.0f || mub > 1.0f) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    CVector3 pa;
    CVector3 pb;
    SetScaled(pa, p21, mua);
    pa += StartCopy(line);
    SetScaled(pb, p43, mub);
    pb += StartCopy(other);
    pa -= pb;
    if ((float)fabs(pa.x) > 0.001f || (float)fabs(pa.y) > 0.001f || !((float)fabs(pa.z) <= 0.001f)) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    if (flag) {
        collision.RaiseResult(2);
        SClsnContact contact;
        CVector3 n;
        CVector3 l;
        SetSub(n, pa, StartCopy(line));
        contact.separation = sqrtf(n.LengthSquared());
        collision.depth = mua;
        n = DirectionCopy(line);
        l = DirectionCopy(other);
        contact.normal.x = n.y * l.z - n.z * l.y;
        contact.normal.y = n.z * l.x - n.x * l.z;
        contact.normal.z = n.x * l.y - n.y * l.x;
        contact.position = pa;
        contact.feature = 0;
        collision.AddContact(contact);
    }
    return (EClsnState)2;
}

// The plane test.
EClsnState CVolFiber::TestCollision(const CPlane &plane, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    float t;
    CVector3 point;
    int hit = plane.GetIntersection(line, t, &point);
    int inRange = 0;
    if (!(t < 0.0f))
        inRange = t <= 1.0f;
    hit &= inRange;
    bool inside = hit;
    if (!inside) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    collision.depth = t;
    int result = 2;
    if (flag) {
        collision.RaiseResult(result);
        SClsnContact contact;
        contact.separation = 0.0f;
        contact.normal.x = -plane.normal.x;
        contact.normal.y = -plane.normal.y;
        contact.normal.z = -plane.normal.z;
        contact.position = point;
        contact.feature = 0;
        collision.AddContact(contact);
    }
    return (EClsnState)result;
}

// Fiber-triangle tests only set the line bit and return zero.
EClsnState CVolFiber::TestCollision(const CTriangle &, CCollision &collision, bool) const {
    collision.lineTest = 1;
    return (EClsnState)0;
}

// Visibility tests a capsule of radius 0.3 around the line.
int CVolFiber::TestVisibility(CDrawContext &context) const {
    CVolCapsule capsule;
    // Plain references: reproduce the code shape.
    CVolCapsule *c = &capsule;
    CLine3 &target = c->line;
    target = line;
    c->radius = 0.3f;
    return c->CVolCapsule::TestVisibility(context);
}

static inline CVector3 Start(const CLine3 &l) {
    return l.start;
}

static inline CVector3 End(const CLine3 &l) {
    return l.end;
}

static inline float GetX(const CVector3 &v) {
    return v.x;
}

static inline float GetY(const CVector3 &v) {
    return v.y;
}

static inline float GetZ(const CVector3 &v) {
    return v.z;
}

void CVolFiber::GetExtents(CVector3 &low, CVector3 &high) const {
    if (!(GetX(Start(line)) >= GetX(End(line)))) {
        low.x = GetX(Start(line));
        high.x = GetX(End(line));
    } else {
        high.x = GetX(Start(line));
        low.x = GetX(End(line));
    }
    if (!(GetY(Start(line)) >= GetY(End(line)))) {
        low.y = GetY(Start(line));
        high.y = GetY(End(line));
    } else {
        high.y = GetY(Start(line));
        low.y = GetY(End(line));
    }
    if (!(GetZ(Start(line)) >= GetZ(End(line)))) {
        low.z = GetZ(Start(line));
        high.z = GetZ(End(line));
    } else {
        high.z = GetZ(Start(line));
        low.z = GetZ(End(line));
    }
}
