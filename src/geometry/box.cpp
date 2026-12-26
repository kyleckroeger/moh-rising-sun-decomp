// AI-assisted reconstruction from GR8E69 box.cpp.
#include "DwiContainers.h"
#define GAME_BOX_STAND_INS // See Box.h.
#include "Sphere.h"
#include "profile.h"
#include <map>
#include "CRC.h"
#include "Camera.h"
#include "Box.h"
#include "AnimatedVolume.h"
#include "CDBObject.h"
#include "CLine3.h"
#include "CMatrix.h"
#include "CSGVolume.h"
#include "Capsule.h"
#include "CollisionMath.h"
#include "CollisionVector.h"
#include "DrawContext.h"
#include "Fiber.h"
#include "Frustum.h"
#include "WorldVolume.h"
#include <math.h>

enum EAxis { AxisUnknown = 0 };

static bool BoxBoxTest(float extent, float projection, EAxis axis, float &depth, float &sign,
                       EAxis &bestAxis) {
    float d = (float)fabs(projection) - extent;
    if (CollisionClassify(d) == 2) {
        if (!(d >= depth)) {
            depth = d;
            sign = CollisionSign(projection);
            bestAxis = axis;
        }
        return true;
    }
    return false;
}

// Create allocates a default-constructed box.
IVolume *CVolBox::Create() const { return new CVolBox; }

// TransformedCopy transforms the axes and centre, and SetCorners
// measures half sizes along the axes; both normalize the axes.
extern "C" float sqrtf(float);

static inline void TransformDirection(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z;
    out = r;
}

static inline void TransformPosition(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
}

