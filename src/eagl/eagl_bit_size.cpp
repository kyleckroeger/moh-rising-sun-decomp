// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLBitField.h"

int EAGLInternal::BitField::GetMemoryImageSize() const {
    return GetMemoryImageSize(count);
}

int EAGLInternal::BitField::GetMemoryImageSize(int bits) {
    return (bits + 7) / 8 + 2;
}
