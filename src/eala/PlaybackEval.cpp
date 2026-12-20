// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "PlaybackMath.h"
#include "EAGLAnim/Skeleton.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {
// This product applies a first, then b. The component order is significant.
static inline void Product(COORD4 &out, const COORD4 &a, const COORD4 &b) {
    out.x = a.x * b.w - a.y * b.z + a.z * b.y + a.w * b.x;
    out.y = a.x * b.z + a.y * b.w - a.z * b.x + a.w * b.y;
    out.z = -a.x * b.y + a.y * b.x + a.z * b.w + a.w * b.z;
    out.w = -a.x * b.x - a.y * b.y - a.z * b.z + a.w * b.w;
}

static inline void Difference(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Add(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Rotate(COORD3 &out, const COORD3 &v, const COORD4 &q) {
    float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z;
    float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    float xx = q.x * x2, xy = q.x * y2, xz = q.x * z2;
    float yy = q.y * y2, yz = q.y * z2, zz = q.z * z2;
    out.x = v.x * (1.0f - (yy + zz)) + v.y * (xy - wz) + v.z * (xz + wy);
    out.y = v.x * (xy + wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz - wx);
    out.z = v.x * (xz - wy) + v.y * (yz + wx) + v.z * (1.0f - (xx + yy));
}

void Playback::EvalPose(float step, float *pose) {
    Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton();
    time += step;
    float phase = cycleTime + step;
    if (!(time < duration)) {
        time = duration;
        phase = cycleDuration;
    }
    // The initial comparison and back edge differ on unordered inputs.
    if (!(phase <= cycleDuration)) {
        do {
            phase -= cycleDuration;
        } while (phase > cycleDuration);
    }
    if (pose) {
        const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
        EAGLAnim::Skeleton *anim = skeleton->GetAnimSkeleton();
        anim->GetStillPose(pose, mask);
        animation->EvalSQT(skeleton, phase, pose, mask);
        COORD3 translation;
        COORD4 rotation;
        animation->GetRootTransform(pose, skeleton, translation, rotation);
        bool root = !mask || mask->GetBone(0);
        if (root) {
            if (!(phase >= cycleTime)) {
                // Combine the motion remaining at the old end with the new loop prefix.
                parent->HandleCycleEnd();
                COORD3 tail, head;
                COORD4 tailQ, headQ;
                COORD3 delta;
                COORD4 deltaQ, inverse;
                COORD3 relative;
                Difference(tail, endTranslation, lastTranslation);
                Difference(head, translation, startTranslation);
                Product(tailQ, lastInverse, endRotation);
                Product(headQ, startInverse, rotation);
                Add(delta, tail, head);
                Product(deltaQ, tailQ, headQ);
                Product(inverse, rootDelta, startRotation);
                InvertRotation(inverse);
                Rotate(relative, delta, inverse);
                animation->SetRootTransform(pose, skeleton, relative, deltaQ);
                rootDelta = headQ;
            } else {
                COORD3 delta;
                COORD4 deltaQ, inverse;
                COORD3 relative;
                Difference(delta, translation, lastTranslation);
                Product(deltaQ, lastInverse, rotation);
                Product(inverse, rootDelta, startRotation);
                InvertRotation(inverse);
                Rotate(relative, delta, inverse);
                animation->SetRootTransform(pose, skeleton, relative, deltaQ);
                COORD4 next;
                Product(next, rootDelta, deltaQ);
                rootDelta = next;
            }
        }
        lastTranslation = translation;
        lastRotation = rotation;
        lastInverse = lastRotation;
        InvertRotation(lastInverse);
    }
    HandleOpcodes();
    cycleTime = phase;
}

} // namespace Character
} // namespace EALA
#endif