static inline void SetSub(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

void CVolBox::TransformedCopy(const IVolume &volume, const CMatrix &m) {
    const CVolBox &other = (const CVolBox &)volume;
    halfWidth = other.halfWidth;
    halfDepth = other.halfDepth;
    halfHeight = other.halfHeight;
    TransformDirection(axisX, m, other.axisX);
    TransformDirection(axisY, m, other.axisY);
    TransformDirection(axisZ, m, other.axisZ);
    TransformPosition(center, m, other.center);
    Normalize(axisX);
    Normalize(axisY);
    Normalize(axisZ);
}

static inline float DotOf(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

void CVolBox::SetCorners(const CVector3 &a, const CVector3 &b) {
    SetSum(center, b, a);
    center *= 0.5f;
    CVector3 diff;
    CVector3 size;
SetSub(diff, center, a);
    size.Set(DotOf(axisX, diff), DotOf(axisY, diff), DotOf(axisZ, diff));
    halfWidth = size.x;
    halfDepth = size.y;
    halfHeight = size.z;
    Normalize(axisX);
    Normalize(axisY);
    Normalize(axisZ);
}

// A box swaps the collision order and lets a generic volume run the
// test.
// Stand-ins: here .rodata holds two 1.0f that no surviving function uses, so the linker removed two functions, each
// probably copying a vector. What they did is unknown.
static CVector3 RemovedFunction1(const CVolBox &box) { return box.center; }
static CVector3 RemovedFunction2(const CVolBox &box) { return box.center; }

EClsnState CVolBox::TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

// A point in the box's frame, whose three axes and center lie in memory as the rows of a matrix.
static inline void BoxTransform(const CMatrix &m, CVector3 &out, const CVector3 &point) {
    CVector3 r;
    r.x = point.x * m.row[0].x + point.y * m.row[1].x + point.z * m.row[2].x + m.row[3].x;
    r.y = point.x * m.row[0].y + point.y * m.row[1].y + point.z * m.row[2].y + m.row[3].y;
    r.z = point.x * m.row[0].z + point.y * m.row[1].z + point.z * m.row[2].z + m.row[3].z;
    out = r;
}

// Frontline's CVector3::operator[], here a free function with an inferred name.
static inline float &Element(CVector3 &v, int i) { return (&v.x)[i]; }

#define FAIL()                                                                                               \
    {                                                                                                        \
        if (flag)                                                                                            \
            collision.RaiseResult(1);                                                                        \
        return (EClsnState)1;                                                                                \
    }

#define TEST(a, b, p, n)                                                                                     \
    ra = a;                                                                                                  \
    rb = b;                                                                                                  \
    if (!BoxBoxTest(ra + rb, p, (EAxis)n, depth, sign, axis))                                                \
        FAIL();

#define ETEST(a, b, p, n)                                                                                    \
    ra = a;                                                                                                  \
    rb = b;                                                                                                  \
    proj = p;                                                                                                \
    if (proj != 0.0f && !BoxBoxTest(ra + rb, proj, (EAxis)n, depth, sign, axis))                             \
        FAIL();

EClsnState CVolBox::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    // The three axes and the center, read as the rows of a matrix (Frontline does the same).
    const CMatrix &frame = *(const CMatrix *)&axisX;
    const CMatrix &otherFrame = *(const CMatrix *)&other.axisX;
    CVector3 d;
    CVector3 r;
    CollisionSub(d, CVector3(other.center), CVector3(center));
    float sign;
    EAxis axis = (EAxis)0;
    float depth = 3.4028235e38f;
    CVector3 a0(axisX);
    CVector3 a1(axisY);
    CVector3 a2(axisZ);
    CVector3 b0(other.axisX);
    CVector3 b1(other.axisY);
    CVector3 b2(other.axisZ);
    float proj;
    float ra;
    float rb;
    DotDotDot(r, a0, a1, a2, d);
    float tx = r.x;
    float ty = r.y;
    float tz = r.z;
    DotDotDot(r, b0, b1, b2, d);
    float ux = r.x;
    float uy = r.y;
    float uz = r.z;
    DotDotDot(r, b0, b1, b2, a0);
    float R00 = r.x;
    float R01 = r.y;
    float R02 = r.z;
    CollisionAbs(r, r);
    float A00 = r.x;
    float A01 = r.y;
    float A02 = r.z;
    DotDotDot(r, b0, b1, b2, a1);
    float R10 = r.x;
    float R11 = r.y;
    float R12 = r.z;
    CollisionAbs(r, r);
    float A10 = r.x;
    float A11 = r.y;
    float A12 = r.z;
    DotDotDot(r, b0, b1, b2, a2);
    float R20 = r.x;
    float R21 = r.y;
    float R22 = r.z;
    CollisionAbs(r, r);
    float A20 = r.x;
    float A21 = r.y;
    float A22 = r.z;

    TEST(halfWidth, other.halfWidth * A00 + other.halfDepth * A01 + other.halfHeight * A02, tx, 1);
    TEST(halfDepth, other.halfWidth * A10 + other.halfDepth * A11 + other.halfHeight * A12, ty, 2);
    TEST(halfHeight, other.halfWidth * A20 + other.halfDepth * A21 + other.halfHeight * A22, tz, 3);
    TEST(halfWidth * A00 + halfDepth * A10 + halfHeight * A20, other.halfWidth, ux, 4);
    TEST(halfWidth * A01 + halfDepth * A11 + halfHeight * A21, other.halfDepth, uy, 5);
    TEST(halfWidth * A02 + halfDepth * A12 + halfHeight * A22, other.halfHeight, uz, 6);

    ETEST(halfDepth * A20 + halfHeight * A10, other.halfDepth * A02 + other.halfHeight * A01,
          R10 * tz - R20 * ty, 7);
    ETEST(halfDepth * A21 + halfHeight * A11, other.halfWidth * A02 + other.halfHeight * A00,
          R11 * tz - R21 * ty, 8);
    ETEST(halfDepth * A22 + halfHeight * A12, other.halfWidth * A01 + other.halfDepth * A00,
          R12 * tz - R22 * ty, 9);
    ETEST(halfWidth * A20 + halfHeight * A00, other.halfDepth * A12 + other.halfHeight * A11,
          R20 * tx - R00 * tz, 10);
    ETEST(halfWidth * A21 + halfHeight * A01, other.halfWidth * A12 + other.halfHeight * A10,
          R21 * tx - R01 * tz, 11);
    ETEST(halfWidth * A22 + halfHeight * A02, other.halfWidth * A11 + other.halfDepth * A10,
          R22 * tx - R02 * tz, 12);
    ETEST(halfWidth * A10 + halfDepth * A00, other.halfDepth * A22 + other.halfHeight * A21,
          R00 * ty - R10 * tx, 13);
    ETEST(halfWidth * A11 + halfDepth * A01, other.halfWidth * A22 + other.halfHeight * A20,
          R01 * ty - R11 * tx, 14);
    ETEST(halfWidth * A12 + halfDepth * A02, other.halfWidth * A21 + other.halfDepth * A20,
          R02 * ty - R12 * tx, 15);

    int code = CollisionClassify(depth);
    if (flag) {
        collision.RaiseResult(code);
        if (code == 2) {
            CVector3 p;
            SClsnContact contact;
            contact.separation = depth;
            switch (axis) {
            case AxisUnknown:
                break;
            case 1: {
                CollisionScale(contact.normal, a0, sign);
                Element(p, 0) = (-sign * CollisionSign(R00)) * other.halfWidth;
                Element(p, 1) = (-sign * CollisionSign(R01)) * other.halfDepth;
                Element(p, 2) = (-sign * CollisionSign(R02)) * other.halfHeight;
                BoxTransform(otherFrame, contact.position, p);
                break;
            }
            case 2: {
                CollisionScale(contact.normal, a1, sign);
                Element(p, 0) = (-sign * CollisionSign(R10)) * other.halfWidth;
                Element(p, 1) = (-sign * CollisionSign(R11)) * other.halfDepth;
                Element(p, 2) = (-sign * CollisionSign(R12)) * other.halfHeight;
                BoxTransform(otherFrame, contact.position, p);
                break;
            }
            case 3: {
                CollisionScale(contact.normal, a2, sign);
                Element(p, 0) = (-sign * CollisionSign(R20)) * other.halfWidth;
                Element(p, 1) = (-sign * CollisionSign(R21)) * other.halfDepth;
                Element(p, 2) = (-sign * CollisionSign(R22)) * other.halfHeight;
                BoxTransform(otherFrame, contact.position, p);
                break;
            }
            case 4: {
                CollisionScale(contact.normal, b0, sign);
                Element(p, 0) = (sign * CollisionSign(R00)) * halfWidth;
                Element(p, 1) = (sign * CollisionSign(R10)) * halfDepth;
                Element(p, 2) = (sign * CollisionSign(R20)) * halfHeight;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 5: {
                CollisionScale(contact.normal, b1, sign);
                Element(p, 0) = (sign * CollisionSign(R01)) * halfWidth;
                Element(p, 1) = (sign * CollisionSign(R11)) * halfDepth;
                Element(p, 2) = (sign * CollisionSign(R21)) * halfHeight;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 6: {
                CollisionScale(contact.normal, b2, sign);
                Element(p, 0) = (sign * CollisionSign(R02)) * halfWidth;
                Element(p, 1) = (sign * CollisionSign(R12)) * halfDepth;
                Element(p, 2) = (sign * CollisionSign(R22)) * halfHeight;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 7: {
                CrossProduct(contact.normal, a0, b0);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 1) = (-sign * CollisionSign(R20)) * halfDepth;
                Element(p, 2) = (sign * CollisionSign(R10)) * halfHeight;
                float qy = (-sign * CollisionSign(R02)) * other.halfDepth;
                float qz = (sign * CollisionSign(R01)) * other.halfHeight;
                float den = 1.0f - R00 * R00;
                if (!((float)fabs(den) <= 1e-5f))
                    p.x = (tx + R00 * (R10 * p.y + R20 * p.z - ux) + R01 * qy + R02 * qz) / den;
                else
                    p.x = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 8: {
                CrossProduct(contact.normal, a0, b1);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 1) = (-sign * CollisionSign(R21)) * halfDepth;
                Element(p, 2) = (sign * CollisionSign(R11)) * halfHeight;
                float qx = (sign * CollisionSign(R02)) * other.halfWidth;
                float qz = (-sign * CollisionSign(R00)) * other.halfHeight;
                float den = 1.0f - R01 * R01;
                if (!((float)fabs(den) <= 1e-5f))
                    p.x = (tx + R01 * (R11 * p.y + R21 * p.z - uy) + R00 * qx + R02 * qz) / den;
                else
                    p.x = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 9: {
                CrossProduct(contact.normal, a0, b2);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 1) = (-sign * CollisionSign(R22)) * halfDepth;
                Element(p, 2) = (sign * CollisionSign(R12)) * halfHeight;
                float qx = (-sign * CollisionSign(R01)) * other.halfWidth;
                float qy = (sign * CollisionSign(R00)) * other.halfDepth;
                float den = 1.0f - R02 * R02;
                if (!((float)fabs(den) <= 1e-5f))
                    p.x = (tx + R02 * (R12 * p.y + R22 * p.z - uz) + R00 * qx + R01 * qy) / den;
                else
                    p.x = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 10: {
                CrossProduct(contact.normal, a1, b0);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 0) = (sign * CollisionSign(R20)) * halfWidth;
                Element(p, 2) = (-sign * CollisionSign(R00)) * halfHeight;
                float qy = (-sign * CollisionSign(R12)) * other.halfDepth;
                float qz = (sign * CollisionSign(R11)) * other.halfHeight;
                float den = 1.0f - R10 * R10;
                if (!((float)fabs(den) <= 1e-5f))
                    p.y = (ty + R10 * (R00 * p.x + R20 * p.z - ux) + R11 * qy + R12 * qz) / den;
                else
                    p.y = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 11: {
                CrossProduct(contact.normal, a1, b1);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 0) = (sign * CollisionSign(R21)) * halfWidth;
                Element(p, 2) = (-sign * CollisionSign(R01)) * halfHeight;
                float qx = (sign * CollisionSign(R12)) * other.halfWidth;
                float qz = (-sign * CollisionSign(R10)) * other.halfHeight;
                float den = 1.0f - R11 * R11;
                if (!((float)fabs(den) <= 1e-5f))
                    p.y = (ty + R11 * (R01 * p.x + R21 * p.z - uy) + R10 * qx + R12 * qz) / den;
                else
                    p.y = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 12: {
                CrossProduct(contact.normal, a1, b2);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 0) = (sign * CollisionSign(R22)) * halfWidth;
                Element(p, 2) = (-sign * CollisionSign(R02)) * halfHeight;
                float qx = (-sign * CollisionSign(R11)) * other.halfWidth;
                float qy = (sign * CollisionSign(R10)) * other.halfDepth;
                float den = 1.0f - R12 * R12;
                if (!((float)fabs(den) <= 1e-5f))
                    p.y = (ty + R12 * (R02 * p.x + R22 * p.z - uz) + R10 * qx + R11 * qy) / den;
                else
                    p.y = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 13: {
                CrossProduct(contact.normal, a2, b0);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 0) = (-sign * CollisionSign(R10)) * halfWidth;
                Element(p, 1) = (sign * CollisionSign(R00)) * halfDepth;
                float qy = (-sign * CollisionSign(R22)) * other.halfDepth;
                float qz = (sign * CollisionSign(R21)) * other.halfHeight;
                float den = 1.0f - R10 * R10;
                if (!((float)fabs(den) <= 1e-5f))
                    p.z = (tz + R20 * (R00 * p.x + R10 * p.y - ux) + R21 * qy + R22 * qz) / den;
                else
                    p.z = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 14: {
                CrossProduct(contact.normal, a2, b1);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 0) = (-sign * CollisionSign(R11)) * halfWidth;
                Element(p, 1) = (sign * CollisionSign(R01)) * halfDepth;
                float qx = (sign * CollisionSign(R22)) * other.halfWidth;
                float qz = (-sign * CollisionSign(R20)) * other.halfHeight;
                float den = 1.0f - R21 * R21;
                if (!((float)fabs(den) <= 1e-5f))
                    p.z = (tz + R21 * (R01 * p.x + R11 * p.y - uy) + R20 * qx + R22 * qz) / den;
                else
                    p.z = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            case 15: {
                CrossProduct(contact.normal, a2, b2);
                CollisionNormalize(contact.normal);
                contact.normal *= sign;
                Element(p, 0) = (-sign * CollisionSign(R12)) * halfWidth;
                Element(p, 1) = (sign * CollisionSign(R02)) * halfDepth;
                float qx = (-sign * CollisionSign(R21)) * other.halfWidth;
                float qy = (sign * CollisionSign(R20)) * other.halfDepth;
                float den = 1.0f - R22 * R22;
                if (!((float)fabs(den) <= 1e-5f))
                    p.z = (tz + R22 * (R02 * p.x + R12 * p.y - uz) + R20 * qx + R21 * qy) / den;
                else
                    p.z = 0.0f;
                BoxTransform(frame, contact.position, p);
                break;
            }
            }
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)code;
}

EClsnState CVolBox::TestCollision(const CVolSphere &sphere, CCollision &collision, bool flag) const {
    CVector3 diff;
    CollisionSub(diff, sphere.GetCenter(), center);
    CVector3 local;
    DotDotDot(local, axisX, axisY, axisZ, diff);
    CVector3 abs;
    CollisionAbs(abs, local);
    CVector3 normal, closest;
    bool outside = false;
    float maxDist = -3.402823466e38f;
    float distSq = 0.0f;
    float d;
    if (flag) {
        normal.Zero();
        closest = local;
        d = abs.x - halfWidth;
        if (!(d <= 0.0f)) {
            distSq = d * d;
            outside = true;
            float s = CollisionSign(local.x);
            CollisionAdd(normal, CVector3(s * d, 0.0f, 0.0f));
            closest.x = s * halfWidth;
        } else
            maxDist = d;
        d = abs.y - halfDepth;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
            float s = CollisionSign(local.y);
            CollisionAdd(normal, CVector3(0.0f, s * d, 0.0f));
            closest.y = s * halfDepth;
        } else if (!(d <= maxDist))
            maxDist = d;
        d = abs.z - halfHeight;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
            float s = CollisionSign(local.z);
            CollisionAdd(normal, CVector3(0.0f, 0.0f, s * d));
            closest.z = s * halfHeight;
        } else if (!(d <= maxDist))
            maxDist = d;
    } else {
        d = abs.x - halfWidth;
        if (!(d <= 0.0f)) {
            distSq = d * d;
            outside = true;
        } else
            maxDist = d;
        d = abs.y - halfDepth;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
        } else if (!(d <= maxDist))
            maxDist = d;
        d = abs.z - halfHeight;
        if (!(d <= 0.0f)) {
            distSq += d * d;
            outside = true;
        } else if (!(d <= maxDist))
            maxDist = d;
    }
    float separation;
    if (outside)
        separation = sqrtf(distSq) - sphere.GetRadius();
    else
        separation = maxDist - sphere.GetRadius();
    int result = CollisionClassify(separation);
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            SClsnContact contact;
            contact.separation = separation;
            CVector3 rowX(RowX(axisX, axisY, axisZ));
            CVector3 rowY(RowY(axisX, axisY, axisZ));
            CVector3 rowZ(RowZ(axisX, axisY, axisZ));
            DotDotDot(contact.normal, rowX, rowY, rowZ, normal);
            CollisionNormalize(contact.normal);
            DotDotDot(contact.position, rowX, rowY, rowZ, closest);
            CollisionAdd(contact.position, center);
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

static bool boxcapsule_testaxis(float offset, float delta, float extent, float radius) {
    if (!((float)fabs(delta) <= 0.00001f)) {
        if (!(delta <= 0.0f)) {
            if (!(offset <= 0.0f)) return offset - radius > extent;
            return offset + delta + radius < -extent;
        }
        if (!(offset <= 0.0f)) return offset + delta - radius > extent;
        return offset + radius < -extent;
    }
    return (float)fabs(offset) - radius > extent;
}

// Local helper's name/signature are preserved in box.cpp's symbols.
extern bool boxcapsule_testaxis(float, float, float, float);

extern float BoxSegmentSqrDistance(const CLine3 &, const CVolBox &, float *, float *, float *, float *);

// Frontline's CLine3 accessors return copies.
static inline CVector3 Copy(const CVector3 &v) { return v; }

// r = a + v * k.
static inline void AddScaled(CVector3 &r, const CVector3 &a, const CVector3 &v, float k) {
    r.x = a.x + v.x * k;
    r.y = a.y + v.y * k;
    r.z = a.z + v.z * k;
}

EClsnState CVolBox::TestCollision(const CVolCapsule &capsule, CCollision &collision, bool flag) const {
    float radius = capsule.GetRadius();
    const CLine3 &line = capsule.line;
    CVector3 start = Copy(line.start);
    CVector3 dir = Copy(line.direction);
    CVector3 diff, projected, delta;
    CollisionSub(diff, start, center);
    float z, t, x, y;
    float squared, distance;
    int result;
    if (boxcapsule_testaxis(VisibilityDot(diff, axisX), VisibilityDot(dir, axisX), halfWidth, radius)) {
        if (flag)
            collision.RaiseResult(1);
        result = 1;
    } else if (boxcapsule_testaxis(VisibilityDot(diff, axisY), VisibilityDot(dir, axisY), halfDepth, radius)) {
        if (flag)
            collision.RaiseResult(1);
        result = 1;
    } else if (boxcapsule_testaxis(VisibilityDot(diff, axisZ), VisibilityDot(dir, axisZ), halfHeight, radius)) {
        if (flag)
            collision.RaiseResult(1);
        result = 1;
    } else {
        line.GetProjection(center, projected, z);
        CollisionSub(delta, projected, center);
        squared = VisibilityDot(delta, delta);
        if (!(squared <= radius * radius)) {
            distance = sqrtf(squared);
            delta *= 1.0f / distance;
            CVector3 a, b, c;
            CollisionScale(a, axisX, halfWidth);
            CollisionScale(b, axisY, halfDepth);
            CollisionScale(c, axisZ, halfHeight);
            CVector3 p;
            DotDotDot(p, a, b, c, delta);
            p.Set((float)fabs(p.x), (float)fabs(p.y), (float)fabs(p.z));
            if (!(distance - (p.x + p.y + p.z) <= radius)) {
                if (flag)
                    collision.RaiseResult(1);
                result = 1;
                goto done;
            }
        }
        squared = BoxSegmentSqrDistance(line, *this, &t, &x, &y, &z);
        result = 2;
        distance = sqrtf(squared) - capsule.GetRadius();
        if (!(distance < 0.0f))
            result = 1;
        if (flag) {
            collision.RaiseResult(result);
            if (result == 2) {
                CVector3 position, normal, onLine, onBox, scaled;
                CollisionScale(scaled, Copy(line.direction), t);
                CollisionSum(onLine, Copy(line.start), scaled);
                CollisionScale(scaled, axisX, x);
                CollisionSum(onBox, center, scaled);
                AddScaled(onBox, onBox, axisY, y);
                CollisionScale(scaled, axisZ, z);
                CollisionAdd(onBox, scaled);
                CollisionSub(normal, onLine, onBox);
                CollisionNormalize(normal);
                CollisionScale(scaled, normal, -capsule.GetRadius());
                CollisionSum(position, onLine, scaled);
                SClsnContact contact;
                contact.separation = distance;
                contact.position = position;
                contact.normal = normal;
                contact.feature = 0;
                collision.AddContact(contact);
            }
        }
    }
done:
    return (EClsnState)result;
}

// A box's double-dispatch tests. A point is tested as a sphere of
// radius 0.005 and a fiber as its line.
EClsnState CVolBox::TestCollision(const CCDBObject &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolBox::TestCollision(const CWorldVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolBox::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CVolBox::TestCollision(const CVector3 &point, CCollision &collision, bool flag) const {
    CVolSphere sphere(0.005f, point);
    return TestCollision(sphere, collision, flag);
}

EClsnState CVolBox::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

EClsnState CVolBox::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

// The line test clips the line against the three axis slabs.
static inline CVector3 StartCopy(const CLine3 &line) { return CVector3(line.start); }

static inline CVector3 DirectionCopy(const CLine3 &line) { return CVector3(line.direction); }

static inline void SetNegated(CVector3 &r, const CVector3 &a) {
    r.x = -a.x;
    r.y = -a.y;
    r.z = -a.z;
}

static inline void SetScaled(CVector3 &r, const CVector3 &a, float s) {
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
}

static inline bool Clip(const CVector3 &axis, const CVector3 &offset, const CVector3 &dir, float half, float &tNear, float &tFar,
                        CVector3 &nearNormal, CVector3 &farNormal) {
    float d = DotOf(dir, axis);
    float e = DotOf(offset, axis);
    if (!((float)fabs(d) <= 1e-6f)) {
        float inv = 1.0f / d;
        float t2 = (-half - e) * inv;
        float t1 = (half - e) * inv;
        if (!(t2 >= t1)) {
            if (!(t2 <= tNear)) {
                tNear = t2;
                SetNegated(nearNormal, axis);
            }
            if (!(t1 >= tFar)) {
                tFar = t1;
                farNormal = axis;
            }
        } else {
            if (!(t1 <= tNear)) {
                tNear = t1;
                nearNormal = axis;
            }
            if (!(t2 >= tFar)) {
                tFar = t2;
                SetNegated(farNormal, axis);
            }
        }
    } else if (!((float)fabs(e) <= half)) {
        return false;
    }
    bool inside = false;
    if (!(tNear > tFar))
        inside = tFar >= 0.0f;
    return inside;
}

EClsnState CVolBox::TestCollision(const CLine3 &line, CCollision &collision, bool flag) const {
    CVector3 nearNormal;
    CVector3 farNormal;
    CVector3 offset;
    CVector3 dir;
    float tFar;
    float tNear = -3.4028235e+38f;
    tFar = 3.4028235e+38f;
    SetSub(offset, StartCopy(line), center);
    dir = DirectionCopy(line);

    if (!Clip(axisX, offset, dir, halfWidth, tNear, tFar, nearNormal, farNormal) ||
        !Clip(axisY, offset, dir, halfDepth, tNear, tFar, nearNormal, farNormal) ||
        !Clip(axisZ, offset, dir, halfHeight, tNear, tFar, nearNormal, farNormal)) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    CVector3 normal;
    if (tNear > 1.0f || !(tFar >= 0.0f)) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }
    float t;
    if (!(tNear < 0.0f)) {
        normal = nearNormal;
        t = tNear;
    } else {
        normal = farNormal;
        t = 0.0f;
    }
    collision.depth = t;
    float distSq;
    int result;
    if (collision.lineTest) {
        distSq = 0.0f;
        result = 2;
    } else {
        CVector3 rest;
        SetScaled(rest, dir, 1.0f - t);
        distSq = rest.LengthSquared();
        result = 2;
    }
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            CVector3 point;
            AddScaled(point, StartCopy(line), dir, t);
            SClsnContact contact;
            contact.separation = sqrtf(distSq);
            contact.position = point;
            contact.normal = normal;
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// The signed distance of a point from the plane; out receives its projection.
static inline float Project(const CPlane &plane, const CVector3 &point, CVector3 &out) {
    float distance = VisibilityDot(plane.normal, point) - plane.distance;
    CollisionScale(out, plane.normal, -distance);
    CollisionAdd(out, point);
    return distance;
}

EClsnState CVolBox::TestCollision(const CPlane &plane, CCollision &collision, bool flag) const {
    CVector3 a, b, c;
    CollisionScale(a, axisX, halfWidth);
    CollisionScale(b, axisY, halfDepth);
    CollisionScale(c, axisZ, halfHeight);
    SClsnContact contact;
    contact.normal.Set(-plane.normal.x, -plane.normal.y, -plane.normal.z);
    CVector3 point;
    CVector3 corner;
    corner = center;
    corner -= a;
    corner -= b;
    corner -= c;
    contact.separation = Project(plane, corner, point);
    contact.position = point;
    float distance;
#define STEP(v, op)                                                                                          \
    corner op v;                                                                                             \
    corner op v;                                                                                             \
    distance = Project(plane, corner, point);                                                                \
    if (!(distance >= contact.separation)) {                                                                 \
        contact.separation = distance;                                                                       \
        contact.position = point;                                                                            \
    }
    STEP(a, +=)
    STEP(b, +=)
    STEP(a, -=)
    STEP(c, +=)
    STEP(b, -=)
    STEP(a, +=)
    STEP(b, +=)
    int result = CollisionClassify(contact.separation);
    if (flag) {
        collision.RaiseResult(result);
        if (result == 2) {
            contact.feature = 0;
            collision.AddContact(contact);
        }
    }
    return (EClsnState)result;
}

// Box-triangle tests are not implemented and return zero.
EClsnState CVolBox::TestCollision(const CTriangle &, CCollision &, bool) const { return (EClsnState)0; }

int CVolBox::TestVisibility(CDrawContext &context) const {
    const CPlane *plane = context.sceneCamera->frustum.planes;
    context.clipFlags = 0;
    for (int i = 0; i < 6; ++i, ++plane) {
        float d = VisibilityDot(plane->normal, center) - plane->distance;
        d -= (float)fabs(halfWidth * VisibilityDot(axisX, plane->normal));
        d -= (float)fabs(halfDepth * VisibilityDot(axisY, plane->normal));
        d -= (float)fabs(halfHeight * VisibilityDot(axisZ, plane->normal));
        if (!(d <= 0.0f))
            return 0;
    }
    return 1;
}

static inline void Scale(CVector3 &o, const CVector3 &a, float f) {
    o.x = a.x * f;
    o.y = a.y * f;
    o.z = a.z * f;
}

static inline void Absolute(CVector3 &v) {
    v.x = fabsf(v.x);
    v.y = fabsf(v.y);
    v.z = fabsf(v.z);
}

static inline float Max(float a, float b) {
    if (!(b >= a)) {
        b = a;
    }
    return b;
}

static inline float Min(float a, float b) {
    if (!(b <= a)) {
        b = a;
    }
    return b;
}

void CVolBox::GetExtents(CVector3 &low, CVector3 &high) const {
    CVector3 x, y, z;
    Scale(x, axisX, halfWidth);
    Absolute(x);
    Scale(y, axisY, halfDepth);
    Absolute(y);
    Scale(z, axisZ, halfHeight);
    Absolute(z);
    CVector3 a(center), b(center);
    a -= x;
    a -= y;
    a -= z;
    b += x;
    b += y;
    b += z;
    low.x = Min(a.x, b.x);
    low.y = Min(a.y, b.y);
    low.z = Min(a.z, b.z);
    high.x = Max(a.x, b.x);
    high.y = Max(a.y, b.y);
    high.z = Max(a.z, b.z);
}

// Squared distances from a point, a line and a segment to a box, with
// the line's local case functions.
// Component access by index. The const form's integer sum reproduces the operand order of the
// original's indexed loads (base register second); it reads the same element. Names follow the
// standard point/line-box distance formulation and are descriptive.
static inline float &At(CVector3 &v, int i) { return (&v.x)[i]; }

static inline const float &At(const CVector3 &v, int i) { return *(const float *)(i * 4 + (unsigned int)&v); }

static inline void BoxExtent(const CVolBox &box, int i, float &extent) {
    switch (i) {
    case 0:
        extent = box.halfWidth;
        break;
    case 1:
        extent = box.halfDepth;
        break;
    case 2:
        extent = box.halfHeight;
        break;
    }
}

static inline CVector3 EndCopy(const CLine3 &line) { return CVector3(line.end); }

static inline void TransformPoint(CVector3 &out, const CMatrix &m, CVector3 p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void TransformPointRef(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void TransformVector(CVector3 &out, const CMatrix &m, CVector3 p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z;
    out = r;
}

static void Case0(int, int, int, CVector3 &, const CVector3 &, const CVolBox &, float *, float &);

static void Case00(int, int, int, CVector3 &, const CVector3 &, const CVolBox &, float *, float &);

static void Face(int, int, int, CVector3 &, const CVector3 &, const CVolBox &, const CVector3 &, float *, float &);

static void CaseNoZeros(CVector3 &, const CVector3 &, const CVolBox &, float *, float &);

static void Case000(CVector3 &, const CVolBox &, float &);

float BoxPointSqrDistance(const CVector3 &rkPoint, const CVolBox &rkBox, float *pfBParam0, float *pfBParam1, float *pfBParam2) {
    CMatrix kMat;
    CMatrix *pMat = &kMat;
    kMat.Ident();
    kMat.SetRight(CVector3(rkBox.axisX));
    kMat.SetFront(CVector3(rkBox.axisY));
    kMat.SetUp(CVector3(rkBox.axisZ));
    kMat.SetPos(CVector3(rkBox.center));
    CMatrix::s_TempMat = kMat;
    kMat.FastInverse(CMatrix::s_TempMat);
    CVector3 kClosest;
    TransformPointRef(kClosest, *pMat, rkPoint);
    float fSqrDistance = 0.0f;
    float fDelta;
    float fE0 = rkBox.halfWidth;
    if (!(kClosest.x >= -fE0)) {
        fDelta = kClosest.x + fE0;
        fSqrDistance = fDelta * fDelta;
        kClosest.x = -fE0;
    } else if (!(kClosest.x <= fE0)) {
        fDelta = kClosest.x - fE0;
        fSqrDistance = fDelta * fDelta;
        kClosest.x = fE0;
    }
    float fE1 = rkBox.halfDepth;
    if (!(kClosest.y >= -fE1)) {
        fDelta = kClosest.y + fE1;
        fSqrDistance += fDelta * fDelta;
        kClosest.y = -fE1;
    } else if (!(kClosest.y <= fE1)) {
        fDelta = kClosest.y - fE1;
        fSqrDistance += fDelta * fDelta;
        kClosest.y = fE1;
    }
    float fE2 = rkBox.halfHeight;
    if (!(kClosest.z >= -fE2)) {
        fDelta = kClosest.z + fE2;
        fSqrDistance += fDelta * fDelta;
        kClosest.z = -fE2;
    } else if (!(kClosest.z <= fE2)) {
        fDelta = kClosest.z - fE2;
        fSqrDistance += fDelta * fDelta;
        kClosest.z = fE2;
    }
    if (pfBParam0) {
        *pfBParam0 = kClosest.x;
        *pfBParam1 = kClosest.y;
        *pfBParam2 = kClosest.z;
    }
    return fSqrDistance;
}

static void Face(int i0, int i1, int i2, CVector3& rkPnt, const CVector3& rkDir, const CVolBox& rkBox, const CVector3& rkPmE, float* pfLParam, float& rfSqrDistance) {
    CVector3 kPpE;
float fE1 = 0.0f, fE0 = 0.0f, fE2 = 0.0f;
    BoxExtent(rkBox, i0, fE0);
    BoxExtent(rkBox, i1, fE1);
    BoxExtent(rkBox, i2, fE2);
    float fLSqr, fInv, fTmp, fParam, fT, fDelta;

    At(kPpE, i1) = At(rkPnt, i1) + fE1;
    At(kPpE, i2) = At(rkPnt, i2) + fE2;
    if (!(At(rkDir, i0) * At(kPpE, i1) < At(rkDir, i1) * At(rkPmE, i0))) {
        if (!(At(rkDir, i0) * At(kPpE, i2) < At(rkDir, i2) * At(rkPmE, i0))) {
            if (pfLParam) {
                At(rkPnt, i0) = fE0;
                fInv = 1.0f / At(rkDir, i0);
                At(rkPnt, i1) -= At(rkDir, i1) * At(rkPmE, i0) * fInv;
                At(rkPnt, i2) -= At(rkDir, i2) * At(rkPmE, i0) * fInv;
                *pfLParam = -At(rkPmE, i0) * fInv;
            }
        } else {
            fLSqr = At(rkDir, i0) * At(rkDir, i0) + At(rkDir, i2) * At(rkDir, i2);
            fTmp = fLSqr * At(kPpE, i1) - At(rkDir, i1) * (At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i2) * At(kPpE, i2));
            if (!(fTmp > 2.0f * fLSqr * fE1)) {
                fT = fTmp / fLSqr;
                fLSqr += At(rkDir, i1) * At(rkDir, i1);
                fTmp = At(kPpE, i1) - fT;
                fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * fTmp + At(rkDir, i2) * At(kPpE, i2);
                fParam = -fDelta / fLSqr;
                rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + fTmp * fTmp + At(kPpE, i2) * At(kPpE, i2) + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    At(rkPnt, i0) = fE0;
                    At(rkPnt, i1) = fT - fE1;
                    At(rkPnt, i2) = -fE2;
                }
            } else {
                fLSqr += At(rkDir, i1) * At(rkDir, i1);
                fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(rkPmE, i1) + At(rkDir, i2) * At(kPpE, i2);
                fParam = -fDelta / fLSqr;
                rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + At(rkPmE, i1) * At(rkPmE, i1) + At(kPpE, i2) * At(kPpE, i2) + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    At(rkPnt, i0) = fE0;
                    At(rkPnt, i1) = fE1;
                    At(rkPnt, i2) = -fE2;
                }
            }
        }
    } else {
        if (!(At(rkDir, i0) * At(kPpE, i2) < At(rkDir, i2) * At(rkPmE, i0))) {
            fLSqr = At(rkDir, i0) * At(rkDir, i0) + At(rkDir, i1) * At(rkDir, i1);
            fTmp = fLSqr * At(kPpE, i2) - At(rkDir, i2) * (At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(kPpE, i1));
            if (!(fTmp > 2.0f * fLSqr * fE2)) {
                fT = fTmp / fLSqr;
                fLSqr += At(rkDir, i2) * At(rkDir, i2);
                fTmp = At(kPpE, i2) - fT;
                fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(kPpE, i1) + At(rkDir, i2) * fTmp;
                fParam = -fDelta / fLSqr;
                rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + At(kPpE, i1) * At(kPpE, i1) + fTmp * fTmp + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    At(rkPnt, i0) = fE0;
                    At(rkPnt, i1) = -fE1;
                    At(rkPnt, i2) = fT - fE2;
                }
            } else {
                fLSqr += At(rkDir, i2) * At(rkDir, i2);
                fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(kPpE, i1) + At(rkDir, i2) * At(rkPmE, i2);
                fParam = -fDelta / fLSqr;
                rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + At(kPpE, i1) * At(kPpE, i1) + At(rkPmE, i2) * At(rkPmE, i2) + fDelta * fParam;
                if (pfLParam) {
                    *pfLParam = fParam;
                    At(rkPnt, i0) = fE0;
                    At(rkPnt, i1) = -fE1;
                    At(rkPnt, i2) = fE2;
                }
            }
        } else {
            fLSqr = At(rkDir, i0) * At(rkDir, i0) + At(rkDir, i2) * At(rkDir, i2);
            fTmp = fLSqr * At(kPpE, i1) - At(rkDir, i1) * (At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i2) * At(kPpE, i2));
            if (!(fTmp < 0.0f)) {
                if (!(fTmp > 2.0f * fLSqr * fE1)) {
                    fT = fTmp / fLSqr;
                    fLSqr += At(rkDir, i1) * At(rkDir, i1);
                    fTmp = At(kPpE, i1) - fT;
                    fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * fTmp + At(rkDir, i2) * At(kPpE, i2);
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + fTmp * fTmp + At(kPpE, i2) * At(kPpE, i2) + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        At(rkPnt, i0) = fE0;
                        At(rkPnt, i1) = fT - fE1;
                        At(rkPnt, i2) = -fE2;
                    }
                } else {
                    fLSqr += At(rkDir, i1) * At(rkDir, i1);
                    fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(rkPmE, i1) + At(rkDir, i2) * At(kPpE, i2);
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + At(rkPmE, i1) * At(rkPmE, i1) + At(kPpE, i2) * At(kPpE, i2) + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        At(rkPnt, i0) = fE0;
                        At(rkPnt, i1) = fE1;
                        At(rkPnt, i2) = -fE2;
                    }
                }
                return;
            }

            fLSqr = At(rkDir, i0) * At(rkDir, i0) + At(rkDir, i1) * At(rkDir, i1);
            fTmp = fLSqr * At(kPpE, i2) - At(rkDir, i2) * (At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(kPpE, i1));
            if (!(fTmp < 0.0f)) {
                if (!(fTmp > 2.0f * fLSqr * fE2)) {
                    fT = fTmp / fLSqr;
                    fLSqr += At(rkDir, i2) * At(rkDir, i2);
                    fTmp = At(kPpE, i2) - fT;
                    fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(kPpE, i1) + At(rkDir, i2) * fTmp;
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + At(kPpE, i1) * At(kPpE, i1) + fTmp * fTmp + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        At(rkPnt, i0) = fE0;
                        At(rkPnt, i1) = -fE1;
                        At(rkPnt, i2) = fT - fE2;
                    }
                } else {
                    fLSqr += At(rkDir, i2) * At(rkDir, i2);
                    fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(kPpE, i1) + At(rkDir, i2) * At(rkPmE, i2);
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + At(kPpE, i1) * At(kPpE, i1) + At(rkPmE, i2) * At(rkPmE, i2) + fDelta * fParam;
                    if (pfLParam) {
                        *pfLParam = fParam;
                        At(rkPnt, i0) = fE0;
                        At(rkPnt, i1) = -fE1;
                        At(rkPnt, i2) = fE2;
                    }
                }
                return;
            }

            fLSqr += At(rkDir, i2) * At(rkDir, i2);
            fDelta = At(rkDir, i0) * At(rkPmE, i0) + At(rkDir, i1) * At(kPpE, i1) + At(rkDir, i2) * At(kPpE, i2);
            fParam = -fDelta / fLSqr;
            rfSqrDistance += At(rkPmE, i0) * At(rkPmE, i0) + At(kPpE, i1) * At(kPpE, i1) + At(kPpE, i2) * At(kPpE, i2) + fDelta * fParam;
            if (pfLParam) {
                *pfLParam = fParam;
                At(rkPnt, i0) = fE0;
                At(rkPnt, i1) = -fE1;
                At(rkPnt, i2) = -fE2;
            }
        }
    }
}

