// AI-assisted reconstruction of the game's matrix.cpp.
// See docs/Matrix.md.
#include "CMatrix.h"
#include <string.h>

void MathSinCos(int, float *, float *);
extern "C" float sqrtf(float);
extern "C" float asinf(float), atan2f(float, float);

int CMatrix::s_ClassInit = 0;
CMatrix CMatrix::s_TempMat;

static float _Mat_Data[4][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}};
static CMatrix _Mat_Unit(1);

void CMatrix::InitClass() {
    memcpy(&_Mat_Unit, _Mat_Data, sizeof(CMatrix));
    s_ClassInit = 1;
}

CMatrix& CMatrix::operator=(const CMatrix& other) {
    row[0] = other.row[0];
    row[1] = other.row[1];
    row[2] = other.row[2];
    row[3] = other.row[3];
    return *this;
}

void CMatrix::BuildScale(float scale) {
    GetSlot(0);
    row[0].x = row[1].y = row[2].z = scale;
}

void CMatrix::BuildScale(const CVector3& scale) {
    GetSlot(0);
    row[0].x = Vector3Components(scale)[0];
    row[1].y = Vector3Components(scale)[1];
    row[2].z = Vector3Components(scale)[2];
}

void CMatrix::BuildRot(const CVector3 &axis, float angle) {
    float sine, cosine;
    MathSinCos((int)(angle * 2670176.75f), &sine, &cosine);
    const float *a = Vector3Components(axis);
    float x = a[0], y = a[1], z = a[2];
    float t = 1.0f - cosine;
    float tx = t * x, ty = t * y, tz = t * z;
    float txy = tx * y, txz = tx * z, tyz = ty * z;
    float sx = sine * x, sy = sine * y, sz = sine * z;
    row[0].x = tx * x + cosine;
    row[0].y = txy + sz;
    row[0].z = txz - sy;
    row[1].x = txy - sz;
    row[1].y = ty * y + cosine;
    row[1].z = tyz + sx;
    row[2].x = txz + sy;
    row[2].y = tyz - sx;
    row[2].z = tz * z + cosine;
    row[0].w = 0.0f;
    row[1].w = 0.0f;
    row[2].w = 0.0f;
    row[3].x = 0.0f;
    row[3].y = 0.0f;
    row[3].z = 0.0f;
    row[3].w = 1.0f;
}

// Reconstructed from the pinned target; see docs/Matrix.md.

void MathSinCos(int angle, float* sine, float* cosine);

void CMatrix::BuildRotX(float angle) {
    float s, c;
    MathSinCos((int)(angle * 2670176.75f), &s, &c);
    GetSlot(0);
    row[1].y = c;
    row[1].z = s;
    row[2].y = -s;
    row[2].z = c;
}

void CMatrix::BuildRotY(float angle) {
    float s, c;
    MathSinCos((int)(angle * 2670176.75f), &s, &c);
    GetSlot(0);
    row[2].z = c;
    row[2].x = s;
    row[0].z = -s;
    row[0].x = c;
}

void CMatrix::BuildRotZ(float angle) {
    float s, c;
    MathSinCos((int)(angle * 2670176.75f), &s, &c);
    GetSlot(0);
    row[0].x = c;
    row[0].y = s;
    row[1].x = -s;
    row[1].y = c;
}

// Reconstructed from the pinned target; see docs/Matrix.md.

void CMatrix::BuildTrans(const CVector3& position) {
    GetSlot(0);
    SetPos(position);
}

void CMatrix::SetRight(const CVector3& v) {
    row[0].x = Vector3Components(v)[0];
    row[0].y = Vector3Components(v)[1];
    row[0].z = Vector3Components(v)[2];
}

void CMatrix::SetFront(const CVector3& v) {
    row[1].x = Vector3Components(v)[0];
    row[1].y = Vector3Components(v)[1];
    row[1].z = Vector3Components(v)[2];
}

void CMatrix::SetUp(const CVector3& v) {
    row[2].x = Vector3Components(v)[0];
    row[2].y = Vector3Components(v)[1];
    row[2].z = Vector3Components(v)[2];
}

void CMatrix::SetPos(const CVector3& v) {
    row[3].x = Vector3Components(v)[0];
    row[3].y = Vector3Components(v)[1];
    row[3].z = Vector3Components(v)[2];
}

