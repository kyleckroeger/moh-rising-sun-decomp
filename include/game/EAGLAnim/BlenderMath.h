// Shared quaternion composition from the run and turn blenders. See docs/Animation.md.
#ifndef MOH_EAGLANIM_BLENDER_MATH_H
#define MOH_EAGLANIM_BLENDER_MATH_H
#include <math.h>
#include "../EAGLTransform.h"
namespace EAGLAnim {
static inline void MultiplyQ(const float *a, const float *b, float *r) {
    r[0] = a[0] * b[3] - a[1] * b[2] + a[2] * b[1] + a[3] * b[0];
    r[1] = a[0] * b[2] + a[1] * b[3] - a[2] * b[0] + a[3] * b[1];
    r[2] = -a[0] * b[1] + a[1] * b[0] + a[2] * b[3] + a[3] * b[2];
    r[3] = -a[0] * b[0] - a[1] * b[1] - a[2] * b[2] + a[3] * b[3];
}
// The rotation about y from one direction on the ground to another.
static inline void AlignDirections(const float *v1, const float *v2, COORD4 &q) {
    float dot = v1[0] * v2[0] + v1[1] * v2[1];
    float len1 = sqrtf(v1[0] * v1[0] + v1[1] * v1[1]);
    float len2 = sqrtf(v2[0] * v2[0] + v2[1] * v2[1]);
    float cos2 = (dot / (len1 * len2) + 1.0f) * 0.5f;
    q.x = 0;
    q.y = sqrtf(1.0f - cos2);
    q.z = 0;
    q.w = sqrtf(cos2);
    if (v1[0] * v2[1] - v1[1] * v2[0] > 0)
        q.y = -q.y;
}
} // namespace EAGLAnim
#endif
