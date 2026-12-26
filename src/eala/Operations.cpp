// AI-assisted reconstruction of the character operation tree, source/Character/Operations.cpp; see docs/Animation.md.
#include "profile.h"
#include <algorithm>
#include <vector>
#include <math.h>
#include <stdlib.h>
#include "CharacterOperation.h"
#include "RegisterSerializable.h"

RegisterSerializable<EALA::Character::AnimationOperation> g_registerAnimationOperation;
RegisterSerializable<EALA::Character::MessageOperation> g_registerMessageOperation;
RegisterSerializable<EALA::Character::TransitionOperation> g_registerTransitionOperation;
RegisterSerializable<EALA::Character::CompoundOperation> g_registerCompoundOperation;
RegisterSerializable<EALA::Character::SequenceOperator> g_registerSequenceOperator;
RegisterSerializable<EALA::Character::RandomOperator> g_registerRandomOperator;
RegisterSerializable<EALA::Character::SelectionOperator> g_registerSelectionOperator;
RegisterSerializable<EALA::Character::MatrixBlendOperator> g_registerMatrixBlendOperator;
RegisterSerializable<EALA::Character::LinearBlendOperator> g_registerLinearBlendOperator;
RegisterSerializable<EALA::Character::TurnOperator> g_registerTurnOperator;
RegisterSerializable<EALA::Character::ScriptOperator> g_registerScriptOperator;
RegisterSerializable<EALA::Character::AuthoredTransitionOperator> g_registerAuthoredTransitionOperator;
RegisterSerializable<EALA::Character::SimpleOperand> g_registerSimpleOperand;
RegisterSerializable<EALA::Character::WeightedOperand> g_registerWeightedOperand;
RegisterSerializable<EALA::Character::MatrixBlendOperand> g_registerMatrixBlendOperand;
RegisterSerializable<EALA::Character::TurnOperand> g_registerTurnOperand;

namespace EALA {
namespace Character {

unsigned int AnimationOperation::size_of(int opcodes) {
    return sizeof(AnimationOperation) + _STL::max(1, opcodes - 1) * sizeof(Opcode);
}

// Plays the animation a random number of times from the inclusive range, with the operation's opcodes.
Resource::Pointer<Task> AnimationOperation::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent) {
    unsigned int range = maxLoops - minLoops + 1;
    unsigned int loops = minLoops + rand() % range;
    Resource::Pointer<Playback> playback = Playback::Create(state, substate, parent, animation, name.text, 0.0f, loops);
    playback->AssignOpcodes(opcodeCount, opcodes);
    return playback;
}

} // namespace Character
} // namespace EALA

Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::Opcode &opcode) {
    stream << opcode.frame << opcode.kind << opcode.argument << opcode.field_06;
    return stream;
}

namespace EALA {
namespace Character {

void AnimationOperation::Serialize(Serialize::Any &stream) {
    stream << minLoops << maxLoops << animation;
    stream << name;
    stream << opcodeCount;
    for (unsigned int i = 0; i < opcodeCount; i++)
        stream << opcodes[i];
}

Resource::Pointer<Task> MessageOperation::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent) {
    return Message::Create(state, substate, parent);
}

void MessageOperation::Serialize(Serialize::Any &) {}

Resource::Pointer<Task> TransitionOperation::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent) {
    return Jump::Create(state, substate, parent, target, blendFrames);
}

void TransitionOperation::Serialize(Serialize::Any &stream) {
    stream << target << blendFrames;
    stream << name;
}

CompoundOperation::~CompoundOperation() {
    delete op;
    op = 0;
    for (unsigned int i = 0; i < (unsigned int)operandCount; i++) {
        delete operands[i];
        operands[i] = 0;
    }
}

unsigned int CompoundOperation::size_of(int operands) {
    return sizeof(CompoundOperation) + (operands - 1) * sizeof(Operation::Operand *);
}

Resource::Pointer<Task> CompoundOperation::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent) {
    return op->Eval(state, substate, parent, operandCount, operands);
}

bool CompoundOperation::IsAuthoredTransition(unsigned int fromPose, unsigned int toPose) {
    return op->IsAuthoredTransition(fromPose, toPose);
}

void CompoundOperation::Serialize(Serialize::Any &stream) {
    stream << operandCount;
    stream << (Serializable *&)op;
    for (unsigned int i = 0; i < (unsigned int)operandCount; i++)
        stream << (Serializable *&)operands[i];
}

