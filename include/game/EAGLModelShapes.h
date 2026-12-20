// Packed shape records have a name, a count, TAR pointers and a rounded bit field.
#ifndef GAME_EAGL_MODEL_SHAPES_H
#define GAME_EAGL_MODEL_SHAPES_H
#include "EAGLModel.h"
#include "EAGLBitField.h"

namespace EAGL {
inline int *NextShapeRecord(int *record) {
    int count = *++record;
    ++record;
    record += count;
    int bytes = ((EAGLInternal::BitField *)record)->GetMemoryImageSize();
    return record + (bytes + 3) / 4;
}

inline Model::ModelShape_iterator Model::shapeEnd() const {
    int *entry = shapeDirectory;
    while (*entry)
        entry = NextShapeRecord(entry);
    return ModelShape_iterator(entry, variation);
}

inline Model::ModelShape_iterator &Model::ModelShape_iterator::operator++() {
    record = NextShapeRecord(record);
    return *this;
}

inline Model::TARList Model::ModelShape_iterator::operator*() const {
    TARList list(record, stride);
    return list;
}

inline TAR *Model::ModelShape::TAR_iterator::current() const {
    if (index >= count)
        return (TAR *)items;
    int offset = mask->GetBit(index) ? stride : 0;
    return (TAR *)(items[index] + offset);
}

inline bool Model::ModelShape::TAR_iterator::operator!=(const TAR_iterator &other) const {
    TAR *left = current();
    return left != other.current();
}
}
#endif
