// AI-assisted reconstruction of source/Character/Sentinel.cpp; see docs/Animation.md.
#include "profile.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 16 * sizeof(EALA::Character::Sentinel);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_46_GLOBAL_.N.source_Character_Sentinel.cppKIaaaa.g_allocator") =
        EALA::Character::PoolAllocator("Task Pool (Sentinel)", size);
} // namespace

namespace EALA {
namespace Character {

void *Sentinel::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void Sentinel::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Resource::Pointer<Task> Sentinel::Create(Pointer<State> &state, unsigned int substate, Task *parent) {
    return new Sentinel(state, substate, parent);
}

Sentinel::Sentinel(Pointer<State> &state, unsigned int substate, Task *parent) : Task(state, substate, parent) {}

void Sentinel::EvalPose(float, float *pose) {
    if (pose) {
        const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
        Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton()->GetStillPose(pose, mask);
    }
}

void Sentinel::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("Sentinel\n");
}

} // namespace Character
} // namespace EALA
