// AI-assisted GR8E69 reconstruction. See docs/research/feng-packages.md.
#include "FEngine.h"

// Copy the corner through FEVector3's out-of-line assignment operator.
struct FECorner : FEVector3 {
    FECorner(const FEVector3 &other) { *(FEVector3 *)this = other; }
};

// FEMultMatrix writes the projected point into the beginning of this stack record.
// Its depth sort key has its own stack slot at +0x10. The record type is inferred.
struct FEProjection {
    FEVector3 point;
    union {
        float value;
        int bits;
    } depth __attribute__((aligned(8)));
};

void FEngine::RenderObject(FEObject *object, FEMatrix4 &view, unsigned short context) {
    FEObjData *data = (FEObjData *)object->data;
    if (data->visible) {
        FECorner corner(data->pivot);
        FEProjection projected;
        projected.point.x = projected.point.y = projected.point.z = 0.0f;
        corner += data->position;
        FEMultMatrix(&projected.point, &view, &corner);
        object->renderContext = context;
        if (!(projected.point.z <= 0.0f)) {
            projected.depth.value = projected.point.z;
            sorter.entries[sorter.count].object = object;
            sorter.entries[sorter.count].depthBits = projected.depth.bits;
            ++sorter.count;
        }
    }
}
