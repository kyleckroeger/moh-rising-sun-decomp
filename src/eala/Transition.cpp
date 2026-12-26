// AI-assisted reconstruction of source/Character/Transition.cpp; see docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterBlendMath.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 128 * sizeof(EALA::Character::Transition);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_48_GLOBAL_.N.source_Character_Transition.cppoRaaaa.g_allocator") =
        EALA::Character::PoolAllocator("Task Pool (Transition)", size);
} // namespace

namespace EALA {
namespace Character {

void *Transition::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void Transition::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Resource::Pointer<Task> Transition::Create(Task *parent, Pointer<Task> from, Pointer<Task> to, float time) {
    return new Transition(parent, from, to, time);
}

Transition::Transition(Task *parent, Pointer<Task> from, Pointer<Task> to, float time)
    : Task(to->GetState(), to->substate, parent), from(from), to(to), remaining(time), duration(time), forwarding(0) {
    from->Reparent(this);
    to->Reparent(this);
}

int Transition::Busy() { return remaining > 0.0f; }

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

void Transition::PerformBlend(float weight, float time, float *pose) {
    EAGLAnim::Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton();
    from->Reparent(this);
    from->Evaluate(time, pose);
    PoseBuffer buffer;
    forwarding = 1;
    to->Evaluate(time, buffer.pose);
    forwarding = 0;
    const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
    for (int i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i)) {
            continue;
        }
        int rotation = i * 12 + 4;
        BlendQuaternion(weight, buffer.pose + rotation, pose + rotation, pose + rotation);
        int index = i * 12;
        int translation = index + 8;
        BlendTranslation(weight, buffer.pose + translation, pose + translation, pose + translation);
    }
}

void Transition::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("Transition (0x%08x)\n", this);
    if (from.IsValid()) {
        DumpPrefix(depth);
        DebugMsg("PREV:\n");
        from->Dump(depth + 1);
    }
    if (to.IsValid()) {
        DumpPrefix(depth);
        DebugMsg("NEXT:\n");
        to->Dump(depth + 1);
    }
}

void Transition::HandleMessage() {
    if (forwarding)
        parent->HandleMessage();
}

void Transition::HandlePose(unsigned int pose) {
    if (forwarding) {
        SetCorePose(pose);
        parent->HandlePose(pose);
    }
}

void Transition::HandleRotation(float rotation) {
    if (forwarding)
        parent->HandleRotation(rotation);
}

void Transition::HandleCycleEnd() {
    if (forwarding)
        parent->HandleCycleEnd();
}

void Transition::HandleAnimDuration(float duration) {
    if (forwarding)
        parent->HandleAnimDuration(duration);
}

void Transition::Promote(Pointer<Task> &task) {
    if (forwarding) {
        to = task;
        to->Reparent(this);
    } else {
        from = task;
        from->Reparent(this);
    }
}

} // namespace Character
} // namespace EALA