// Links each task into a sequence, handing message and jump tasks the task before them.
Resource::Pointer<Task> SequenceOperator::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                               int count, Operation::Operand **operands) {
    Resource::Pointer<Sequence> sequence = Sequence::Create(state, substate, parent);
    Task *sequenceTask = sequence;
    Resource::Pointer<Task> previous;
    for (int i = 0; i < count; i++) {
        Resource::Pointer<Task> task = operands[i]->operation->Eval(state, substate, sequenceTask);
        sequence->AddTask(task);
        if (task->AsMessage()) {
            task->AsMessage()->Assign(previous);
            if (previous.IsValid())
                previous->Reparent(task);
        }
        if (task->AsJump()) {
            task->AsJump()->Assign(previous);
            if (previous.IsValid())
                previous->Reparent(task);
        }
        previous = task;
    }
    if (count == 1) {
        previous->Reparent(parent);
        return previous;
    }
    return sequence;
}

void SequenceOperator::Serialize(Serialize::Any &) {}

// Picks an operand at random by weight, or uniformly when no operand has a weight.
Resource::Pointer<Task> RandomOperator::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                             int count, Operation::Operand **operands) {
    unsigned int total = 0;
    for (int i = 0; i < count; i++)
        total += operands[i]->AsWeightedOperand()->weight;
    unsigned int chosen;
    if (total == 0) {
        chosen = rand() % count;
    } else {
        unsigned int roll = rand() % total;
        chosen = 0;
        while (chosen < (unsigned int)count && roll >= operands[chosen]->AsWeightedOperand()->weight) {
            roll -= operands[chosen]->AsWeightedOperand()->weight;
            chosen++;
        }
    }
    return operands[chosen]->operation->Eval(state, substate, parent);
}

void RandomOperator::Serialize(Serialize::Any &) {}

// A client value names the operand; an out-of-range value takes the first.
Resource::Pointer<Task> SelectionOperator::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                                int count, Operation::Operand **operands) {
    unsigned int index = (int)Choreographer::Current()->GetClient()->GetValue(script.text);
    if (index >= (unsigned int)count)
        index = 0;
    return operands[index]->operation->Eval(state, substate, parent);
}

void SelectionOperator::Serialize(Serialize::Any &stream) { stream << script; }

unsigned int MatrixBlendOperator::size_of(int weights) {
    return sizeof(MatrixBlendOperator) + (weights - 1) * sizeof(Weight);
}

Resource::Pointer<Task> MatrixBlendOperator::Eval(Resource::Pointer<State> &state, unsigned int substate,
                                                  Task *parent, int count, Operation::Operand **operands) {
    _STL::vector<MatrixBlend::SubTaskInfo> tasks;
    tasks.reserve(count);
    for (int i = 0; i < count; i++) {
        MatrixBlend::SubTaskInfo info;
        info.x = operands[i]->AsMatrixBlendOperand()->x;
        info.y = operands[i]->AsMatrixBlendOperand()->y;
        info.task = operands[i]->operation->Eval(state, substate, parent);
        tasks.push_back(info);
    }
    const char *row = rowName.text;
    const char *column = columnName.text;
    return MatrixBlend::Create(state, substate, parent, row, column, this, count, &tasks[0]);
}

void MatrixBlendOperator::Serialize(Serialize::Any &stream) {
    stream << rowName;
    stream << columnName;
    stream << weightCount;
    for (unsigned int i = 0; i < (unsigned int)weightCount; i++) {
        stream << weights[i].a;
        stream << weights[i].b;
        stream << weights[i].c;
    }
}

unsigned int LinearBlendOperator::size_of(int ranges) {
    return sizeof(LinearBlendOperator) + (ranges - 1) * sizeof(Range);
}

Resource::Pointer<Task> LinearBlendOperator::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                                  int count, Operation::Operand **operands) {
    _STL::vector<LinearBlend::SubTaskInfo> tasks;
    tasks.reserve(count);
    for (int i = 0; i < count; i++) {
        LinearBlend::SubTaskInfo info;
        info.low = ranges[i].low;
        info.high = ranges[i].high;
        info.task = operands[i]->operation->Eval(state, substate, parent);
        tasks.push_back(info);
    }
    return LinearBlend::Create(state, substate, parent, name.text, count, &tasks[0]);
}

void LinearBlendOperator::Serialize(Serialize::Any &stream) {
    stream << name;
    stream << rangeCount;
    for (unsigned int i = 0; i < (unsigned int)rangeCount; i++) {
        stream << ranges[i].low;
        stream << ranges[i].high;
    }
}

