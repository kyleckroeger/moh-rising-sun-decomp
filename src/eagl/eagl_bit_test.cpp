// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLBitField.h"

bool EAGLInternal::BitField::GetBit(int index) const {
    if ((bytes[index / 8] >> (index & 7)) & 1)
        return true;
    return false;
}