static void CaseNoZeros(CVector3 &rkPnt, const CVector3 &rkDir, const CVolBox &rkBox, float *pfLParam, float &rfSqrDistance) {
    CVector3 kExtent(rkBox.halfWidth, rkBox.halfDepth, rkBox.halfHeight);
    CVector3 kPmE;
    SetSub(kPmE, rkPnt, kExtent);
    // Plain reference: reproduces the code shape.
    const CVector3 &kRef = kPmE;

    float fProdDxPy = rkDir.x * kPmE.y;
    float fProdDyPx = rkDir.y * kPmE.x;
    if (!(fProdDyPx < fProdDxPy)) {
        float fProdDzPx = rkDir.z * kPmE.x;
        float fProdDxPz = rkDir.x * kPmE.z;
        if (!(fProdDzPx < fProdDxPz))
            Face(0, 1, 2, rkPnt, rkDir, rkBox, kRef, pfLParam, rfSqrDistance);
        else
            Face(2, 0, 1, rkPnt, rkDir, rkBox, kRef, pfLParam, rfSqrDistance);
    } else {
        float fProdDzPy = rkDir.z * kPmE.y;
        float fProdDyPz = rkDir.y * kPmE.z;
        if (!(fProdDzPy < fProdDyPz))
            Face(1, 2, 0, rkPnt, rkDir, rkBox, kRef, pfLParam, rfSqrDistance);
        else
            Face(2, 0, 1, rkPnt, rkDir, rkBox, kRef, pfLParam, rfSqrDistance);
    }
}

