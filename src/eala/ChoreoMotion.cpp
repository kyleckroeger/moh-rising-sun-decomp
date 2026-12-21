// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "PlaybackMath.h"
#include <math.h>
namespace EALA {
namespace Character {

static inline void AxisRotation(COORD4 &result, const COORD3 &axis, float angle) {
    float length = sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    angle *= 0.5f;
    float s = sinf(angle) / length;
    result.x = s * axis.x;
    result.y = s * axis.y;
    result.z = s * axis.z;
    result.w = cosf(angle);
}
void Choreographer::ApplyMotion() {
    int joint = GetClient()->GetSkeleton()->GetJointIndex(Skeleton::TYPE_JOINT_0);
    float *root = PoseBuffer::Output() + joint * 12;
    COORD4 &rotation = *(COORD4 *)(root + 4);

    COORD3 translation;
    {
        COORD3 offset = {};
        offset.x = root[8];
        offset.y = root[9];
        offset.z = root[10];
        translation = offset;
    }

    COORD3 forward = {1, 0, 0}, rotated;
    Rotate(rotated, forward, rotation);
    float angle = atan2f(rotated.y, rotated.x);
    GetClient()->MoveTo(translation, angle);

    // Transfer the translation and yaw to the client, leaving only the residual rotation.
    root[8] = 0.0f;
    root[9] = 0.0f;
    root[10] = 0.0f;
    COORD3 axis = {0, 0, 1};
    COORD4 inverse;
    AxisRotation(inverse, axis, -angle);
    COORD4 original;
    original.x = rotation.x;
    original.y = rotation.y;
    original.z = rotation.z;
    original.w = rotation.w;
    Product(rotation, inverse, original);
}
} // namespace Character
} // namespace EALA
