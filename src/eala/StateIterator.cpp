// AI-assisted reconstruction of source/Character/StateIterator.cpp; see docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 64 * sizeof(EALA::Character::StateIterator);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_51_GLOBAL_.N.source_Character_StateIterator.cppAPaaaa.g_allocator") =
        EALA::Character::PoolAllocator("StateIterator Pool", size);
} // namespace

namespace EALA {
namespace Character {

void *StateIterator::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void StateIterator::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Resource::Pointer<StateIterator> StateIterator::Alloc(Pointer<State> &state, unsigned int substate, Task *parent) {
    return new StateIterator(state, substate, parent);
}

StateIterator::StateIterator(Pointer<State> &state, unsigned int substate, Task *parent)
    : Task(state, substate, parent) {
    child = state->EvalSubstate(substate, this);
}

StateIterator::~StateIterator() {}

void StateIterator::Set(Pointer<State> &state, unsigned int substate, float time) {
    SetState(state);
    Set(substate, time);
}

void StateIterator::Set(unsigned int substate, float time) {
    SetSubstate(substate);
    unsigned int from = GetCorePose();
    Pointer<Task> next = GetState()->EvalSubstate(substate, this);
    unsigned int to = next->GetCorePose();
    Pointer<State> authored = Choreographer::Current()->GetAuthoredTransitionState();
    if (authored.IsValid() && from != to && from != 99 && to != 99) {
        Pointer<State> current = GetState();
        Pointer<Sequence> sequence = Sequence::Create(current, substate, this);
        Pointer<Task> transition = authored->FindAuthoredTransition(sequence, from, to);
        if (transition.IsValid()) {
            Pointer<Task> enter = Transition::Create(sequence, child, transition, time);
            Pointer<Task> leave = Transition::Create(sequence, transition, next, time);
            sequence->AddTask(enter);
            sequence->AddTask(leave);
            transition->Reparent(enter);
            child = sequence;
            return;
        }
    }
    child = Transition::Create(this, child, next, time);
}

void StateIterator::EvalPose(float time, float *pose) {
    Pointer<Task> keep(child);
    for (unsigned int depth = 0; !child->Busy(); depth++) {
        if (depth > 10) {
            Pointer<State> current(GetState());
            child = Sentinel::Create(current, substate, this);
            break;
        }
        child = child->GetState()->EvalSubstate(child->substate, this);
    }
    child->Evaluate(time, pose);
}

void StateIterator::HandleMessage() {
    if (parent.Get())
        parent->HandleMessage();
    else
        Choreographer::Current()->HandleMessage();
}

void StateIterator::HandleOpcode(Opcode &opcode) {
    if (parent.Get())
        parent->HandleOpcode(opcode);
    else
        Choreographer::Current()->HandleOpcode(opcode);
}

void StateIterator::HandlePose(unsigned int pose) {
    SetCorePose(pose);
    if (parent.Get())
        parent->HandlePose(pose);
}

void StateIterator::HandleRotation(float rotation) {
    if (parent.Get())
        parent->HandleRotation(rotation);
    else
        Choreographer::Current()->HandleRotation(rotation);
}

void StateIterator::HandleCycleEnd() {
    if (parent.Get())
        parent->HandleCycleEnd();
    else
        Choreographer::Current()->HandleCycleEnd();
}

void StateIterator::HandleAnimDuration(float duration) {
    if (parent.Get())
        parent->HandleAnimDuration(duration);
    else
        Choreographer::Current()->HandleAnimDuration(duration);
}

void StateIterator::Promote(Pointer<Task> &task) {
    task->Reparent(this);
    child = task;
}

void StateIterator::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("StateIterator\n");
    child->Dump(depth + 1);
}

} // namespace Character
} // namespace EALA
