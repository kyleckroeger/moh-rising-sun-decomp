// EAGL's matrix class. See docs/Rendering.md.
#include "EAGLTransform.h"
#include <math.h>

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

// The copies of the arguments change nothing in the code, but the compiler counts them: with them BuildQuatTrans is too large
// for PrependQuatTrans to inline, as in the game.
static inline void BuildBasis(float qx, float qy, float qz, float qw, float *basis) {
    float x = qx, y = qy, z = qz, w = qw;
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
    BuildBasis(q->x, q->y, q->z, q->w, basis);
    CopyBasis(m, basis);
    m[3][0] = t->x;
    m[3][1] = t->y;
    m[3][2] = t->z;
    m[3][3] = t->w;
}

static inline void ExtractRotation(COORD4 *q, const float *basis) {
    float trace = basis[0] + basis[4] + basis[8];
    if (trace > 0.0f) {
        trace = sqrtf(trace + 1.0f);
        q->w = trace * 0.5f;
        trace = 0.5f / trace;
        q->x = (basis[5] - basis[7]) * trace;
        q->y = (basis[6] - basis[2]) * trace;
        q->z = (basis[1] - basis[3]) * trace;
    } else {
        // Use the largest diagonal term when the trace is nonpositive.
        int largest = basis[4] > basis[0] ? 4 : 0;
        const float *selected = &basis[largest];
        if (basis[8] > *selected) {
            trace = sqrtf((basis[8] - (basis[0] + basis[4])) + 1.0f);
            q->z = trace * 0.5f;
            if (trace != 0.0f) {
                trace = 0.5f / trace;
            }
            q->w = (basis[1] - basis[3]) * trace;
            q->x = (basis[6] + basis[2]) * trace;
            q->y = (basis[7] + basis[5]) * trace;
        } else if (largest) {
            trace = sqrtf((basis[4] - (basis[8] + basis[0])) + 1.0f);
            q->y = trace * 0.5f;
            if (trace != 0.0f) {
                trace = 0.5f / trace;
            }
            q->w = (basis[6] - basis[2]) * trace;
            q->z = (basis[5] + basis[7]) * trace;
            q->x = (basis[3] + basis[1]) * trace;
        } else {
            trace = sqrtf((basis[0] - (basis[4] + basis[8])) + 1.0f);
            q->x = trace * 0.5f;
            if (trace != 0.0f) {
                trace = 0.5f / trace;
            }
            q->w = (basis[5] - basis[7]) * trace;
            q->y = (basis[1] + basis[3]) * trace;
            q->z = (basis[2] + basis[6]) * trace;
        }
    }
}

void EAGL::Transform::ExtractQuatTrans(COORD4 *q, COORD4 *t) const {
    float basis[9];
    basis[0] = m[0][0];
    basis[1] = m[0][1];
    basis[2] = m[0][2];
    basis[3] = m[1][0];
    basis[4] = m[1][1];
    basis[5] = m[1][2];
    basis[6] = m[2][0];
    basis[7] = m[2][1];
    basis[8] = m[2][2];
    ExtractRotation(q, basis);
    t->x = m[3][0];
    t->y = m[3][1];
    t->z = m[3][2];
    t->w = m[3][3];
}

void EAGL::Transform::TransformPoint(const COORD3 &in, COORD3 &out) const {
    if (&in != &out) {
        out.x = in.x * m[0][0] + in.y * m[1][0] + in.z * m[2][0] + m[3][0];
        out.y = in.x * m[0][1] + in.y * m[1][1] + in.z * m[2][1] + m[3][1];
        out.z = in.x * m[0][2] + in.y * m[1][2] + in.z * m[2][2] + m[3][2];
    } else {
        COORD3 temp;
        temp.x = in.x * m[0][0] + in.y * m[1][0] + in.z * m[2][0] + m[3][0];
        temp.y = in.x * m[0][1] + in.y * m[1][1] + in.z * m[2][1] + m[3][1];
        temp.z = in.x * m[0][2] + in.y * m[1][2] + in.z * m[2][2] + m[3][2];
        out = temp;
    }
}

