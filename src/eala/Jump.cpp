// AI-assisted reconstruction of source/Character/Jump.cpp; see docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 96 * sizeof(EALA::Character::Jump);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_42_GLOBAL_.N.source_Character_Jump.cppaKaaaa.g_allocator") =
        EALA::Character::PoolAllocator("Task Pool (Jump)", size);
} // namespace

namespace EALA {
namespace Character {

void *Jump::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void Jump::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Resource::Pointer<Jump> Jump::Create(Pointer<State> &state, unsigned int substate, Task *parent, unsigned int target,
                                     unsigned int blendFrames) {
    return new Jump(state, substate, parent, target, blendFrames);
}

Jump::Jump(Pointer<State> &state, unsigned int substate, Task *parent, unsigned int target, unsigned int blendFrames)
    : Task(state, substate, parent), target(target), blendFrames(blendFrames), evaluated(0) {}

int Jump::Busy() { return 1; }

void Jump::Assign(Pointer<Task> &task) { kept = task; }

void Jump::EvalPose(float time, float *pose) {
    static float PERIOD = 1.0f / 30.0f;
    if (kept.IsValid())
        SetCorePose(kept->GetCorePose());
    if (!evaluated) {
        evaluated = 1;
        if (!blendFrames) {
            Pointer<Task> next = GetState()->EvalSubstate(target, parent.Get());
            if (next.IsValid()) {
                parent->Promote(next);
                next->EvalPose(time, pose);
                return;
            }
        } else {
            float blend = blendFrames * PERIOD;
            ParentIterator()->Set(target, blend);
        }
    }
    if (kept.IsValid())
        kept->EvalPose(time, pose);
}

void Jump::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("Jump (to %d)\n", target);
    if (kept.IsValid()) {
        DumpPrefix(depth);
        DebugMsg("KEEPER:\n");
        kept->Dump(depth + 1);
    }
}

} // namespace Character
} // namespace EALA
