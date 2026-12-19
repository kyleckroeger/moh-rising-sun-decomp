// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterCollisionData.h"

using namespace EALA::Character;

// Keep the pointer slot by reference and round the payload including its terminator.
struct CollisionStringBlock {
    void *pointer;
    void *data;
    unsigned int size;
    unsigned int align;

    CollisionStringBlock(char *&p, unsigned int n, unsigned int alignment)
        : pointer(&p), data(p), size(n) {
        align = alignment;
        size = RoundUp(size, align);
    }
};

static inline void WriteName(Serialize::Any &stream, SerializedString &name) {
    stream << name.length;
    CollisionStringBlock block(name.text, name.length + 1, 4);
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
        stream << entries[i].words[0];
        stream << entries[i].words[1];
        stream << entries[i].words[2];
        stream << entries[i].words[3];
        stream << entries[i].words[4];
        stream << entries[i].words[5];
        stream << entries[i].words[6];
        stream << entries[i].words[7];
        stream << entries[i].words[8];
        stream << entries[i].words[9];
        stream << entries[i].words[10];
        stream << entries[i].words[11];
        stream << entries[i].words[12];
        stream << entries[i].words[13];
        stream << entries[i].words[14];
        stream << entries[i].words[15];
        stream << entries[i].words[16];
        WriteName(stream, entries[i].name);
    }
}

unsigned int CollisionData::size_of(unsigned char count) {
    return 4 + count * sizeof(Entry);
}
