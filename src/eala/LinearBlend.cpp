// AI-assisted reconstruction of source/Character/LinearBlend.cpp; see docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterBlendMath.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 32 * sizeof(EALA::Character::LinearBlend);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_49_GLOBAL_.N.source_Character_LinearBlend.cpp6Daaaa.g_allocator") =
        EALA::Character::PoolAllocator("Task Pool (LinearBlend)", size);
} // namespace

namespace EALA {
namespace Character {

void *LinearBlend::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void LinearBlend::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Resource::Pointer<LinearBlend> LinearBlend::Create(Pointer<State> &state, unsigned int substate, Task *parent,
                                                   const char *name, int count, SubTaskInfo *tasks) {
    return new LinearBlend(state, substate, parent, name, count, tasks);
}

LinearBlend::LinearBlend(Pointer<State> &state, unsigned int substate, Task *parent, const char *name, int count,
                         SubTaskInfo *tasks)
    : Task(state, substate, parent), name(name), count(count) {
    lowIndex = highIndex = -1;
    for (unsigned int i = 0; i < this->count; i++)
        this->tasks[i] = tasks[i];
}

LinearBlend::~LinearBlend() {}

int LinearBlend::Busy() {
    if (lowIndex < 0)
        return 1;
    return tasks[0].task->Busy();
}

void LinearBlend::EvalPose(float time, float *pose) {
    if (!pose)
        return;
    float value = Choreographer::Current()->GetClient()->GetValue(name);
    for (unsigned int i = 0; i < count; i++) {
        if (value > tasks[i].high)
            continue;
        if (value >= tasks[i].low || i == 0) {
            tasks[i].task->Evaluate(time, pose);
            return;
        }
        lowIndex = i - 1;
        highIndex = i;
        PerformBlend(value, time, pose);
        return;
    }
    Choreographer::Current()->GetClient()->GetSkeleton()->SetStillPose(0);
}

void LinearBlend::PerformBlend(float weight, float time, float *pose) {
    EAGLAnim::Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton();
    for (unsigned int i = 0; i < count; ++i) {
        if (i != lowIndex && i != highIndex) {
            tasks[i].task->Evaluate(time, 0);
        }
    }
    // The target uses the incoming value directly as the weight.
    PoseBuffer buffer;
    tasks[lowIndex].task->Evaluate(time, pose);
    tasks[highIndex].task->Evaluate(time, buffer.pose);
    const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
    for (int i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i)) {
            continue;
        }
        int index = i * 12 + 4;
        // Quaternion and translation use opposite input orders here.
        BlendQuaternion(weight, pose + index, buffer.pose + index, pose + index);
        int translation = index + 4;
        BlendTranslation(weight, buffer.pose + translation, pose + translation, pose + translation);
    }
}

void LinearBlend::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("LinearBlend\n");
}

} // namespace Character
} // namespace EALA
