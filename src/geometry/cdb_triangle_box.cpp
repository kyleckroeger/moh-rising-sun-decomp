// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "CDBCollisionInternals.h"
#include "CDBGeom.h"
#include "CollisionVector.h"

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