static void Case0(int i0, int i1, int i2, CVector3& rkPnt, const CVector3& rkDir, const CVolBox& rkBox, float* pfLParam, float& rfSqrDistance) {
    float fE0 = 0.0f;
    float fE1 = fE0;
    float fE2 = fE0;
    BoxExtent(rkBox, i0, fE0);
    BoxExtent(rkBox, i1, fE1);
    BoxExtent(rkBox, i2, fE2);
    float fPmE0 = At(rkPnt, i0) - fE0;
    float fPmE1 = At(rkPnt, i1) - fE1;
    float fProd0 = At(rkDir, i1) * fPmE0;
    float fProd1 = At(rkDir, i0) * fPmE1;
    float fDelta, fInvLSqr, fInv;

    if (!(fProd0 < fProd1)) {
        At(rkPnt, i0) = fE0;

        float fPpE1 = At(rkPnt, i1) + fE1;
        fDelta = fProd0 - At(rkDir, i0) * fPpE1;
        if (!(fDelta < 0.0f)) {
            fInvLSqr = 1.0f / (At(rkDir, i0) * At(rkDir, i0) + At(rkDir, i1) * At(rkDir, i1));
            rfSqrDistance += fDelta * fDelta * fInvLSqr;
            if (pfLParam) {
                At(rkPnt, i1) = -fE1;
                *pfLParam = -(At(rkDir, i0) * fPmE0 + At(rkDir, i1) * fPpE1) * fInvLSqr;
            }
        } else {
            if (pfLParam) {
                fInv = 1.0f / At(rkDir, i0);
                At(rkPnt, i1) -= fProd0 * fInv;
                *pfLParam = -fPmE0 * fInv;
            }
        }
    } else {
        At(rkPnt, i1) = fE1;

        float fPpE0 = At(rkPnt, i0) + fE0;
        fDelta = fProd1 - At(rkDir, i1) * fPpE0;
        if (!(fDelta < 0.0f)) {
            fInvLSqr = 1.0f / (At(rkDir, i0) * At(rkDir, i0) + At(rkDir, i1) * At(rkDir, i1));
            rfSqrDistance += fDelta * fDelta * fInvLSqr;
            if (pfLParam) {
                At(rkPnt, i0) = -fE0;
                *pfLParam = -(At(rkDir, i0) * fPpE0 + At(rkDir, i1) * fPmE1) * fInvLSqr;
            }
        } else {
            if (pfLParam) {
                fInv = 1.0f / At(rkDir, i1);
                At(rkPnt, i0) -= fProd1 * fInv;
                *pfLParam = -fPmE1 * fInv;
            }
        }
    }

    if (!(At(rkPnt, i2) >= -fE2)) {
        fDelta = At(rkPnt, i2) + fE2;
        rfSqrDistance += fDelta * fDelta;
        At(rkPnt, i2) = -fE2;
    } else if (!(At(rkPnt, i2) <= fE2)) {
        fDelta = At(rkPnt, i2) - fE2;
        rfSqrDistance += fDelta * fDelta;
        At(rkPnt, i2) = fE2;
    }
}

