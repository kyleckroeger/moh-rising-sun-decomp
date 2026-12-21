// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#ifndef MOH_CHARACTEROPERATION_H
#define MOH_CHARACTEROPERATION_H
#pragma interface
#include "CharacterOperationBase.h"

namespace EALA {
namespace Character {
class AnimationOperation : public Operation {
  public:
    AnimationOperation(const Serializable::NoInit &);
    static unsigned int size_of(int opcodes);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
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
    MessageOperation(const Serializable::NoInit &);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
};
class TransitionOperation : public Operation {
  public:
    TransitionOperation(const Serializable::NoInit &);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    unsigned int target;           // +0x04
    unsigned int blendFrames;      // +0x08
    OwnedSerializedString name;         // +0x0c
};
#define MOH_OPERATOR_METHODS(Name)                                                                                     \
    Name(const Serializable::NoInit &);                                                                                \
    virtual void Serialize(Serialize::Any &stream);                                                                    \
    virtual unsigned int SizeOf() const;                                                                               \
    virtual const char *ClassName() const;                                                                             \
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent,         \
                                         int count, Operation::Operand **operands);
class SequenceOperator : public Operation::Operator {
  public:
    MOH_OPERATOR_METHODS(SequenceOperator)
};
class RandomOperator : public Operation::Operator {
  public:
    MOH_OPERATOR_METHODS(RandomOperator)
};
class SelectionOperator : public Operation::Operator {
  public:
    MOH_OPERATOR_METHODS(SelectionOperator)
    OwnedSerializedString script;       // +0x04; the name of the client value that picks the operand.
};
class MatrixBlendOperator : public Operation::Operator {
  public:
    MOH_OPERATOR_METHODS(MatrixBlendOperator)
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
    MOH_OPERATOR_METHODS(LinearBlendOperator)
    static unsigned int size_of(int ranges);
    OwnedSerializedString name;         // +0x04
    int rangeCount;                // +0x0c
    struct Range {
        float low, high;
    } ranges[1];                   // +0x10; allocated by size_of for the real count.
};
class TurnOperator : public Operation::Operator {
  public:
    MOH_OPERATOR_METHODS(TurnOperator)
    OwnedSerializedString name;         // +0x04; the name of the client value holding the wanted angle.
};
class ScriptOperator : public Operation::Operator {
  public:
    MOH_OPERATOR_METHODS(ScriptOperator)
    SerializedString script;       // +0x04
};
class AuthoredTransitionOperator : public Operation::Operator {
  public:
    MOH_OPERATOR_METHODS(AuthoredTransitionOperator)
    virtual bool IsAuthoredTransition(unsigned int fromPose, unsigned int toPose);
    unsigned int fromPose;         // +0x04
    unsigned int toPose;           // +0x08; recorded by IsAuthoredTransition and matched against operand weights.
};
#undef MOH_OPERATOR_METHODS
class SimpleOperand : public Operation::Operand {
  public:
    SimpleOperand(const Serializable::NoInit &);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
    virtual SimpleOperand *AsSimpleOperand();
};
class WeightedOperand : public Operation::Operand {
  public:
    WeightedOperand(const Serializable::NoInit &);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
    virtual WeightedOperand *AsWeightedOperand();
    unsigned int weight;           // +0x08
};
class MatrixBlendOperand : public Operation::Operand {
  public:
    MatrixBlendOperand(const Serializable::NoInit &);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
    virtual MatrixBlendOperand *AsMatrixBlendOperand();
    float x;                       // +0x08
    float y;                       // +0x0c
};
class TurnOperand : public Operation::Operand {
  public:
    TurnOperand(const Serializable::NoInit &);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
    virtual TurnOperand *AsTurnOperand();
    float GetTaskAngle(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    float GetTaskDuration(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    float angle;                   // +0x08; a fraction of a full turn.
    int angleKnown;                // +0x0c
    float taskAngle;               // +0x10
};
} // namespace Character
} // namespace EALA
#endif