void CMatrix::PreTranslate(const CVector3& v) {
    row[3].x += Vector3Components(v)[0] * row[0].x + Vector3Components(v)[1] * row[1].x + Vector3Components(v)[2] * row[2].x;
    row[3].y += Vector3Components(v)[0] * row[0].y + Vector3Components(v)[1] * row[1].y + Vector3Components(v)[2] * row[2].y;
    row[3].z += Vector3Components(v)[0] * row[0].z + Vector3Components(v)[1] * row[1].z + Vector3Components(v)[2] * row[2].z;
}

void CMatrix::Translate(const CVector3& v) {
    row[3].x += Vector3Components(v)[0];
    row[3].y += Vector3Components(v)[1];
    row[3].z += Vector3Components(v)[2];
}


void CMatrix::Rotate(const CVector3 &axis, float angle) {
    CMatrix rotation;
    rotation.BuildRot(axis, angle);
    s_TempMat = *this;
    Multiply(s_TempMat, rotation);
}

void CMatrix::Perspective(float x, float y, float near, float far) {
    float inv = 1.0f / (near * (far - near));
    float z = (far + near) * inv;
    float t = (-2.0f * near * far) * inv;
    GetSlot(0);
    row[0].x = 1.0f / (x * near);
    row[1].y = 1.0f / (y * near);
    row[2].z = z;
    row[2].w = 1.0f / near;
    row[3].z = t;
    row[3].w = 0.0f;
}

void CMatrix::Orthographic(float x, float y, float near, float far) {
    float inv = 1.0f / (far - near);
    GetSlot(0);
    row[0].x = 1.0f / x;
    row[1].y = 1.0f / y;
    row[2].z = 2.0f * inv;
    row[3].z = (far + near) * inv;
    row[3].w = 0.0f;
}

static inline float DotComponents(const CVector3& a, const CVector3& b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}
void CMatrix::FastInverse(const CMatrix& in) {
    CVector3 right(*reinterpret_cast<const CVector3*>(&in.row[0]));
    CVector3 front(*reinterpret_cast<const CVector3*>(&in.row[1]));
    CVector3 up(*reinterpret_cast<const CVector3*>(&in.row[2]));
    CVector3 pos(*reinterpret_cast<const CVector3*>(&in.row[3]));
    row[0].x = in.row[0].x;
    row[0].y = in.row[1].x;
    row[0].z = in.row[2].x;
    row[0].w = 0.0f;
    row[1].x = in.row[0].y;
    row[1].y = in.row[1].y;
    row[1].z = in.row[2].y;
    row[1].w = 0.0f;
    row[2].x = in.row[0].z;
    row[2].y = in.row[1].z;
    row[2].z = in.row[2].z;
    row[2].w = 0.0f;
    row[3].x = -DotComponents(pos, right);
    row[3].y = -DotComponents(pos, front);
    row[3].z = -DotComponents(pos, up);
    row[3].w = 1.0f;
}

