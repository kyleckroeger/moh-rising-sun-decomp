// AI-assisted reconstruction from GR8E69: a collision database's boxes and triangles, tested against the volumes. The names of
// the file's static functions are original. See docs/Collision.md.
#include "DwiContainers.h"
#include "Sphere.h"
#include "profile.h"
#include <map>
#include <math.h>
#include "ISceneNode.h"
#include "CollisionMath.h"
#include "CDBGeom.h"
#include "CollisionVector.h"
#include "AnimatedVolume.h"
#include "CDBObject.h"
#include "CSGVolume.h"
#include "Capsule.h"
#include "Fiber.h"
#include "WorldVolume.h"
#include "Frustum.h"
#include "CLine3.h"
#include "CTriangle.h"
#include "CDBTriangle.h"

// The type's name is original. The axes are the box's three, the triangle's normal and the nine cross products, in order.
enum EBoxTriSeperatingAxis { BoxTriAxisNone };

static bool separate(float radius, float p0, float p1, float p2, EBoxTriSeperatingAxis axis, float &best,
                     EBoxTriSeperatingAxis &bestAxis) {
    float d;
    if (!(p0 < 0.0f)) {
        if (!(p1 <= p2))
            p1 = p2;
        float m = p1;
        d = p0 - radius;
        if (!(m >= 0.0f))
            d += m;
    } else {
        if (!(p1 >= p2))
            p1 = p2;
        float m = p1;
        d = -p0 - radius;
        if (!(m <= 0.0f))
            d -= m;
    }
    if (!(d < 0.0f))
        return true;
    if (!((float)fabs(d) >= (float)fabs(best))) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

static bool separate(float radius, float p0, float p1, EBoxTriSeperatingAxis axis, float &best,
                     EBoxTriSeperatingAxis &bestAxis) {
    float d;
    if (!(p0 < 0.0f)) {
        d = p0 - radius;
        if (!(p1 >= 0.0f))
            d += p1;
    } else {
        d = -p0 - radius;
        if (!(p1 <= 0.0f))
            d -= p1;
    }
    if (!(d < 0.0f))
        return true;
    if (!((float)fabs(d) >= (float)fabs(best))) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

static bool separate(float radius, float p, EBoxTriSeperatingAxis axis, float &best,
                     EBoxTriSeperatingAxis &bestAxis) {
    float d = (float)fabs(p) - radius;
    if (!(d < 0.0f))
        return true;
    if (!((float)fabs(d) >= (float)fabs(best))) {
        best = d;
        bestAxis = axis;
    }
    return false;
}

static bool boxline_testaxis(const CVector3 &axis, const CVector3 &offset, const CVector3 &dir, float half,
                             float &tNear, float &tFar) {
    float d = axis.x * dir.x + axis.y * dir.y;
    float e = axis.x * offset.x + axis.y * offset.y;
    e += axis.z * offset.z;
    d += axis.z * dir.z;
    if (!((float)fabs(d) <= 1e-05f)) {
        float inv = 1.0f / d;
        float t1 = (e + half) * inv;
        float t2 = (e - half) * inv;
        if (!(t1 <= t2)) {
            if (!(t2 <= tNear))
                tNear = t2;
            if (!(t1 >= tFar))
                tFar = t1;
        } else {
            if (!(t1 <= tNear))
                tNear = t1;
            if (!(t2 >= tFar))
                tFar = t2;
        }
        if (tNear > tFar)
            return false;
        if (!(tFar >= 0.0f))
            return false;
    } else if (e > half || e < -half) {
        return false;
    }
    return true;
}

static inline void CopyRow(CVector3 &out, const CDBVector &in) {
    out.x = in.x;
    out.y = in.y;
    out.z = in.z;
}

CCDBVolBox::CCDBVolBox(const CDBBox &box) {
    CopyRow(axisX, box.row[0]);
    CopyRow(axisY, box.row[1]);
    CopyRow(axisZ, box.row[2]);
    CopyRow(center, box.row[3]);
    SetWidth(box.halfSize.x);
    SetDepth(box.halfSize.y);
    SetHeight(box.halfSize.z);
}

EClsnState CCDBVolBox::TestCollision(const CVolSphere &sphere, CCollision &, bool) const {
    CVector3 p;
    CVector3 diff;
    CollisionSub(diff, sphere.GetCenter(), center);
    DotDotDot(p, axisX, axisY, axisZ, diff);
    float remaining = sphere.radius;
    remaining *= remaining;
    float d = (float)fabs(Component(p, 0));
    if (!(d <= halfWidth)) {
        d -= halfWidth;
        remaining -= d * d;
    }
    d = (float)fabs(Component(p, 1));
    if (!(d <= halfDepth)) {
        d -= halfDepth;
        remaining -= d * d;
    }
    d = (float)fabs(Component(p, 2));
    if (!(d <= halfHeight)) {
        d -= halfHeight;
        remaining -= d * d;
    }
    int result = 2;
    if (!(remaining > 0.0f))
        result = 1;
    return (EClsnState)result;
}

// A CDB box tests an animated volume as a sphere, a capsule as a
// plain box and does not test CSG volumes.
EClsnState CCDBVolBox::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    return TestCollision((const CVolSphere &)other, collision, flag);
}

EClsnState CCDBVolBox::TestCollision(const CCSGVolume &, CCollision &, bool) const { return (EClsnState)0; }

EClsnState CCDBVolBox::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    return CVolBox::TestCollision(other, collision, flag);
}