static void Case00(int i0, int i1, int i2, CVector3& rkPnt, const CVector3& rkDir, const CVolBox& rkBox, float* pfLParam, float& rfSqrDistance) {
    float fE1 = 0.0f, fE0 = 0.0f, fE2 = 0.0f;
    BoxExtent(rkBox, i0, fE0);
    BoxExtent(rkBox, i1, fE1);
    BoxExtent(rkBox, i2, fE2);
    float fDelta;

    if (pfLParam)
        *pfLParam = (fE0 - At(rkPnt, i0)) / At(rkDir, i0);

    At(rkPnt, i0) = fE0;

    if (!(At(rkPnt, i1) >= -fE1)) {
        fDelta = At(rkPnt, i1) + fE1;
        rfSqrDistance += fDelta * fDelta;
        At(rkPnt, i1) = -fE1;
    } else if (!(At(rkPnt, i1) <= fE1)) {
        fDelta = At(rkPnt, i1) - fE1;
        rfSqrDistance += fDelta * fDelta;
        At(rkPnt, i1) = fE1;
    }

    if (!(At(rkPnt, i2) >= -fE2)) {
        fDelta = At(rkPnt, i2) + fE2;
        rfSqrDistance += fDelta * fDelta;
        At(rkPnt, i2) = -fE2;
    } else if (!(At(rkPnt, i2) <= fE2)) {
        fDelta = At(rkPnt, i2) - fE2;
        rfSqrDistance += fDelta * fDelta;
        At(rkPnt, i2) = fE2;
    }
}

