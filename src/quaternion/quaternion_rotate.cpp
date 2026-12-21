// AI-assisted partial GR8E69 reconstruction. See docs/Geometry.md.
#ifdef DECOMP_COMPARE
#include "CQuaternion.h"

void CQuaternion::Rotate(CVector3 &out, const CVector3 &v) {
    float tw = w + w, tx = x + x, ty = y + y, tz = z + z;
    float xx = tx * x, yy = ty * y, zz = tz * z, xy = tx * y, xz = tx * z, yz = ty * z, wx = tw * x,
          wy = tw * y, wz = tw * z;
    // Delay stores to out until all components of v have been read.
    CVector3 result;
    result.Set(v.x * (1.0f - (yy + zz)) + v.y * (xy + wz) + v.z * (xz - wy),
               v.x * (xy - wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz + wx),
               v.x * (xz + wy) + v.y * (yz - wx) + v.z * (1.0f - (xx + yy)));
    out = result;
}

#endif
