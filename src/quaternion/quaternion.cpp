// quaternion.cpp, the whole file. See docs/Geometry.md. SetFromMatrix and the quaternion product were adapted from the
// Frontline decompilation (CC0); see docs/research/frontline-mid.md.
#include "CQuaternion.h"
#include "CollisionVector.h"

extern "C" float sqrtf(float);
extern "C" float sinf(float);
extern "C" float cosf(float);
extern "C" float acosf(float);

void CQuaternion::Set(float ax,float ay,float az,float aw) {
    x=ax;
    y=ay;
    z=az;
    w=aw;
}
void CQuaternion::Normalize() {
    float s=1.0f/sqrtf(x*x+y*y+z*z+w*w);
    x*=s;
    y*=s;
    z*=s;
    w*=s;
}

// Stand-in for a function the original linker removed. Its 1 and 0.001 are still in the constants here; the name and the
// body are guesses.
static bool RemovedFunction(const CQuaternion &q) {
    float difference = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w - 1.0f;
    return difference < 0.001f;
}

void CQuaternion::GetMatrix(CMatrix& m) const {
    float tx=x+x,ty=y+y,tz=z+z,tw=w+w;
    float xx=tx*x,yy=ty*y,zz=tz*z,xy=tx*y,xz=tx*z,yz=ty*z,wx=tw*x,wy=tw*y,wz=tw*z;
    m.row[0].x=1-(yy+zz);
    m.row[1].y=1-(xx+zz);
    m.row[2].z=1-(xx+yy);
    m.row[0].y=xy-wz;
    m.row[1].x=xy+wz;
    m.row[0].z=xz+wy;
    m.row[2].x=xz-wy;
    m.row[1].z=yz-wx;
    m.row[2].y=yz+wx;
    m.row[0].w=0;
    m.row[1].w=0;
    m.row[2].w=0;
    m.row[3].x=0;
    m.row[3].y=0;
    m.row[3].z=0;
    m.row[3].w=1;
}

// The matrix as a two-dimensional array member; element addresses show the original indexed it this way.
struct MatrixElements {
    float m[4][4];
};

void CQuaternion::SetFromMatrix(const CMatrix &matrix) {
    const MatrixElements &e = reinterpret_cast<const MatrixElements &>(matrix);
    float scale;
    float trace = e.m[0][0] + e.m[1][1] + e.m[2][2];
    if (!(trace <= 0.0f)) {
        scale = sqrtf(trace + 1.0f);
        w = scale * 0.5f;
        scale = 0.5f / scale;
        x = (e.m[2][1] - e.m[1][2]) * scale;
        y = (e.m[0][2] - e.m[2][0]) * scale;
        z = (e.m[1][0] - e.m[0][1]) * scale;
    } else {
        static const int next[3] = {1, 2, 0};
        int i = e.m[1][1] > e.m[0][0];
        if (!(e.m[2][2] <= e.m[i][i]))
            i = 2;
        int j = next[i];
        int k = next[j];
        scale = sqrtf(e.m[i][i] - e.m[j][j] - e.m[k][k] + 1.0f);
        float *component[3] = {&x, &y, &z};
        *component[i] = scale * 0.5f;
        scale = 0.5f / scale;
        *component[j] = (e.m[j][i] + e.m[i][j]) * scale;
        *component[k] = (e.m[k][i] + e.m[i][k]) * scale;
        w = (e.m[k][j] - e.m[j][k]) * scale;
    }
    Normalize();
}

void CQuaternion::SetFromEuler(float a,float b,float c) {
    float ha=a*0.5f,hb=b*0.5f,hc=c*0.5f;
    float cb=cosf(hb),cc=cosf(hc),ca=cosf(ha),sb=sinf(hb),sc=sinf(hc),sa=sinf(ha);
    float cbca=cb*ca, sbca=sb*ca, cbsa=cb*sa, sbsa=sb*sa;
    Set(cc*sbca-sc*cbsa,cc*sbsa+sc*cbca,cc*cbsa-sc*sbca,cc*cbca+sc*sbsa);
}

void CQuaternion::Slerp(CQuaternion a,CQuaternion b,float t) {
    float ax=a.x,ay=a.y,az=a.z,aw=a.w;
    float dot=b.x*ax+b.y*ay+b.z*az+b.w*aw;
    if (!(dot>=0.0f)) {
        x=-ax;
        y=-ay;
        z=-az;
        w=-aw;
        dot=-dot;
    }
    else {
        x=ax;
        y=ay;
        z=az;
        w=aw;
    }
    float s0,s1;
    if (!(1.0f-dot<=0.0005f)) {
        float angle=acosf(dot);
        float denominator=sinf(angle);
        s0=sinf((1.0f-t)*angle)/denominator;
        s1=sinf(t*angle)/denominator;
    }
    else {
        s0=1.0f-t;
        s1=t;
    }
    float qx=s0*b.x+s1*x;
    float qy=s0*b.y+s1*y;
    float qz=s0*b.z+s1*z;
    float qw=s0*b.w+s1*w;
    x=qx;
    y=qy;
    z=qz;
    w=qw;
}

void CQuaternion::Multiply(const CQuaternion other) {
    float scalar = w;
    float otherScalar = other.w;
    CVector3 a(x, y, z), b(other.x, other.y, other.z);
    w = scalar * otherScalar - VisibilityDot(a, b);
    CVector3 v;
    CrossProduct(v, a, b);
    a *= otherScalar;
    b *= scalar;
    v += a;
    v += b;
    x = v.x;
    y = v.y;
    z = v.z;
}

static inline void SetZ(CVector3 &v, float z) { v.z = z; }

void CQuaternion::Rotate(CVector3 &out, const CVector3 &v) {
    float xx = 2.0f * x * x, yy = 2.0f * y * y, zz = 2.0f * z * z;
    float xy = 2.0f * x * y, xz = 2.0f * x * z, yz = 2.0f * y * z;
    float wx = 2.0f * w * x, wy = 2.0f * w * y, wz = 2.0f * w * z;
    // Delay stores to out until all components of v have been read.
    CVector3 result;
    result.x = v.x * (1.0f - (yy + zz)) + v.y * (xy + wz) + v.z * (xz - wy);
    result.y = v.x * (xy - wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz + wx);
    SetZ(result, v.x * (xz + wy) + v.y * (yz - wx) + v.z * (1.0f - (xx + yy)));
    out = result;
}