static void Case000(CVector3 &rkPnt, const CVolBox &rkBox, float &rfSqrDistance) {
    float fDelta;
    if (!(rkPnt.x >= -rkBox.halfWidth)) {
        fDelta = rkPnt.x + rkBox.halfWidth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt.x = -rkBox.halfWidth;
    } else if (!(rkPnt.x <= rkBox.halfWidth)) {
        fDelta = rkPnt.x - rkBox.halfWidth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt.x = rkBox.halfWidth;
    }
    if (!(rkPnt.y >= -rkBox.halfDepth)) {
        fDelta = rkPnt.y + rkBox.halfDepth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt.y = -rkBox.halfDepth;
    } else if (!(rkPnt.y <= rkBox.halfDepth)) {
        fDelta = rkPnt.y - rkBox.halfDepth;
        rfSqrDistance += fDelta * fDelta;
        rkPnt.y = rkBox.halfDepth;
    }
    if (!(rkPnt.z >= -rkBox.halfHeight)) {
        fDelta = rkPnt.z + rkBox.halfHeight;
        rfSqrDistance += fDelta * fDelta;
        rkPnt.z = -rkBox.halfHeight;
    } else if (!(rkPnt.z <= rkBox.halfHeight)) {
        fDelta = rkPnt.z - rkBox.halfHeight;
        rfSqrDistance += fDelta * fDelta;
        rkPnt.z = rkBox.halfHeight;
    }
}

