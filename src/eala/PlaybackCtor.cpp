// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "PlaybackMath.h"

namespace EALA {
namespace Character {
// Keep the final identity literal separate from the double-aligned pool.
// The next literal belongs to the independently verified PlaybackTask unit.
static const float identityW[1] __attribute__((section(".rodata.identity"))) = {1.0f};

Playback::Playback(Pointer<State> &state, unsigned int substate, Task *parent, unsigned int animation,
                   const char *name, float start, unsigned int loops)
    : Task(state, substate, parent), time(start), cycleTime(0.0f), duration(0.0f), cycleDuration(0.0f),
      loops(loops), animationIndex(animation), name(name), opcodeCount(0), opcodes(0),
      lastOpcodeTime(start), opcodesStarted(0) {
    this->animation = GetState()->Cache(animationIndex);
    cycleDuration = this->animation->GetDuration();
    duration = this->loops * cycleDuration;
    this->parent->HandleAnimDuration(duration);
    Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton();
    PoseBuffer buffer;
    this->animation->GetRootTransform(buffer.pose, skeleton, 0.0f, startTranslation, startRotation);
    this->animation->GetRootTransform(buffer.pose, skeleton, cycleDuration, endTranslation, endRotation);
    lastTranslation = startTranslation;
    lastRotation = startRotation;
    startInverse = startRotation;
    InvertRotation(startInverse);
    lastInverse = lastRotation;
    InvertRotation(lastInverse);
    COORD4 identity = {};
    identity.w = identityW[0];
    rootDelta = identity;
}

} // namespace Character
} // namespace EALA
