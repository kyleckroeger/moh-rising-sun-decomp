// AI-assisted adaptation of nfsmw AnimUtil.h (CC0). See docs/Animation.md and src/eagl_anim/NOTICE.
#ifndef MOH_CHARACTER_BLEND_MATH_H
#define MOH_CHARACTER_BLEND_MATH_H
#include <math.h>
namespace EALA {
namespace Character {
// These tasks negate the second quaternion only when the dot product is
// ordered and nonpositive. The EAGL pose blender uses a positive test instead.
static inline void BlendQuaternion(float w, const float *d0, const float *d1, float *out) {
    if (!(d0[0] * d1[0] + d0[1] * d1[1] + d0[2] * d1[2] + d0[3] * d1[3] <= 0.0f)) {
        out[0] = w * (d1[0] - d0[0]) + d0[0];
        out[1] = w * (d1[1] - d0[1]) + d0[1];
        out[2] = w * (d1[2] - d0[2]) + d0[2];
        out[3] = w * (d1[3] - d0[3]) + d0[3];
    } else {
        out[0] = d0[0] - w * (d1[0] + d0[0]);
        out[1] = d0[1] - w * (d1[1] + d0[1]);
        out[2] = d0[2] - w * (d1[2] + d0[2]);
        out[3] = d0[3] - w * (d1[3] + d0[3]);
    }

    float s = 1.0f / sqrtf(out[0] * out[0] + out[1] * out[1] + out[2] * out[2] + out[3] * out[3]);

    out[0] *= s;
    out[1] *= s;
    out[2] *= s;
    out[3] *= s;
}

static inline void BlendTranslation(float w, const float *a, const float *b, float *out) {
    out[0] = w * (b[0] - a[0]) + a[0];
    out[1] = w * (b[1] - a[1]) + a[1];
    out[2] = w * (b[2] - a[2]) + a[2];
}

} // namespace Character
} // namespace EALA
#endif
