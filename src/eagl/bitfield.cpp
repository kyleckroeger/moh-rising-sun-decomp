// EAGL's packed flags. See docs/research/level-setup.md.
#include "EAGLBitField.h"
#include "EAGLMemory.h"

namespace EAGLInternal {
// Stands in for a function that the linker dropped. Only the label is left, the file's one string; that it allocated a field
// with it is a guess.
void *RemovedBitFieldAllocation(int bits) {
    return EAGLMalloc(BitField::GetMemoryImageSize(bits), "EAGLInternal::BitField");
}

bool BitField::GetBit(int index) const {
    if ((bytes[index / 8] >> (index & 7)) & 1)
        return true;
    return false;
}

int BitField::GetMemoryImageSize() const {
    return GetMemoryImageSize(count);
}

int BitField::GetMemoryImageSize(int bits) {
    return (bits + 7) / 8 + 2;
}

}
