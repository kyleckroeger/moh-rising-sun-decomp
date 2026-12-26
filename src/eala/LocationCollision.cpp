// LocationCollision.cpp, the whole file. See docs/Animation.md and docs/Collision.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "CharacterOperationBase.h"
#include "LocationCollision.h"

namespace EALA {
namespace Character {
CVolBox CollisionBox::GetVolumeBox() const {
    CVolBox box;
    box.SetCenter(CVector3(center[0], center[1], center[2]));
    box.SetBasis(CVector3(right[0], right[1], right[2]), CVector3(front[0], front[1], front[2]),
                 CVector3(up[0], up[1], up[2]));
    box.SetWidth(extent[0]);
    box.SetDepth(extent[1]);
    box.SetHeight(extent[2]);
    return box;
}

// Inferred: like SerializedBlock in CharacterOperationBase.h, but the code reads the text through a reference to it.
struct JointNameBlock {
    void *pointer;
    void *data;
    unsigned int size;
    unsigned int align;
    JointNameBlock(char *&text, unsigned int length, unsigned int alignment)
        : pointer(&text), data(text), size(length) {
        align = alignment;
        size = RoundUp(size, align);
    }
};
static inline void WriteName(Serialize::Any &stream, SerializedString &name) {
    stream << name.length;
    JointNameBlock block(name.text, name.length + 1, 4);
    if (stream.serialize_ptr(block.pointer, block.data)) {
        stream.start(block.data, block.size, block.align);
        stream.serialize(block.data, 1, block.size);
        stream.finish(block.data);
    }
}

void CollisionData::DoSerialize(Serialize::Any &stream) {
    stream << unknown_00;
    stream << count;
    for (unsigned char i = 0; i < count; ++i) {
        // The stream observes each four-byte transfer separately.
        stream << boxes[i].extent[0];
        stream << boxes[i].extent[1];
        stream << boxes[i].extent[2];
        stream << boxes[i].right[0];
        stream << boxes[i].right[1];
        stream << boxes[i].right[2];
        stream << boxes[i].front[0];
        stream << boxes[i].front[1];
        stream << boxes[i].front[2];
        stream << boxes[i].up[0];
        stream << boxes[i].up[1];
        stream << boxes[i].up[2];
        stream << boxes[i].center[0];
        stream << boxes[i].center[1];
        stream << boxes[i].center[2];
        stream << boxes[i].priority;
        stream << boxes[i].feature;
        WriteName(stream, boxes[i].joint);
    }
}

unsigned int CollisionData::size_of(unsigned char count) { return 4 + count * sizeof(CollisionBox); }
} // namespace Character
} // namespace EALA
