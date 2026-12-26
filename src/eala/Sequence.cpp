// AI-assisted reconstruction of source/Character/Sequence.cpp; see docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 112 * sizeof(EALA::Character::Sequence);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_46_GLOBAL_.N.source_Character_Sequence.cppoRaaaa.g_allocator") =
        EALA::Character::PoolAllocator("Task Pool (Sequence)", size);
} // namespace

namespace EALA {
namespace Character {

void *Sequence::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void Sequence::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Sequence::Sequence(Pointer<State> &state, unsigned int substate, Task *parent) : Task(state, substate, parent), count(0) {}

Sequence::~Sequence() {}

Resource::Pointer<Sequence> Sequence::Create(Pointer<State> &state, unsigned int substate, Task *parent) {
    return new Sequence(state, substate, parent);
}

void Sequence::AddTask(Pointer<Task> task) { tasks[count++] = task; }

void Sequence::Pop() {
    Pointer<Task> keep(this);
    AttemptPromotion();
    for (unsigned int i = 0; i < count - 1; i++)
        tasks[i] = tasks[i + 1];
    tasks[--count] = Pointer<Task>();
}

void Sequence::AttemptPromotion() {
    if (count <= 1) {
        last = tasks[0];
        parent->Promote(last);
    }
}

int Sequence::Busy() {
    if (!count)
        return 0;
    if (!tasks[0]->Busy())
        Pop();
    return count != 0;
}

void Sequence::EvalPose(float time, float *pose) {
    if (count)
        tasks[0]->Evaluate(time, pose);
    else if (last.IsValid())
        last->Evaluate(time, pose);
}

void Sequence::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("Sequence\n");
    for (unsigned int i = 0; i < count; i++)
        tasks[i]->Dump(depth + 1);
}

void Sequence::Promote(Pointer<Task> &task) {
    tasks[0] = task;
    tasks[0]->Reparent(this);
    AttemptPromotion();
}

} // namespace Character
} // namespace EALA
