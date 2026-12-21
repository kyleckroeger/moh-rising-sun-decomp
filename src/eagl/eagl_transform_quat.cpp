// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "EAGLTransform.h"

static inline void CopyBasis(float m[4][4], const float *basis) {
    m[0][0] = basis[0];
    m[0][1] = basis[1];
    m[0][2] = basis[2];
    m[0][3] = 0.0f;
    m[1][0] = basis[3];
    m[1][1] = basis[4];
    m[1][2] = basis[5];
    m[1][3] = 0.0f;
    m[2][0] = basis[6];
    m[2][1] = basis[7];
    m[2][2] = basis[8];
    m[2][3] = 0.0f;
}

static inline void BuildBasis(const COORD4 *q, float *basis) {
    float x = q->x, y = q->y, z = q->z, w = q->w;
    float x2 = x + x, y2 = y + y, z2 = z + z;
    float wx = w * x2, wy = w * y2, wz = w * z2;
    float xx = x * x2, xy = x * y2, xz = x * z2;
    float yy = y * y2, yz = y * z2, zz = z * z2;
    basis[0] = 1.0f - (yy + zz);
    basis[3] = xy - wz;
    basis[6] = xz + wy;
    basis[1] = xy + wz;
    basis[4] = 1.0f - (xx + zz);
    basis[7] = yz - wx;
    basis[2] = xz - wy;
    basis[5] = yz + wx;
    basis[8] = 1.0f - (xx + yy);
}

void EAGL::Transform::BuildQuatTrans(const COORD4 *q, const COORD4 *t) {
    float basis[9];
    BuildBasis(q, basis);
    CopyBasis(m, basis);
    m[3][0] = t->x;
    m[3][1] = t->y;
    m[3][2] = t->z;
    m[3][3] = t->w;
}
