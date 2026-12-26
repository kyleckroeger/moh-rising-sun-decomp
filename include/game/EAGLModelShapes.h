// Packed shape records have a name, a count, TAR pointers and a rounded bit field.
#ifndef GAME_EAGL_MODEL_SHAPES_H
#define GAME_EAGL_MODEL_SHAPES_H
#include "EAGLModel.h"
#include "EAGLBitField.h"

namespace EAGL {
// Each record contains a name, count, TAR pointer array and padded variation mask.
static inline void AdvanceShapeRecord(int *&entry) {
    ++entry;
    int count = *entry;
    ++entry;
    entry += count;
    int bytes = ((EAGLInternal::BitField *)entry)->GetMemoryImageSize();
    entry += (bytes + 3) / 4;
}
static inline Model::ModelShape_iterator FirstShape(const Model *m) {
    return Model::ModelShape_iterator(m->shapeDirectory, m->variation);
}
static inline Model::ModelShape_iterator LastShape(const Model *m) {
    int *entry = m->shapeDirectory;
    int name = *entry;
    while (name) {
        AdvanceShapeRecord(entry);
        name = *entry;
    }
    return Model::ModelShape_iterator(entry, m->variation);
}

#ifdef GAME_WHOLE_FILE
// Behind its callers, which therefore call it: staticmesh.cpp and model.cpp emit weak copies.
inline Model::ModelShape_iterator::ModelShape_iterator(int *p, int variation) : record(p), stride(variation * 96) {}
#endif

inline Model::ModelShape_iterator Model::shapeEnd() const { return LastShape(this); }

inline Model::ModelShape_iterator &Model::ModelShape_iterator::operator++() {
    AdvanceShapeRecord(record);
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