void EAGL::Transform::TransformPoint(const COORD4 &in, COORD4 &out) const {
    if (&in != &out) {
        out.x = in.x * m[0][0] + in.y * m[1][0] + in.z * m[2][0] + in.w * m[3][0];
        out.y = in.x * m[0][1] + in.y * m[1][1] + in.z * m[2][1] + in.w * m[3][1];
        out.z = in.x * m[0][2] + in.y * m[1][2] + in.z * m[2][2] + in.w * m[3][2];
        out.w = in.x * m[0][3] + in.y * m[1][3] + in.z * m[2][3] + in.w * m[3][3];
    } else {
        COORD4 temp;
        temp.x = in.x * m[0][0] + in.y * m[1][0] + in.z * m[2][0] + in.w * m[3][0];
        temp.y = in.x * m[0][1] + in.y * m[1][1] + in.z * m[2][1] + in.w * m[3][1];
        temp.z = in.x * m[0][2] + in.y * m[1][2] + in.z * m[2][2] + in.w * m[3][2];
        temp.w = in.x * m[0][3] + in.y * m[1][3] + in.z * m[2][3] + in.w * m[3][3];
        out = temp;
    }
}

void MultMatrix(const MATRIX4 *a, const MATRIX4 *b, MATRIX4 *out) {
    out->m[0][0] = a->m[0][0] * b->m[0][0] + a->m[0][1] * b->m[1][0] + a->m[0][2] * b->m[2][0] + a->m[0][3] * b->m[3][0];
    out->m[0][1] = a->m[0][0] * b->m[0][1] + a->m[0][1] * b->m[1][1] + a->m[0][2] * b->m[2][1] + a->m[0][3] * b->m[3][1];
    out->m[0][2] = a->m[0][0] * b->m[0][2] + a->m[0][1] * b->m[1][2] + a->m[0][2] * b->m[2][2] + a->m[0][3] * b->m[3][2];
    out->m[0][3] = a->m[0][0] * b->m[0][3] + a->m[0][1] * b->m[1][3] + a->m[0][2] * b->m[2][3] + a->m[0][3] * b->m[3][3];
    out->m[1][0] = a->m[1][0] * b->m[0][0] + a->m[1][1] * b->m[1][0] + a->m[1][2] * b->m[2][0] + a->m[1][3] * b->m[3][0];
    out->m[1][1] = a->m[1][0] * b->m[0][1] + a->m[1][1] * b->m[1][1] + a->m[1][2] * b->m[2][1] + a->m[1][3] * b->m[3][1];
    out->m[1][2] = a->m[1][0] * b->m[0][2] + a->m[1][1] * b->m[1][2] + a->m[1][2] * b->m[2][2] + a->m[1][3] * b->m[3][2];
    out->m[1][3] = a->m[1][0] * b->m[0][3] + a->m[1][1] * b->m[1][3] + a->m[1][2] * b->m[2][3] + a->m[1][3] * b->m[3][3];
    out->m[2][0] = a->m[2][0] * b->m[0][0] + a->m[2][1] * b->m[1][0] + a->m[2][2] * b->m[2][0] + a->m[2][3] * b->m[3][0];
    out->m[2][1] = a->m[2][0] * b->m[0][1] + a->m[2][1] * b->m[1][1] + a->m[2][2] * b->m[2][1] + a->m[2][3] * b->m[3][1];
    out->m[2][2] = a->m[2][0] * b->m[0][2] + a->m[2][1] * b->m[1][2] + a->m[2][2] * b->m[2][2] + a->m[2][3] * b->m[3][2];
    out->m[2][3] = a->m[2][0] * b->m[0][3] + a->m[2][1] * b->m[1][3] + a->m[2][2] * b->m[2][3] + a->m[2][3] * b->m[3][3];
    out->m[3][0] = a->m[3][0] * b->m[0][0] + a->m[3][1] * b->m[1][0] + a->m[3][2] * b->m[2][0] + a->m[3][3] * b->m[3][0];
    out->m[3][1] = a->m[3][0] * b->m[0][1] + a->m[3][1] * b->m[1][1] + a->m[3][2] * b->m[2][1] + a->m[3][3] * b->m[3][1];
    out->m[3][2] = a->m[3][0] * b->m[0][2] + a->m[3][1] * b->m[1][2] + a->m[3][2] * b->m[2][2] + a->m[3][3] * b->m[3][2];
    out->m[3][3] = a->m[3][0] * b->m[0][3] + a->m[3][1] * b->m[1][3] + a->m[3][2] * b->m[2][3] + a->m[3][3] * b->m[3][3];
}

