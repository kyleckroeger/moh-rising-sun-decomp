// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include <math.h>
namespace EALA {
namespace Character {

static inline void Cross(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

static inline float Dot(const COORD3 &a, const COORD3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline float Angle(const COORD3 &a, const COORD3 &b) {
    COORD3 cross;
    Cross(cross, a, b);
    return atan2f(sqrtf(Dot(cross, cross)), Dot(a, b));
}

float Playback::GetTotalRootZAxisRotation() {
    // The two calls use the same 16-byte stack slot. Only xyz come from the sampled translation.
    union {
        COORD3 translation;
        COORD4 position;
    } root;
    COORD4 rotation;
    PoseBuffer buffer;
    Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton();
    EAGL::Transform start, end;
    animation->GetRootTransform(buffer.pose, skeleton, 0.0f, root.translation, rotation);
    start.BuildQuatTrans(&rotation, &root.position);
    animation->GetRootTransform(buffer.pose, skeleton, duration, root.translation, rotation);
    end.BuildQuatTrans(&rotation, &root.position);

    COORD3 a;
    {
        COORD3 axis = {};
        axis.x = start.m[0][0];
        axis.y = start.m[0][1];
        a = axis;
    }
    COORD3 b;
    {
        COORD3 axis = {};
        axis.x = end.m[0][0];
        axis.y = end.m[0][1];
        b = axis;
    }
    COORD3 cross;
    float angle = Angle(a, b);
    Cross(cross, a, b);
    if (!(cross.z >= 0.0f)) {
        angle = -angle;
    }
    return angle;
}

} // namespace Character
} // namespace EALA
