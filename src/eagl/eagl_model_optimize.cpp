// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"
#include "EAGLModel.h"

using namespace EAGL;
using namespace EAGLInternal;

namespace EAGLInternal {
void ModelConstructor(void *data, DynamicLoader *, const char *) {
    Model *model = (Model *)data;
    model->lastFrame = RenderContext::gCurrentFrameNumber - 5;
    model->Optimize();
}

void ModelDestructor(void *data) {
    ((Model *)data)->CheckIfSafeToDelete();
}
}

void Model::Optimize() {
    DrawWord *p = commands;
    if (p++->count)
        return;
    if (!groupCount) {
        int n = p++->count;
        int index = 0;
        while (n--)
            (p++)->primitive->Optimize(index++);
    } else {
        for (int i = 0; i < groupCount; ++i) {
            int index = 0;
            int n = p++->count;
            while (n--)
                (p++)->primitive->Optimize(index++);
        }
    }
}

void Model::Patch(Variation *data) {
    if (data && data->count > 0) {
        int n = data->count;
        Variation::Word *e = data->words;
        while (n--) {
            unsigned int *address = e++->target;
            *address = e++->value;
        }
    }
}
