// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "PlaybackMath.h"
#include "EAGLAnim/Skeleton.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {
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