void EAGL::Transform::PostMult(const Transform &rhs) {
    MATRIX4 result;
    MultMatrix((const MATRIX4 *)this, (const MATRIX4 *)&rhs, &result);
    MEM_copy(this, &result, 64);
}

// The numbered functions stand in for ones that the linker dropped: only their constants are left, in this order between those
// of the other functions. How they were spread over functions, and everything else about them, is a guess.
void RemovedFunction1(float *out) {
    out[0] = 0.00001f;
    out[1] = -0.00001f;
    out[2] = 1.0f;
    out[3] = 0.0f;
}

void RemovedFunction2(float *out) {
    out[0] = 1.0f;
    out[1] = 0.017453292f;
    out[2] = 0.0f;
}

void RemovedFunction3(float *out) {
    out[0] = 1.0f;
    out[1] = 0.017453292f;
    out[2] = 0.0f;
}

void RemovedFunction4(float *out) {
    out[0] = 1.0f;
}

void EAGL::Transform::BuildScale(float x, float y, float z, float w) {
    m[0][0] = x;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = y;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = z;
    m[2][3] = 0.0f;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 0.0f;
    m[3][3] = w;
}

void EAGL::Transform::BuildTranslate(float x, float y, float z) {
    m[0][0] = 1.0f;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 1.0f;
    m[2][3] = 0.0f;
    m[3][0] = x;
    m[3][1] = y;
    m[3][2] = z;
    m[3][3] = 1.0f;
}

void EAGL::Transform::BuildIdentity() {
    m[0][0] = 1.0f;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 1.0f;
    m[2][3] = 0.0f;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 0.0f;
    m[3][3] = 1.0f;
}

void EAGL::Transform::BuildMatrix(const MATRIX4 *rhs) { *(MATRIX4 *)this = *rhs; }

void EAGL::Transform::Transpose() {
    float temp;
    temp = m[0][1];
    m[0][1] = m[1][0];
    m[1][0] = temp;
    temp = m[0][2];
    m[0][2] = m[2][0];
    m[2][0] = temp;
    temp = m[0][3];
    m[0][3] = m[3][0];
    m[3][0] = temp;
    temp = m[1][2];
    m[1][2] = m[2][1];
    m[2][1] = temp;
    temp = m[1][3];
    m[1][3] = m[3][1];
    m[3][1] = temp;
    temp = m[2][3];
    m[2][3] = m[3][2];
    m[3][2] = temp;
}

void EAGL::Transform::Transpose(const Transform &src, Transform &dst) {
    Transform tmp;
    Transform *output = &dst;
    if (&src==&dst) output = &tmp;
    output->m[0][0] = src.m[0][0];
    output->m[0][1] = src.m[1][0];
    output->m[0][2] = src.m[2][0];
    output->m[0][3] = src.m[3][0];
    output->m[1][0] = src.m[0][1];
    output->m[1][1] = src.m[1][1];
    output->m[1][2] = src.m[2][1];
    output->m[1][3] = src.m[3][1];
    output->m[2][0] = src.m[0][2];
    output->m[2][1] = src.m[1][2];
    output->m[2][2] = src.m[2][2];
    output->m[2][3] = src.m[3][2];
    output->m[3][0] = src.m[0][3];
    output->m[3][1] = src.m[1][3];
    output->m[3][2] = src.m[2][3];
    output->m[3][3] = src.m[3][3];
    if (&src==&dst) dst = tmp;
}

