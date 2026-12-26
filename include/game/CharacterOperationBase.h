// AI-assisted reconstruction of the serialized operation tree behind a character state; see docs/Animation.md.
// Class and method names come from the symbol table; member names and the helpers marked inferred are not recovered.
#ifndef MOH_CHARACTEROPERATIONBASE_H
#define MOH_CHARACTEROPERATIONBASE_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CharacterTasks.h"
#include "SerializeAny.h"
#include <stdlib.h>

// The small members are defined in the classes, as in the original. Units that are still fragments only see them
// declared, because the unit that owns the bodies is separate.
#ifdef GAME_WHOLE_FILE
#define IN_CLASS(body) body
#else
#define IN_CLASS(body) ;
#endif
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
    virtual ~Operator() IN_CLASS({})
    virtual Resource::Pointer<Task> Eval(Resource::Pointer<State> &state, unsigned int substate, Task *parent, int count,
                                         Operand **operands) = 0;
    virtual bool IsAuthoredTransition(unsigned int fromPose, unsigned int toPose);
};
class Operation::Operand : public Serializable {
  public:
    virtual void Serialize(Serialize::Any &stream);
#ifdef GAME_WHOLE_FILE
    virtual ~Operand() {
        delete operation;
        operation = 0;
    }
#else
    virtual ~Operand();
    void DeleteOperation() {
        delete operation;
        operation = 0;
    }
#endif
    virtual SimpleOperand *AsSimpleOperand() IN_CLASS({ return 0; })
    virtual WeightedOperand *AsWeightedOperand() IN_CLASS({ return 0; })
    virtual MatrixBlendOperand *AsMatrixBlendOperand() IN_CLASS({ return 0; })
    virtual TurnOperand *AsTurnOperand() IN_CLASS({ return 0; })
    Operation *operation; // +0x04
};
// Only these members release their text before destroying the base.
struct OwnedSerializedString : SerializedString {
#ifdef GAME_WHOLE_FILE
    ~OwnedSerializedString() {
        if (text)
            free(text);
        text = 0;
        length = 0;
    }
#else
    ~OwnedSerializedString();
#endif
};
} // namespace Character
} // namespace EALA
inline Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::OwnedSerializedString &value) {
    return stream << static_cast<EALA::Character::SerializedString &>(value);
}
#endif
