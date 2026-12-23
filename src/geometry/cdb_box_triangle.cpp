// AI-assisted adaptation of CC0 Frontline source/research, checked against GR8E69.
// Provenance, target changes and validation: docs/research/collision-batch.md.

#include "CDBCollisionInternals.h"
#include "CDBGeom.h"
#include "CTriangle.h"
#include "CollisionVector.h"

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