void CMatrix::Inverse(const CMatrix &in) {
    float pos = 0.0f, neg = 0.0f, temp;
    temp = in.row[0].x * in.row[1].y * in.row[2].z;
    if (temp > 0.0f)
        pos += temp;
    else
        neg += temp;
    temp = in.row[0].y * in.row[1].z * in.row[2].x;
    if (temp > 0.0f)
        pos += temp;
    else
        neg += temp;
    temp = in.row[0].z * in.row[1].x * in.row[2].y;
    if (temp > 0.0f)
        pos += temp;
    else
        neg += temp;
    temp = -in.row[0].z * in.row[1].y * in.row[2].x;
    if (temp > 0.0f)
        pos += temp;
    else
        neg += temp;
    temp = -in.row[0].y * in.row[1].x * in.row[2].z;
    if (temp > 0.0f)
        pos += temp;
    else
        neg += temp;
    temp = -in.row[0].x * in.row[1].z * in.row[2].y;
    if (temp > 0.0f)
        pos += temp;
    else
        neg += temp;
    float det = pos + neg;
    if (det == 0.0f || __builtin_fabsf(det / (pos - neg)) < 1.0e-15f)
        return;
    float inv = 1.0f / det;
    row[0].x = (in.row[1].y * in.row[2].z - in.row[1].z * in.row[2].y) * inv;
    row[0].y = (in.row[0].z * in.row[2].y - in.row[0].y * in.row[2].z) * inv;
    row[0].z = (in.row[0].y * in.row[1].z - in.row[0].z * in.row[1].y) * inv;
    row[0].w = 0.0f;
    row[1].x = (in.row[1].z * in.row[2].x - in.row[1].x * in.row[2].z) * inv;
    row[1].y = (in.row[0].x * in.row[2].z - in.row[0].z * in.row[2].x) * inv;
    row[1].z = (in.row[0].z * in.row[1].x - in.row[0].x * in.row[1].z) * inv;
    row[1].w = 0.0f;
    row[2].x = (in.row[1].x * in.row[2].y - in.row[1].y * in.row[2].x) * inv;
    row[2].y = (in.row[0].y * in.row[2].x - in.row[0].x * in.row[2].y) * inv;
    row[2].z = (in.row[0].x * in.row[1].y - in.row[0].y * in.row[1].x) * inv;
    row[2].w = 0.0f;
    row[3].x = -(in.row[3].x * row[0].x + in.row[3].y * row[1].x + in.row[3].z * row[2].x);
    row[3].y = -(in.row[3].x * row[0].y + in.row[3].y * row[1].y + in.row[3].z * row[2].y);
    row[3].z = -(in.row[3].x * row[0].z + in.row[3].y * row[1].z + in.row[3].z * row[2].z);
    row[3].w = 1.0f;
}

static inline void NormalizeVector(CVector3& v) {
    float length=sqrtf(v.x*v.x+v.y*v.y+v.z*v.z);
    if(length!=0.0f){
        float s=1.0f/length;
        v.x*=s;
        v.y*=s;
        v.z*=s;
    }
}
static inline void ScaleVector(CVector3& out,const CVector3& v,float s){
    out.x=v.x*s;
    out.y=v.y*s;
    out.z=v.z*s;
}
static inline void SubtractVector(CVector3& out,const CVector3& a,const CVector3& b){
    out.x=a.x-b.x;
    out.y=a.y-b.y;
    out.z=a.z-b.z;
}
void CMatrix::Orthonormalize() {
    CVector3 projection;
    CVector3 oldRight(*reinterpret_cast<const CVector3*>(&row[0]));
    CVector3 oldFront(*reinterpret_cast<const CVector3*>(&row[1]));
    CVector3 oldUp(*reinterpret_cast<const CVector3*>(&row[2]));
    CVector3 right(oldRight);
    NormalizeVector(right);
    CVector3 front;
    float dot=DotComponents(oldFront,right);
    ScaleVector(projection,right,dot);
    SubtractVector(front,oldFront,projection);
    NormalizeVector(front);
    CVector3 up;
    dot=DotComponents(oldUp,right);
    ScaleVector(projection,right,dot);
    SubtractVector(up,oldUp,projection);
    dot=DotComponents(oldUp,front);
    ScaleVector(projection,front,dot);
    SubtractVector(up,up,projection);
    NormalizeVector(up);
    row[0].x=right.x;
    row[0].y=right.y;
    row[0].z=right.z;
    row[1].x=front.x;
    row[1].y=front.y;
    row[1].z=front.z;
    row[2].x=up.x;
    row[2].y=up.y;
    row[2].z=up.z;
}

void CMatrix::ToEulerXYZ(float& x,float& y,float& z) const {
    if (!(row[0].z>=1.0f)) {
        if (!(row[0].z<=-1.0f)) {
            x=asinf(-row[1].z);
            y=atan2f(-row[0].z,row[2].z);
            z=atan2f(row[0].y,row[0].x);
        }
        else {
            x=-1.570796326794896619f;
            y=-atan2f(row[1].x,row[1].y);
            z=0.0f;
        }
    }
    else {
        x=1.570796326794896619f;
        y=atan2f(row[1].x,row[1].y);
        z=0.0f;
    }
}

void CMatrix::TibToMOHFL() {
    row[0].x = -row[0].x;
    row[0].y = -row[0].y;
    row[0].z = -row[0].z;
    float x = row[1].x;
    row[1].x = row[2].x;
    row[2].x = x;
    float y = row[1].y;
    row[1].y = row[2].y;
    row[2].y = y;
    float z = row[1].z;
    row[1].z = row[2].z;
    row[2].z = z;
}