// Picks the turn animation closest to the angle in the client's value and scales it to cover the angle.
Resource::Pointer<Task> TurnOperator::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                           int count, Operation::Operand **operands) {
    if (count <= 0)
        return 0;
    float wanted = Choreographer::Current()->GetClient()->GetValue(name.text);
    Operation::Operand *best = operands[0];
    float angle = best->AsTurnOperand()->angle;
    if (!(angle <= 0.5f))
        angle -= 1.0f;
    angle *= 6.2831855f;
    angle = -angle;
    float bestDelta = fabs(angle - wanted);
    for (int i = 1; i < count; i++) {
        angle = operands[i]->AsTurnOperand()->angle;
        if (!(angle <= 0.5f))
            angle -= 1.0f;
        angle *= 6.2831855f;
        angle = -angle;
        float delta = fabs(angle - wanted);
        if (!(delta >= bestDelta)) {
            best = operands[i];
            bestDelta = delta;
        }
    }
    Resource::Pointer<Turn> turn = Turn::Create(state, substate, parent);
    Resource::Pointer<Task> task = best->operation->Eval(state, substate, turn);
    if (task.IsValid()) {
        float from = best->AsTurnOperand()->GetTaskAngle(state, substate, parent);
        float duration = best->AsTurnOperand()->GetTaskDuration(state, substate, parent);
        turn->Assign(task, wanted, from, duration);
    }
    return turn;
}

void TurnOperator::Serialize(Serialize::Any &stream) { stream << name; }

Resource::Pointer<Task> ScriptOperator::Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                             int count, Operation::Operand **operands) {
    unsigned int index = Choreographer::Current()->GetClient()->EvaluateScript(script.text, script.length, "(unspecified)");
    if (index >= (unsigned int)count)
        index = 0;
    return operands[index]->operation->Eval(state, substate, parent);
}

void ScriptOperator::Serialize(Serialize::Any &stream) {
    stream << script.length;
    WriteScript(stream, SerializedScriptBlock(&script.text, script.text, script.length, 4));
}

Resource::Pointer<Task> AuthoredTransitionOperator::Eval(Resource::Pointer<State> &state, unsigned int substate,
                                                         Task *parent, int count, Operation::Operand **operands) {
    Resource::Pointer<State> authored = Choreographer::Current()->GetAuthoredTransitionState();
    for (int i = 0; i < count; i++) {
        WeightedOperand *operand = operands[i]->AsWeightedOperand();
        if (operand->weight == toPose) {
            Resource::Pointer<Task> task = operand->operation->Eval(state, substate, parent);
            if (task.IsValid() && task->AsJump())
                task = state->EvalSubstate(task->AsJump()->target, parent);
            return task;
        }
    }
    Resource::Pointer<Task> none(0);
    return none;
}

bool AuthoredTransitionOperator::IsAuthoredTransition(unsigned int fromPose, unsigned int toPose) {
    bool matches;
    if (fromPose != this->fromPose) {
        matches = false;
    } else {
        this->toPose = toPose;
        matches = true;
    }
    return matches;
}

void AuthoredTransitionOperator::Serialize(Serialize::Any &stream) {
    stream << fromPose << toPose;
}

void Operation::Operand::Serialize(Serialize::Any &stream) { stream << (Serializable *&)operation; }

void SimpleOperand::Serialize(Serialize::Any &stream) { Operand::Serialize(stream); }

void WeightedOperand::Serialize(Serialize::Any &stream) {
    Operand::Serialize(stream);
    stream << weight;
}

void MatrixBlendOperand::Serialize(Serialize::Any &stream) {
    Operand::Serialize(stream);
    stream << x << y;
}

float TurnOperand::GetTaskAngle(Resource::Pointer<State> &state, unsigned int substate, Task *parent) {
    if (!angleKnown) {
        if (operation) {
            Resource::Pointer<Task> task = operation->Eval(state, substate, parent);
            if (task.IsValid())
                taskAngle = task->GetTotalRootZAxisRotation();
        }
        angleKnown = 1;
    }
    return taskAngle;
}

// Stand-in. Proven: the original's constant pool has a 0.0f here, before GetTaskDuration's own, and no surviving
// function uses it, so the linker removed a function between ScriptOperator::Eval and
// GetTaskDuration. Guessed: its place directly before GetTaskDuration, its class, its name and everything else.
float TurnOperand::UnknownBeforeGetTaskDuration() { return 0.0f; }

float TurnOperand::GetTaskDuration(Resource::Pointer<State> &state, unsigned int substate, Task *parent) {
    float duration = 0.0f;
    if (operation) {
        Resource::Pointer<Task> task = operation->Eval(state, substate, parent);
        if (task.IsValid())
            duration = task->GetAnimDuration();
    }
    return duration;
}

void TurnOperand::Serialize(Serialize::Any &stream) {
    Operand::Serialize(stream);
    stream << angle;
}

} // namespace Character
} // namespace EALA
