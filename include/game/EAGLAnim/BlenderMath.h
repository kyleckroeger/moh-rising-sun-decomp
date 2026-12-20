// Shared quaternion composition from the run and turn blenders. See docs/Animation.md.
#ifndef MOH_EAGLANIM_BLENDER_MATH_H
#define MOH_EAGLANIM_BLENDER_MATH_H
namespace EAGLAnim {
static inline void MultiplyQ(const float *a, const float *b, float *r) {
    r[0] = a[0] * b[3] - a[1] * b[2] + a[2] * b[1] + a[3] * b[0];
    r[1] = a[0] * b[2] + a[1] * b[3] - a[2] * b[0] + a[3] * b[1];
    r[2] = -a[0] * b[1] + a[1] * b[0] + a[2] * b[3] + a[3] * b[2];
    r[3] = -a[0] * b[0] - a[1] * b[1] - a[2] * b[2] + a[3] * b[3];
}
} // namespace EAGLAnim
#endif
