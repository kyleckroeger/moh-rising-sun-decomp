// AI-assisted GR8E69 reconstruction. See docs/Geometry.md.
#include "CQuaternion.h"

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
