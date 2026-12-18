// AI-assisted reconstruction of the serialized operation tree behind a character state; see docs/Animation.md.
// Class and method names come from the symbol table; member names and the helpers marked inferred are not recovered.
#ifndef MOH_CHARACTEROPERATIONBASE_H
#define MOH_CHARACTEROPERATIONBASE_H
#pragma interface
#include "CharacterTasks.h"
namespace Serialize {
// The stream base. Slot order and method names come from Serialize::In's table.
class Any {
  public:
    virtual ~Any() {}
    virtual void serialize(void *data, unsigned int size, unsigned int count) = 0;
    virtual int serialize_ptr(void *pointer, void *data) = 0;
    virtual void start(void *data, unsigned int size, unsigned int align) = 0;
    virtual void finish(void *data) = 0;
    virtual int in() const = 0;
    virtual int out() const = 0;
};
} // namespace Serialize
Serialize::Any &operator<<(Serialize::Any &stream, Serializable *&object);
template <class T> inline Serialize::Any &operator<<(Serialize::Any &stream, T &value) {
    stream.serialize(&value, sizeof(T), 1);
    return stream;
}
inline unsigned int RoundUp(const unsigned int &value, const unsigned int &alignment) {
    unsigned int rounded = value - 1;
    rounded += alignment;
    return rounded / alignment * alignment;
}
// Inferred: the arguments of one out-of-line block in the stream, with the size rounded up to the alignment.
struct SerializedBlock {
    void *pointer;
    void *data;
    unsigned int size;
    unsigned int align;
    SerializedBlock(void *pointer, void *data, unsigned int size, unsigned int alignment)
        : pointer(pointer), data(data), size(size) {
        align = alignment;
        this->size = RoundUp(this->size, align);
    }
};
inline Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::SerializedString &string) {
    stream << string.length;
    SerializedBlock block(&string.text, string.text, string.length + 1, 4);
    if (stream.serialize_ptr(block.pointer, block.data)) {
        stream.start(block.data, block.size, block.align);
        stream.serialize(block.data, 1, block.size);
        stream.finish(block.data);
    }
    return stream;
}
// Inferred: a script's text has no terminator in the stream, and the code shape differs from SerializedBlock's.
struct SerializedPointer {
    void *pointer;
    SerializedPointer(void *pointer) : pointer(pointer) {}
};
struct SerializedScriptBlock : SerializedPointer {
    void *data;
    unsigned int size;
    unsigned int align;
    SerializedScriptBlock(void *pointer, void *data, unsigned int size, unsigned int alignment)
        : SerializedPointer(pointer), data(data), size(size) {
        align = alignment;
        this->size = (this->size - 1 + align) / align * align;
    }
};
inline void WriteScript(Serialize::Any &stream, const SerializedScriptBlock &block) {
    if (stream.serialize_ptr(block.pointer, block.data)) {
        stream.start(block.data, block.size, block.align);
        stream.serialize(block.data, 1, block.size);
        stream.finish(block.data);
    }
}
Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::Opcode &opcode);
Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::Substate &substate);
Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::State &state);
namespace EALA {
namespace Character {
inline Operation::~Operation() {}
class SimpleOperand;
class WeightedOperand;
class MatrixBlendOperand;
class TurnOperand;
class Operation::Operator : public Serializable {
  public:
    virtual ~Operator();
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent, int count,
                                         Operand **operands) = 0;
    virtual bool IsAuthoredTransition(unsigned int fromPose, unsigned int toPose);
};
class Operation::Operand : public Serializable {
  public:
    virtual void Serialize(Serialize::Any &stream);
    virtual ~Operand();
    void DeleteOperation() {
        delete operation;
        operation = 0;
    }
    virtual SimpleOperand *AsSimpleOperand();
    virtual WeightedOperand *AsWeightedOperand();
    virtual MatrixBlendOperand *AsMatrixBlendOperand();
    virtual TurnOperand *AsTurnOperand();
    Operation *operation; // +0x04
};
// Only these members release their text before destroying the base.
struct OwnedSerializedString : SerializedString {
    ~OwnedSerializedString();
};

class CompoundOperation : public Operation {
  public:
    CompoundOperation(const Serializable::NoInit &);
    virtual ~CompoundOperation();
    static unsigned int size_of(int operands);
    virtual void Serialize(Serialize::Any &stream);
    virtual unsigned int SizeOf() const;
    virtual const char *ClassName() const;
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent);
    virtual bool IsAuthoredTransition(unsigned int fromPose, unsigned int toPose);
    int operandCount;              // +0x04
    Operation::Operator *op;                // +0x08
    Operation::Operand *operands[1];         // +0x0c; allocated by size_of for the real count.
};
} // namespace Character
} // namespace EALA
inline Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::OwnedSerializedString &value) {
    return stream << static_cast<EALA::Character::SerializedString &>(value);
}
#endif