void RemovedFunction5(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void RemovedFunction6(float *out) {
    out[0] = 0.0f;
}

void RemovedFunction7(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void RemovedFunction8(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
    out[2] = 360.0f;
}

void RemovedFunction9(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void RemovedFunction10(float *out) {
    out[0] = 1.0f;
    out[1] = -1.0f;
    out[2] = 0.0f;
}

void EAGL::Transform::AppendTranslate(float x, float y, float z) {
    Transform other;
    other.BuildTranslate(x, y, z);
    PostMult(other);
}

void RemovedFunction11(float *out) {
    out[0] = 0.0f;
}

void RemovedFunction12(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void RemovedFunction13(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void RemovedFunction14(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void RemovedFunction15(float *out) {
    out[0] = 0.0f;
}

void RemovedFunction16(float *out) {
    out[0] = 0.0f;
}

void RemovedFunction17(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void RemovedFunction18(float *out) {
    out[0] = 0.0f;
    out[1] = 1.0f;
}

void EAGL::Transform::AppendMatrix(const MATRIX4 *rhs) {
    Transform other = *(const Transform *)rhs;
    PostMult(other);
}

void EAGL::Transform::PrependMatrix(const MATRIX4 *rhs) {
    Transform other = *(const Transform *)rhs;
    PreMult(other);
}

void EAGL::Transform::PrependQuatTrans(const COORD4 *q, const COORD4 *t) { Transform other; other.BuildQuatTrans(q, t); PreMult(other); }

void EAGL::Transform::OrthoInverse() {
    float t;
    t = m[0][1];
    m[0][1] = m[1][0];
    m[1][0] = t;
    t = m[0][2];
    m[0][2] = m[2][0];
    m[2][0] = t;
    t = m[1][2];
    m[1][2] = m[2][1];
    m[2][1] = t;
    float x = -m[3][0] * m[0][0] - m[3][1] * m[1][0] - m[3][2] * m[2][0];
    float y = -m[3][0] * m[0][1] - m[3][1] * m[1][1] - m[3][2] * m[2][1];
    float z = -m[3][0] * m[0][2] - m[3][1] * m[1][2] - m[3][2] * m[2][2];
    m[3][0] = x;
    m[3][1] = y;
    m[3][2] = z;
}

void EAGL::Transform::BuildSQT(float sx, float sy, float sz, float x, float y, float z, float w, float tx, float ty, float tz) {
    float x2 = x+x, y2 = y+y, z2 = z+z;
    float wx = w*x2, wy = w*y2, wz = w*z2;
    float xx = x*x2, xy = x*y2, xz = x*z2;
    float yy = y*y2, yz = y*z2, zz = z*z2;
    m[0][0] = sx*(1.0f-(yy+zz));
    m[1][0] = sy*(xy-wz);
    m[2][0] = sz*(xz+wy);
    m[0][1] = sx*(xy+wz);
    m[1][1] = sy*(1.0f-(xx+zz));
    m[2][1] = sz*(yz-wx);
    m[0][2] = sx*(xz-wy);
    m[1][2] = sy*(yz+wx);
    m[2][2] = sz*(1.0f-(xx+yy));
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[2][3] = 0.0f;
    m[3][0] = tx;
    m[3][1] = ty;
    m[3][2] = tz;
    m[3][3] = 1.0f;
}

void EAGL::Transform::BuildQT(float x, float y, float z, float w, float tx, float ty, float tz) {
    float x2 = x+x, y2 = y+y, z2 = z+z;
    float wx = w*x2, wy = w*y2, wz = w*z2;
    float xx = x*x2, xy = x*y2, xz = x*z2;
    float yy = y*y2, yz = y*z2, zz = z*z2;
    m[0][0] = 1.0f-(yy+zz);
    m[1][0] = xy-wz;
    m[2][0] = xz+wy;
    m[0][1] = xy+wz;
    m[1][1] = 1.0f-(xx+zz);
    m[2][1] = yz-wx;
    m[0][2] = xz-wy;
    m[1][2] = yz+wx;
    m[2][2] = 1.0f-(xx+yy);
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[2][3] = 0.0f;
    m[3][0] = tx;
    m[3][1] = ty;
    m[3][2] = tz;
    m[3][3] = 1.0f;
}

void EAGL::Transform::PreMult(const Transform &rhs) {
    MATRIX4 result;
    MultMatrix((const MATRIX4 *)&rhs, (const MATRIX4 *)this, &result);
    MEM_copy(this, &result, 64);
}