// A CDB box tests a plane by the box's radius along the normal.
static inline float DotOf(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

EClsnState CCDBVolBox::TestCollision(const CPlane &plane, CCollision &, bool) const {
    CVector3 proj;
    CVector3 &p = proj;
    p.Set(DotOf(axisX, plane.normal), DotOf(axisY, plane.normal), DotOf(axisZ, plane.normal));
    p.x = (float)fabs(p.x);
    p.y = (float)fabs(p.y);
    p.z = (float)fabs(p.z);
    CVector3 half(halfWidth, halfDepth, halfHeight);
    float radius = DotOf(p, half);
    float distance = DotOf(plane.normal, center) - plane.distance - radius;
    int result = 2;
    if (!(distance < 0.0f))
        result = 1;
    return (EClsnState)result;
}

// A CDB box tests a fiber as its line.
EClsnState CCDBVolBox::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

EClsnState CCDBVolBox::TestCollision(const CLine3 &line, CCollision &, bool) const {
    float nearTime = -3.4028235e38f;
    float farTime = 3.4028235e38f;
    CVector3 offset;
    CollisionSub(offset, center, line.start);
    if (!boxline_testaxis(axisX, offset, line.direction, halfWidth, nearTime, farTime))
        return (EClsnState)1;
    if (!boxline_testaxis(axisY, offset, line.direction, halfDepth, nearTime, farTime))
        return (EClsnState)1;
    if (!boxline_testaxis(axisZ, offset, line.direction, halfHeight, nearTime, farTime))
        return (EClsnState)1;
    if (!(nearTime > 1.0f) && farTime >= 0.0f)
        return (EClsnState)2;
    return (EClsnState)1;
}

EClsnState CCDBVolBox::TestCollision(const CTriangle &tri, CCollision &, bool) const {
    CVector3 e0, e1, normal, diff, p;
    float best = 3.4028235e38f;
    EBoxTriSeperatingAxis bestAxis = (EBoxTriSeperatingAxis)0;
    CollisionSub(diff, tri.a, center);
    CollisionSub(e0, tri.b, tri.a);
    CollisionSub(e1, tri.c, tri.a);
    DotDotDot(p, diff, e0, e1, axisX);
    float a0e0 = p.y;
    float a0e1 = p.z;
    if (separate(halfWidth, p.x, a0e0, a0e1, (EBoxTriSeperatingAxis)1, best, bestAxis))
        return (EClsnState)1;
    DotDotDot(p, diff, e0, e1, axisY);
    float a1e0 = p.y;
    float a1e1 = p.z;
    if (separate(halfDepth, p.x, a1e0, a1e1, (EBoxTriSeperatingAxis)2, best, bestAxis))
        return (EClsnState)1;
    DotDotDot(p, diff, e0, e1, axisZ);
    float a2e0 = p.y;
    float a2e1 = p.z;
    if (separate(halfHeight, p.x, a2e0, a2e1, (EBoxTriSeperatingAxis)3, best, bestAxis))
        return (EClsnState)1;
    CrossProduct(normal, e0, e1);
    CollisionNormalize(normal);
    DotDotDot(p, axisX, axisY, axisZ, normal);
    float a0n = p.x, a1n = p.y, a2n = p.z;
    p.Set((float)fabs(p.x), (float)fabs(p.y), (float)fabs(p.z));
    if (separate(VisibilityDot(p, CVector3(halfWidth, halfDepth, halfHeight)), VisibilityDot(normal, diff), (EBoxTriSeperatingAxis)4, best, bestAxis))
        return (EClsnState)1;
    CVector3 cross00;
    CrossProduct(cross00, axisX, e0);
    float c00 = VisibilityDot(cross00, diff);
    float b2e0 = (float)fabs(a2e0);
    float b1e0 = (float)fabs(a1e0);
    float r5 = halfDepth * b2e0 + halfHeight * b1e0;
    if (separate(r5, c00, a0n, (EBoxTriSeperatingAxis)5, best, bestAxis))
        return (EClsnState)1;
    CVector3 cross01;
    CrossProduct(cross01, axisX, e1);
    float c01 = VisibilityDot(cross01, diff);
    float b2e1 = (float)fabs(a2e1);
    float b1e1 = (float)fabs(a1e1);
    float r6 = halfDepth * b2e1 + halfHeight * b1e1;
    if (separate(r6, c01, -a0n, (EBoxTriSeperatingAxis)6, best, bestAxis))
        return (EClsnState)1;
    float a1e2 = a1e1 - a1e0;
    float a2e2 = a2e1 - a2e0;
    float b2e2 = (float)fabs(a2e2);
    float b1e2 = (float)fabs(a1e2);
    float r7 = halfDepth * b2e2 + halfHeight * b1e2;
    if (separate(r7, c01 - c00, -a0n, (EBoxTriSeperatingAxis)7, best, bestAxis))
        return (EClsnState)1;
    CVector3 cross10;
    CrossProduct(cross10, axisY, e0);
    float c10 = VisibilityDot(cross10, diff);
    float b0e0 = (float)fabs(a0e0);
    float r8 = halfWidth * b2e0 + halfHeight * b0e0;
    if (separate(r8, c10, a1n, (EBoxTriSeperatingAxis)8, best, bestAxis))
        return (EClsnState)1;
    CVector3 cross11;
    CrossProduct(cross11, axisY, e1);
    float c11 = VisibilityDot(cross11, diff);
    float b0e1 = (float)fabs(a0e1);
    float r9 = halfWidth * b2e1 + halfHeight * b0e1;
    if (separate(r9, c11, -a1n, (EBoxTriSeperatingAxis)9, best, bestAxis))
        return (EClsnState)1;
    float a0e2 = a0e1 - a0e0;
    float b0e2 = (float)fabs(a0e2);
    float r10 = halfWidth * b2e2 + halfHeight * b0e2;
    if (separate(r10, c11 - c10, -a1n, (EBoxTriSeperatingAxis)10, best, bestAxis))
        return (EClsnState)1;
    CVector3 cross20;
    CrossProduct(cross20, axisZ, e0);
    float c20 = VisibilityDot(cross20, diff);
    float r11 = halfWidth * b1e0 + halfDepth * b0e0;
    if (separate(r11, c20, a2n, (EBoxTriSeperatingAxis)11, best, bestAxis))
        return (EClsnState)1;
    CVector3 cross21;
    CrossProduct(cross21, axisZ, e1);
    float c21 = VisibilityDot(cross21, diff);
    float r12 = halfWidth * b1e1 + halfDepth * b0e1;
    if (separate(r12, c21, -a2n, (EBoxTriSeperatingAxis)12, best, bestAxis))
        return (EClsnState)1;
    float r13 = halfWidth * b1e2 + halfDepth * b0e2;
    if (separate(r13, c21 - c20, -a2n, (EBoxTriSeperatingAxis)13, best, bestAxis))
        return (EClsnState)1;
    return (EClsnState)CollisionClassify(best);
}

// Stand-in: the pool has the line test's three constants twice, one after the other. The body is a guess.
static float RemovedFunction(float value) {
    if (value < 1e-5f)
        return 1.0f;
    return value > 0.0f ? value : 1.0f;
}

#define MISS()                                                                                               \
    {                                                                                                        \
        if (flag)                                                                                            \
            collision.RaiseResult(1);                                                                        \
        return (EClsnState)1;                                                                                \
    }

EClsnState CCDBTriangle::TestCollision(const CLine3 &line, CCollision &collision, const CDBTri *tri,
                                       bool flag) const {
    const float parallelTolerance = 1e-5f;
    CVector3 e1, e2, s, p, q, dir;
    if (!collision.lineTest && CSurfaceType::IsSeeThru(tri->surface, false))
        return (EClsnState)1;
    CollisionSub(e1, b, a);
    CollisionSub(e2, c, a);
    dir = CVector3(line.direction);
    CrossProduct(p, dir, e2);
    float det = VisibilityDot(e1, p);
    if (!((float)fabs(det) >= parallelTolerance))
        MISS()
    float inv = 1.0f / det;
    CollisionSub(s, line.GetStart(), a);
    float u = VisibilityDot(s, p) * inv;
    if (u < 0.0f || !(u <= 1.0f))
        MISS()
    CrossProduct(q, s, e1);
    float v = VisibilityDot(dir, q) * inv;
    if (v < 0.0f || !(u + v <= 1.0f))
        MISS()
    float t = VisibilityDot(e2, q) * inv;
    if (t < 0.0f || !(t <= 1.0f))
        MISS()
    CVector3 point;
    CollisionScale(point, dir, t);
    CollisionAdd(point, line.GetStart());
    collision.depth = t;
    CVector3 rest;
    CollisionSub(rest, point, line.GetEnd());
    dir *= 1.0f / line.CachedLength();
    float separation = VisibilityDot(dir, rest);
    int result = 2;
    if (!(separation < 0.0f))
        result = 1;
    if (flag) {
        if (collision.lineTest) {
            result = 2;
            separation = 0.0f;
        }
        collision.RaiseResult(result);
        if (result == 2) {
            SClsnContact contact;
            contact.position = point;
            CrossProduct(contact.normal, e1, e2);
            CollisionNormalize(contact.normal);
            contact.separation = separation;
            contact.feature = (int)tri;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

#define FAIL()                          \
    {                                   \
        if (flag)                       \
            collision.RaiseResult(1);   \
        return (EClsnState)1;           \
    }

EClsnState CCDBTriangle::TestCollision(const CVolBox &box, CCollision &collision, const CDBTri *tri,
                                       bool flag) const {
    CVector3 e0, e1, e2, normal, diff, p;
    float h2;
    float h0;
    float h1;
    float best = 3.4028235e38f;
    EBoxTriSeperatingAxis bestAxis = (EBoxTriSeperatingAxis)0;
    CollisionSub(diff, a, CVector3(box.center));
    CollisionSub(e0, b, a);
    CollisionSub(e1, c, a);
    CollisionSub(e2, c, b);
    h0 = box.halfWidth;
    CVector3 a0 = box.axisX;
    DotDotDot(p, diff, e0, e1, a0);
    if (separate(h0, p.x, p.y, p.z, (EBoxTriSeperatingAxis)1, best, bestAxis))
        FAIL();
    h1 = box.halfDepth;
    CVector3 a1 = box.axisY;
    DotDotDot(p, diff, e0, e1, a1);
    if (separate(h1, p.x, p.y, p.z, (EBoxTriSeperatingAxis)2, best, bestAxis))
        FAIL();
    h2 = box.halfHeight;
    CVector3 a2 = box.axisZ;
    DotDotDot(p, diff, e0, e1, a2);
    if (separate(h2, p.x, p.y, p.z, (EBoxTriSeperatingAxis)3, best, bestAxis))
        FAIL();
    CrossProduct(normal, e0, e1);
    CollisionNormalize(normal);
    DotDotDot(p, a0, a1, a2, normal);
    p.Set((float)fabs(p.x), (float)fabs(p.y), (float)fabs(p.z));
    if (separate(VisibilityDot(p, CVector3(h0, h1, h2)), VisibilityDot(normal, diff), (EBoxTriSeperatingAxis)4, best,
                 bestAxis))
        FAIL();
    CVector3 c00;
    CrossProduct(c00, a0, e0);
    if (!(sqrtf(c00.LengthSquared()) <= 0.001f)) {
        CollisionNormalize(c00);
        float q0 = VisibilityDot(c00, diff);
        float q1 = VisibilityDot(c00, e1);
        if (separate(h1 * (float)fabs(VisibilityDot(a1, c00)) + h2 * (float)fabs(VisibilityDot(a2, c00)), q0,
                     q1, (EBoxTriSeperatingAxis)5, best, bestAxis))
            FAIL();
    }
    CVector3 c01;
    CrossProduct(c01, a0, e1);
    if (!(CollisionNormalize(c01) <= 0.001f)) {
        float q0 = VisibilityDot(c01, diff);
        float q1 = VisibilityDot(c01, e0);
        if (separate(h1 * (float)fabs(VisibilityDot(a1, c01)) + h2 * (float)fabs(VisibilityDot(a2, c01)), q0,
                     q1, (EBoxTriSeperatingAxis)6, best, bestAxis))
            FAIL();
    }
    CVector3 c02;
    CrossProduct(c02, a0, e2);
    if (!(CollisionNormalize(c02) <= 0.001f)) {
        DotDotDot(p, diff, e0, e1, c02);
        float q0 = p.x;
        float q1 = p.y;
        float q2 = p.z;
        if (separate(h1 * (float)fabs(VisibilityDot(a1, c02)) + h2 * (float)fabs(VisibilityDot(a2, c02)), q0,
                     q1, q2, (EBoxTriSeperatingAxis)7, best, bestAxis))
            FAIL();
    }
    CVector3 c10;
    CrossProduct(c10, a1, e0);
    if (!(CollisionNormalize(c10) <= 0.001f)) {
        float q0 = VisibilityDot(c10, diff);
        float q1 = VisibilityDot(c10, e1);
        if (separate(h0 * (float)fabs(VisibilityDot(a0, c10)) + h2 * (float)fabs(VisibilityDot(a2, c10)), q0,
                     q1, (EBoxTriSeperatingAxis)8, best, bestAxis))
            FAIL();
    }
    CVector3 c11;
    CrossProduct(c11, a1, e1);
    if (!(CollisionNormalize(c11) <= 0.001f)) {
        float q0 = VisibilityDot(c11, diff);
        float q1 = VisibilityDot(c11, e0);
        if (separate(h0 * (float)fabs(VisibilityDot(a0, c11)) + h2 * (float)fabs(VisibilityDot(a2, c11)), q0,
                     q1, (EBoxTriSeperatingAxis)9, best, bestAxis))
            FAIL();
    }
    CVector3 c12;
    CrossProduct(c12, a1, e2);
    if (!(CollisionNormalize(c12) <= 0.001f)) {
        DotDotDot(p, diff, e0, e1, c12);
        float q0 = p.x;
        float q1 = p.y;
        float q2 = p.z;
        if (separate(h0 * (float)fabs(VisibilityDot(a0, c12)) + h2 * (float)fabs(VisibilityDot(a2, c12)), q0,
                     q1, q2, (EBoxTriSeperatingAxis)10, best, bestAxis))
            FAIL();
    }
    CVector3 c20;
    CrossProduct(c20, a2, e0);
    if (!(CollisionNormalize(c20) <= 0.001f)) {
        float q0 = VisibilityDot(c20, diff);
        float q1 = VisibilityDot(c20, e1);
        if (separate(h0 * (float)fabs(VisibilityDot(a0, c20)) + h1 * (float)fabs(VisibilityDot(a1, c20)), q0,
                     q1, (EBoxTriSeperatingAxis)11, best, bestAxis))
            FAIL();
    }
    CVector3 c21;
    CrossProduct(c21, a2, e1);
    if (!(CollisionNormalize(c21) <= 0.001f)) {
        float q0 = VisibilityDot(c21, diff);
        float q1 = VisibilityDot(c21, e0);
        if (separate(h0 * (float)fabs(VisibilityDot(a0, c21)) + h1 * (float)fabs(VisibilityDot(a1, c21)), q0,
                     q1, (EBoxTriSeperatingAxis)12, best, bestAxis))
            FAIL();
    }
    CVector3 c22;
    CrossProduct(c22, a2, e2);
    if (!(CollisionNormalize(c22) <= 0.001f)) {
        DotDotDot(p, diff, e0, e1, c22);
        float q0 = p.x;
        float q1 = p.y;
        float q2 = p.z;
        if (separate(h0 * (float)fabs(VisibilityDot(a0, c22)) + h1 * (float)fabs(VisibilityDot(a1, c22)), q0,
                     q1, q2, (EBoxTriSeperatingAxis)13, best, bestAxis))
            FAIL();
    }
    int code = CollisionClassify(best);
    if (flag) {
        collision.RaiseResult(code);
        if (code == 2) {
            SClsnContact contact;
            contact.separation = best;
            switch (bestAxis) {
            case 0:
                break;
            case 1:
                contact.normal = a0;
                break;
            case 2:
                contact.normal = a1;
                break;
            case 3:
                contact.normal = a2;
                break;
            case 4:
                contact.normal = normal;
                break;
            case 5:
                contact.normal = c00;
                break;
            case 6:
                contact.normal = c01;
                break;
            case 7:
                contact.normal = c02;
                break;
            case 8:
                contact.normal = c10;
                break;
            case 9:
                contact.normal = c11;
                break;
            case 10:
                contact.normal = c12;
                break;
            case 11:
                contact.normal = c20;
                break;
            case 12:
                contact.normal = c21;
                break;
            case 13:
                contact.normal = c22;
                break;
            }
            contact.feature = (int)tri;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)code;
}

CVector3 CCDBTriangle::GetNearestPoint(const CVector3 &point, float *outS,
                                       float *outT) const {
  CVector3 e0, e1, diff;
  CollisionSub(e0, b, a);
  CollisionSub(e1, c, a);
  CollisionSub(diff, a, point);
  CVector3 p;
  DotDotDot(p, e0, e1, diff, e0);
  float a00 = p.x;
  float a01 = p.y;
  float b0 = p.z;
  DotDotDot(p, e0, e1, diff, e1);
  float a11 = p.y;
  float b1 = p.z;
  float numer, denom, tmp0, tmp1;
  float det = (float)fabs(a00 * a11 - a01 * a01);
  float s = a01 * b1 - a11 * b0;
  float t = a01 * b0 - a00 * b1;

  if (!(s + t > det)) {
    if (!(s >= 0.0f)) {
      if (!(t >= 0.0f)) {
        if (!(b0 >= 0.0f)) {
          t = 0.0f;
          if (-b0 >= a00)
            s = 1.0f;
          else
            s = -b0 / a00;
        } else {
          s = 0.0f;
          if (b1 >= 0.0f)
            t = 0.0f;
          else if (-b1 >= a11)
            t = 1.0f;
          else
            t = -b1 / a11;
        }
      } else {
        s = 0.0f;
        if (b1 >= 0.0f)
          t = 0.0f;
        else if (-b1 >= a11)
          t = 1.0f;
        else
          t = -b1 / a11;
      }
    } else if (!(t >= 0.0f)) {
      t = 0.0f;
      if (b0 >= 0.0f)
        s = 0.0f;
      else if (-b0 >= a00)
        s = 1.0f;
      else
        s = -b0 / a00;
    } else {
      float inverse = 1.0f / det;
      s *= inverse;
      t *= inverse;
    }
  } else {
    if (!(s >= 0.0f)) {
      tmp0 = a01 + b0;
      tmp1 = a11 + b1;
      if (!(tmp1 <= tmp0)) {
        numer = tmp1 - tmp0;
        denom = a00 - 2.0f * a01 + a11;
        if (numer >= denom) {
          s = 1.0f;
          t = 0.0f;
        } else {
          s = numer / denom;
          t = 1.0f - s;
        }
      } else {
        s = 0.0f;
        if (tmp1 <= 0.0f)
          t = 1.0f;
        else if (!(b1 < 0.0f))
          t = 0.0f;
        else
          t = -b1 / a11;
      }
    } else if (!(t >= 0.0f)) {
      tmp0 = a01 + b1;
      tmp1 = a00 + b0;
      if (!(tmp1 <= tmp0)) {
        numer = tmp1 - tmp0;
        denom = a00 - 2.0f * a01 + a11;
        if (!(numer < denom)) {
          t = 1.0f;
          s = 0.0f;
        } else {
          t = numer / denom;
          s = 1.0f - t;
        }
      } else {
        t = 0.0f;
        if (!(tmp1 > 0.0f))
          s = 1.0f;
        else if (!(b0 < 0.0f))
          s = 0.0f;
        else
          s = -b0 / a00;
      }
    } else {
      numer = a11 + b1 - a01 - b0;
      if (!(numer > 0.0f)) {
        s = 0.0f;
        t = 1.0f;
      } else {
        denom = a00 - 2.0f * a01 + a11;
        if (!(numer < denom)) {
          s = 1.0f;
          t = 0.0f;
        } else {
          s = numer / denom;
          t = 1.0f - s;
        }
      }
    }
  }

  CVector3 step, result;
  CollisionScale(step, e0, s);
  CollisionSum(result, a, step);
  CollisionScale(step, e1, t);
  CollisionAdd(result, step);
  if (outS)
    *outS = s;
  if (outT)
    *outT = t;
  return result;
}

EClsnState CCDBTriangle::TestCollision(const CVolSphere &sphere, CCollision &collision, const CDBTri *tri,
                                       bool flag) const {
    CVector3 nearest = GetNearestPoint(sphere.GetCenter(), 0, 0);
    CVector3 diff;
    CollisionSub(diff, sphere.GetCenter(), nearest);
    float distance = sqrtf(diff.LengthSquared());
    float separation = distance - sphere.radius;
    int result = CollisionClassify(separation);
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {

            SClsnContact contact;
            contact.position = nearest;
            CollisionScale(contact.normal, diff, 1.0f / distance);
            contact.separation = separation;
            contact.feature = (int)tri;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// A CDB triangle tests an animated volume as a sphere.
EClsnState CCDBTriangle::TestCollision(const CAnimatedVolume &other, CCollision &collision, const CDBTri *triangle,
                                       bool flag) const {
    return TestCollision((const CVolSphere &)other, collision, triangle, flag);
}

// A dot product one inline level further out: the five coefficients keep their running sums in the variable itself.
static inline float Dot(const CVector3 &a, const CVector3 &b) { return VisibilityDot(a, b); }

// The difference through Set: all three components are computed before any is stored.
static inline void SetDifference(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.Set(a.x - b.x, a.y - b.y, a.z - b.z);
}

// r = a + v * k.
static inline void AddScaled(CVector3 &r, const CVector3 &a, const CVector3 &v, float k) {
    r.x = a.x + v.x * k;
    r.y = a.y + v.y * k;
    r.z = a.z + v.z * k;
}

static inline void SetStartDirection(CLine3 &line, const CVector3 &start, const CVector3 &direction) {
    line.start = start;
    line.direction = direction;
    CollisionSum(line.end, start, direction);
    line.lengthValid = 0;
    line.lengthSquaredValid = 0;
}

#define EDGE0(rparam, sparam, dist)                                                                          \
    SetStartDirection(seg, this->a, e0);                                                                     \
    line.GetSquaredDistanceBetweenSegments(seg, rparam, sparam, &dist)
#define EDGE1(rparam, sparam, dist)                                                                          \
    SetStartDirection(seg, this->a, e1);                                                                     \
    line.GetSquaredDistanceBetweenSegments(seg, rparam, sparam, &dist)
#define EDGE2(rparam, sparam, dist)                                                                          \
    SetStartDirection(seg, this->b, e2);                                                                     \
    line.GetSquaredDistanceBetweenSegments(seg, rparam, sparam, &dist)
#define POINT(p)                                                                                             \
    pt = GetNearestPoint(p, &fS0, &fT0);                                                                     \
    CollisionSub(delta, p, pt);                                                                              \
    fSqrDist0 = VisibilityDot(delta, delta)
#define TAKE()                                                                                               \
    if (!(fSqrDist0 >= fSqrDist)) {                                                                           \
        fSqrDist = fSqrDist0;                                                                                \
        fR = fR0;                                                                                            \
        fS = fS0;                                                                                            \
        fT = fT0;                                                                                            \
    }

EClsnState CCDBTriangle::TestCollision(const CVolCapsule &capsule, CCollision &collision, const CDBTri *tri,
                                       bool flag) const {
    float fSqrDist;
    float fSqrDist0;
    float fR;
    float fS;
    float fT;
    float fR0;
    float fS0;
    float fT0;
    CLine3 seg;
    CVector3 pt;
    CVector3 delta;
    const CLine3 &line = capsule.line;
    const CVector3 &lineStart = line.start, &lineEnd = line.end, &lineDirection = line.direction;
    CVector3 start(lineStart), end(lineEnd), dir(lineDirection);
    CVector3 diff;
    SetDifference(diff, a, start);
    CVector3 e0, e1, e2;
    CollisionSub(e0, b, a);
    CollisionSub(e1, c, a);
    CollisionSub(e2, c, b);
    CVector3 normal;
    CrossProduct(normal, e0, e1);
    float n2 = normal.LengthSquared(), d2 = VisibilityDot(dir, dir);
    float nd = VisibilityDot(normal, dir);
    if (!(nd * nd <= (n2 * d2) * 3.0461696951533668e-6f)) {
        CVector3 a;
        DotDotDot(a, dir, e0, e1, dir);
        float fA00 = a.x;
        float fA01 = -a.y;
        float fA02 = -a.z;
        float fA11 = Dot(e0, e0);
        float fA12 = Dot(e0, e1);
        float fA22 = Dot(e1, e1);
        float fB0 = -VisibilityDot(diff, dir);
        float fB1 = Dot(diff, e0);
        float fB2 = Dot(diff, e1);
        float fCof00 = fA11 * fA22 - fA12 * fA12;
        float fCof01 = fA12 * fA02 - fA01 * fA22;
        float fCof02 = fA01 * fA12 - fA11 * fA02;
        float fCof11 = fA00 * fA22 - fA02 * fA02;
        float fCof12 = fA02 * fA01 - fA00 * fA12;
        float fCof22 = fA00 * fA11 - fA01 * fA01;
        float fInvDet = 1.0f / (fA00 * fCof00 + fA01 * fCof01 + fA02 * fCof02);
        float fRhs0 = -fB0 * fInvDet;
        float fRhs1 = -fB1 * fInvDet;
        float fRhs2 = -fB2 * fInvDet;
        fR = fCof00 * fRhs0 + fCof01 * fRhs1 + fCof02 * fRhs2;
        fS = fCof01 * fRhs0 + fCof11 * fRhs1 + fCof12 * fRhs2;
        fT = fCof02 * fRhs0 + fCof12 * fRhs1 + fCof22 * fRhs2;
        if (!(fR >= 0.0f)) {
            if (!(fS + fT > 1.0f)) {
                if (!(fS >= 0.0f)) {
                    if (!(fT >= 0.0f)) {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        EDGE0(fR0, fS0, fSqrDist0);
                        fT0 = 0.0f;
                        TAKE();
                        POINT(start);
                        fR0 = 0.0f;
                        TAKE();
                    } else {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        POINT(start);
                        fR0 = 0.0f;
                        TAKE();
                    }
                } else if (!(fT >= 0.0f)) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    POINT(start);
                    fR0 = 0.0f;
                    TAKE();
                } else {
                    pt = GetNearestPoint(start, &fS, &fT);
                    CollisionSub(delta, start, pt);
                    fSqrDist = VisibilityDot(delta, delta);
                    fR = 0.0f;
                }
            } else {
                if (!(fS >= 0.0f)) {
                    EDGE1(fR, fT, fSqrDist);
                    fS = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    pt = GetNearestPoint(start, &fS0, &fT0);
                    CollisionSub(diff, start, pt);
                    fSqrDist0 = VisibilityDot(diff, diff);
                    fR0 = 0.0f;
                    TAKE();
                } else if (!(fT >= 0.0f)) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    POINT(start);
                    fR0 = 0.0f;
                    TAKE();
                } else {
                    EDGE2(fR, fT, fSqrDist);
                    fS = 1.0f - fT;
                    POINT(start);
                    fR0 = 0.0f;
                    TAKE();
                }
            }
        } else if (!(fR > 1.0f)) {
            if (!(fS + fT > 1.0f)) {
                if (!(fS >= 0.0f)) {
                    if (!(fT >= 0.0f)) {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        EDGE0(fR0, fS0, fSqrDist0);
                        fT0 = 0.0f;
                        TAKE();
                    } else {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                    }
                } else if (!(fT >= 0.0f)) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                } else {
                    fSqrDist = fR * (fA00 * fR + fA01 * fS + fA02 * fT + 2.0f * fB0) +
                               fS * (fA01 * fR + fA11 * fS + fA12 * fT + 2.0f * fB1) +
                               fT * (fA02 * fR + fA12 * fS + fA22 * fT + 2.0f * fB2) + diff.LengthSquared();
                }
            } else {
                if (!(fS >= 0.0f)) {
                    EDGE1(fR, fT, fSqrDist);
                    fS = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                } else if (!(fT >= 0.0f)) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                } else {
                    EDGE2(fR, fT, fSqrDist);
                    fS = 1.0f - fT;
                }
            }
        } else {
            if (!(fS + fT > 1.0f)) {
                if (!(fS >= 0.0f)) {
                    if (!(fT >= 0.0f)) {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        EDGE0(fR0, fS0, fSqrDist0);
                        fT0 = 0.0f;
                        TAKE();
                        POINT(end);
                        fR0 = 1.0f;
                        TAKE();
                    } else {
                        EDGE1(fR, fT, fSqrDist);
                        fS = 0.0f;
                        POINT(end);
                        fR0 = 1.0f;
                        TAKE();
                    }
                } else if (!(fT >= 0.0f)) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                } else {
                    pt = GetNearestPoint(end, &fS, &fT);
                    CollisionSub(delta, end, pt);
                    fSqrDist = VisibilityDot(delta, delta);
                    fR = 1.0f;
                }
            } else {
                if (!(fS >= 0.0f)) {
                    EDGE1(fR, fT, fSqrDist);
                    fS = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                } else if (!(fT >= 0.0f)) {
                    EDGE0(fR, fS, fSqrDist);
                    fT = 0.0f;
                    EDGE2(fR0, fT0, fSqrDist0);
                    fS0 = 1.0f - fT0;
                    TAKE();
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                } else {
                    EDGE2(fR, fT, fSqrDist);
                    fS = 1.0f - fT;
                    POINT(end);
                    fR0 = 1.0f;
                    TAKE();
                }
            }
        }
    } else {
        EDGE0(fR, fS, fSqrDist);
        fT = 0.0f;
        EDGE1(fR0, fT0, fSqrDist0);
        fS0 = 0.0f;
        TAKE();
        EDGE2(fR0, fT0, fSqrDist0);
        fS0 = 1.0f - fT0;
        TAKE();
        POINT(start);
        fR0 = 0.0f;
        TAKE();
        POINT(end);
        fR0 = 1.0f;
        TAKE();
    }
    if (!(fSqrDist >= 0.0f))
        fSqrDist = 0.0f;
    float radius = capsule.GetRadius();
    int code = CollisionClassify(fSqrDist - radius * radius);
    if (flag) {
        collision.RaiseResult(code);
        if (code == 2) {
            CVector3 point, onLine, offset;
            AddScaled(point, a, e0, fS);
            AddScaled(point, point, e1, fT);
            CollisionScale(offset, dir, fR);
            CollisionSum(onLine, start, offset);
            CollisionSub(diff, onLine, point);
            CollisionNormalize(diff);
            SClsnContact contact;
            float radius = capsule.GetRadius();
            contact.separation = sqrtf(fSqrDist) - radius;
            contact.position = point;
            contact.normal = diff;
            contact.feature = (int)tri;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)code;
}
