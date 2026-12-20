// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "EAGLModel.h"
#include "EAGLBitField.h"

namespace EAGL {
Model::ModelShape::TAR_iterator::TAR_iterator(char **base, int i, int n, int offset,
                                               EAGLInternal::BitField *bits)
    : items(base), index(i), count(n), stride(offset), mask(bits) {}

TAR &Model::ModelShape::TAR_iterator::operator*() const {
    int offset = mask->GetBit(index) ? stride : 0;
    return *(TAR *)(items[index] + offset);
}
}
