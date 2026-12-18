// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"

namespace EALA {
namespace Character {

void Transition::EvalPose(float time, float *pose) {
    float previous = remaining;
    remaining -= time;
    if (!(remaining >= 0.001f))
        remaining = 0.0f;
    if (remaining == 0.0f) {
        from = 0;
        forwarding = 1;
        to->Evaluate(time, pose);
        forwarding = 0;
        parent->Promote(to);
    } else {
        float oldWeight = previous / duration;
        float newWeight = remaining / duration;
        PerformBlend((newWeight + oldWeight) * 0.5f, time, pose);
    }
}

} // namespace Character
} // namespace EALA
