// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {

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

} // namespace Character
} // namespace EALA
#endif
