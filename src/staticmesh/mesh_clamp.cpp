// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "StaticMesh.h"
#include "EAGLModelShapes.h"
#include "TARExtension.h"
using namespace EAGL;
struct MeshParts {
    unsigned int unknown[8];
    Model *parts[2];
};

// Each record contains a name, count, TAR pointer array and padded variation mask.
static inline void Advance(int *&entry) {
    ++entry;
    int count = *entry;
    ++entry;
    entry += count;
    int bytes = ((EAGLInternal::BitField *)entry)->GetMemoryImageSize();
    entry += (bytes + 3) / 4;
}
static inline Model::ModelShape_iterator First(Model *m) {
    return Model::ModelShape_iterator(m->shapeDirectory, m->variation);
}
static inline Model::ModelShape_iterator Last(Model *m) {
    int *entry = m->shapeDirectory;
    int name = *entry;
    while (name) {
        Advance(entry);
        name = *entry;
    }
    return Model::ModelShape_iterator(entry, m->variation);
}
void CStaticMesh::SetAllShapesClamped() {
    for (int i = 0; i < 2; i++) {
        Model *model = reinterpret_cast<MeshParts *>(mesh)->parts[i];
        if (!model) {
            continue;
        }
        Model::ModelShape_iterator it = First(model), end = Last(model);
        for (; it != end; Advance(it.record)) {
            Model::TARList list = *it;
            for (Model::ModelShape::TAR_iterator t = list.begin(), last = list.end(); t != last;
                 ++t.index) {
                int offset = t.mask->GetBit(t.index) ? t.stride : 0;
                reinterpret_cast<TAR *>(t.items[t.index] + offset)->SetClampMode(CM_CLAMP);
            }
        }
    }
}
