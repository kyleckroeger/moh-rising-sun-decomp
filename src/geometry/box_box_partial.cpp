// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// The 15-axis dispatch follows the Frontline v1.0 switch.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "Box.h"
#include "CMatrix.h"
#include "CollisionVector.h"

enum EAxis { AxisUnknown = 0 };
extern bool BoxBoxTest(float, float, EAxis, float &, float &, EAxis &);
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
