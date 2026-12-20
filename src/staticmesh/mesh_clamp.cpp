// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "StaticMesh.h"
#include "EAGLModelShapes.h"
#include "TARExtension.h"
using namespace EAGL;
struct MeshParts {
    unsigned int unknown[8];
    Model *parts[2];
};

void CStaticMesh::SetAllShapesClamped() {
    for (int i = 0; i < 2; i++) {
        Model *model = reinterpret_cast<MeshParts *>(mesh)->parts[i];
        if (!model) {
            continue;
        }
        Model::ModelShape_iterator it = FirstShape(model), end = LastShape(model);
        for (; it != end; AdvanceShapeRecord(it.record)) {
            Model::TARList list = *it;
            for (Model::ModelShape::TAR_iterator t = list.begin(), last = list.end(); t != last;
                 ++t.index) {
                int offset = t.mask->GetBit(t.index) ? t.stride : 0;
                reinterpret_cast<TAR *>(t.items[t.index] + offset)->SetClampMode(CM_CLAMP);
            }
        }
    }
}