float BoxLineSqrDistance(const CLine3 &rkLine, const CVolBox &rkBox, float *pfLParam, float *pfBParam0, float *pfBParam1, float *pfBParam2) {
    CMatrix kMat;
    CMatrix *pMat = &kMat;
    kMat.Ident();
    kMat.SetRight(CVector3(rkBox.axisX));
    kMat.SetFront(CVector3(rkBox.axisY));
    kMat.SetUp(CVector3(rkBox.axisZ));
    kMat.SetPos(CVector3(rkBox.center));
    CMatrix::s_TempMat = kMat;
    kMat.FastInverse(CMatrix::s_TempMat);
    CVector3 kPnt;
    TransformPoint(kPnt, *pMat, rkLine.start);
    CVector3 kDir;
    TransformVector(kDir, *pMat, rkLine.direction);
    int bReflect[3];
    int i;
    for (i = 0; i < 3; i++) {
        bReflect[i] = At(kDir, i) < 0.0f;
        if (bReflect[i]) {
            At(kPnt, i) = -At(kPnt, i);
            At(kDir, i) = -At(kDir, i);
        }
    }
    float fSqrDistance = 0.0f;
    if (!(kDir.x <= 1.880790961e-37f)) {
        if (!(kDir.y <= 1.880790961e-37f)) {
            if (!(kDir.z <= 1.880790961e-37f))
                CaseNoZeros(kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            else
                Case0(0, 1, 2, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
        } else {
            if (!(kDir.z <= 1.880790961e-37f))
                Case0(0, 2, 1, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            else
                Case00(0, 1, 2, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
        }
    } else {
        if (!(kDir.y <= 1.880790961e-37f)) {
            if (!(kDir.z <= 1.880790961e-37f))
                Case0(1, 2, 0, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            else
                Case00(1, 0, 2, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
        } else {
            if (!(kDir.z <= 1.880790961e-37f)) {
                Case00(2, 0, 1, kPnt, kDir, rkBox, pfLParam, fSqrDistance);
            } else {
                Case000(kPnt, rkBox, fSqrDistance);
                if (pfLParam)
                    *pfLParam = 0.0f;
            }
        }
    }
    if (pfLParam) {
        for (i = 0; i < 3; i++) {
            if (bReflect[i])
                At(kPnt, i) = -At(kPnt, i);
        }
        *pfBParam0 = kPnt.x;
        *pfBParam1 = kPnt.y;
        *pfBParam2 = kPnt.z;
    }
    return fSqrDistance;
}

float BoxSegmentSqrDistance(const CLine3 &rkSegment, const CVolBox &rkBox, float *pfLParam, float *pfBParam0, float *pfBParam1, float *pfBParam2) {
    float fLP, fBP0, fBP1, fBP2;
    float fSqrDistance = BoxLineSqrDistance(rkSegment, rkBox, &fLP, &fBP0, &fBP1, &fBP2);
    if (!(fLP < 0.0f)) {
        if (!(fLP > 1.0f)) {
            if (pfLParam) {
                *pfLParam = fLP;
                *pfBParam0 = fBP0;
                *pfBParam1 = fBP1;
                *pfBParam2 = fBP2;
            }
        } else {
            fSqrDistance = BoxPointSqrDistance(EndCopy(rkSegment), rkBox, pfBParam0, pfBParam1, pfBParam2);
            if (pfLParam)
                *pfLParam = 1.0f;
        }
    } else {
        fSqrDistance = BoxPointSqrDistance(StartCopy(rkSegment), rkBox, pfBParam0, pfBParam1, pfBParam2);
        if (pfLParam)
            *pfLParam = 0.0f;
    }
    if (!(fSqrDistance >= 0.0f))
        fSqrDistance = 0.0f;
    return fSqrDistance;
}
