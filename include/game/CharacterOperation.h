// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#ifndef MOH_CHARACTEROPERATION_H
#define MOH_CHARACTEROPERATION_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CharacterOperationBase.h"

// The small members are defined in the classes, as in the original: their names' strings are in the pool of every file
// that includes this header. Units that are still fragments only see them declared.
#ifdef GAME_WHOLE_FILE
#define IN_CLASS(body) body
#else
#define IN_CLASS(body) ;
#endif

namespace EALA {
namespace Character {
class AnimationOperation : public Operation {
  public:
    AnimationOperation(const Serializable::NoInit &) IN_CLASS({})
    static unsigned int size_of(int opcodes);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return size_of(opcodeCount); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::AnimationOperation"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    unsigned int minLoops;         // +0x04
    unsigned int maxLoops;         // +0x08
    unsigned int animation;        // +0x0c
    unsigned short opcodeCount;    // +0x10
    OwnedSerializedString name;         // +0x14
    Opcode opcodes[1];             // +0x1c; allocated by size_of for the real count.
};
class MessageOperation : public Operation {
  public:
    MessageOperation(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(MessageOperation); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::MessageOperation"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
};
class TransitionOperation : public Operation {
  public:
    TransitionOperation(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(TransitionOperation); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::TransitionOperation"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    unsigned int target;           // +0x04
    unsigned int blendFrames;      // +0x08
    OwnedSerializedString name;         // +0x0c
};
class CompoundOperation : public Operation {
  public:
    CompoundOperation(const Serializable::NoInit &) IN_CLASS({})
    virtual ~CompoundOperation();
    static unsigned int size_of(int operands);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return size_of(operandCount); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::CompoundOperation"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    virtual bool IsAuthoredTransition(unsigned int fromPose, unsigned int toPose);
    int operandCount;              // +0x04
    Operation::Operator *op;                // +0x08
    Operation::Operand *operands[1];         // +0x0c; allocated by size_of for the real count.
};
class SequenceOperator : public Operation::Operator {
  public:
    SequenceOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(SequenceOperator); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::SequenceOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
};
class RandomOperator : public Operation::Operator {
  public:
    RandomOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(RandomOperator); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::RandomOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
};
class SelectionOperator : public Operation::Operator {
  public:
    SelectionOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(SelectionOperator); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::SelectionOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
    OwnedSerializedString script;       // +0x04; the name of the client value that picks the operand.
};
class MatrixBlendOperator : public Operation::Operator {
  public:
    MatrixBlendOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return size_of(weightCount); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::MatrixBlendOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
    static unsigned int size_of(int weights);
    OwnedSerializedString rowName;      // +0x04
    OwnedSerializedString columnName;   // +0x0c
    int weightCount;               // +0x14
    struct Weight {
        int a, b, c; // Indices into the subtask array, used as a triangle by MatrixBlend::EvalPose.
    } weights[1];                  // +0x18; allocated by size_of for the real count.
};
class LinearBlendOperator : public Operation::Operator {
  public:
    LinearBlendOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return size_of(rangeCount); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::LinearBlendOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
    static unsigned int size_of(int ranges);
    OwnedSerializedString name;         // +0x04
    int rangeCount;                // +0x0c
    struct Range {
        float low, high;
    } ranges[1];                   // +0x10; allocated by size_of for the real count.
};
class TurnOperator : public Operation::Operator {
  public:
    TurnOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(TurnOperator); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::TurnOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
    OwnedSerializedString name;         // +0x04; the name of the client value holding the wanted angle.
};
class ScriptOperator : public Operation::Operator {
  public:
    ScriptOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(ScriptOperator); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::ScriptOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
    SerializedString script;       // +0x04
};
class AuthoredTransitionOperator : public Operation::Operator {
  public:
    AuthoredTransitionOperator(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(AuthoredTransitionOperator); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::AuthoredTransitionOperator"; })
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                         int count, Operation::Operand **operands);
    virtual bool IsAuthoredTransition(unsigned int fromPose, unsigned int toPose);
    unsigned int fromPose;         // +0x04
    unsigned int toPose;           // +0x08; recorded by IsAuthoredTransition and matched against operand weights.
};
class SimpleOperand : public Operation::Operand {
  public:
    SimpleOperand(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(SimpleOperand); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::SimpleOperand"; })
    virtual SimpleOperand *AsSimpleOperand() IN_CLASS({ return this; })
};
class WeightedOperand : public Operation::Operand {
  public:
    WeightedOperand(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(WeightedOperand); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::WeightedOperand"; })
    virtual WeightedOperand *AsWeightedOperand() IN_CLASS({ return this; })
    unsigned int weight;           // +0x08
};
class MatrixBlendOperand : public Operation::Operand {
  public:
    MatrixBlendOperand(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(MatrixBlendOperand); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::MatrixBlendOperand"; })
    virtual MatrixBlendOperand *AsMatrixBlendOperand() IN_CLASS({ return this; })
    float x;                       // +0x08
    float y;                       // +0x0c
};
class TurnOperand : public Operation::Operand {
  public:
    TurnOperand(const Serializable::NoInit &) IN_CLASS({})
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const IN_CLASS({ return sizeof(TurnOperand); })
    virtual const char *ClassName() const IN_CLASS({ return "EALA::Character::TurnOperand"; })
    virtual TurnOperand *AsTurnOperand() IN_CLASS({ return this; })
    float GetTaskAngle(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    float GetTaskDuration(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    float angle;                   // +0x08; a fraction of a full turn.
    int angleKnown;                // +0x0c
    float taskAngle;               // +0x10
};
} // namespace Character
} // namespace EALA
#endif
