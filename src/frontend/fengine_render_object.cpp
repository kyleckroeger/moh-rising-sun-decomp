// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#ifdef DECOMP_COMPARE
#include "FEngine.h"
// Inferred: a vector copied through the out-of-line FEVector3 assignment when it is constructed.
struct FECorner : FEVector3 {
    FECorner(const FEVector3 &other) { *(FEVector3 *)this = other; }
};
void FEngine::RenderObject(FEObject *object, FEMatrix4 &view, unsigned short context) {
    FEObjData *data = (FEObjData *)object->data;
    if (data->visible) {
        FECorner corner(data->pivot);
        FEVector3 projected;
        projected.x = projected.y = projected.z = 0.0f;
        corner += data->position;
        FEMultMatrix(&projected, &view, &corner);
        object->renderContext = context;
        if (!(projected.z <= 0.0f)) {
            union { float value; int bits; } depth;
            depth.value = projected.z;
            sorter.entries[sorter.count].object = object;
            sorter.entries[sorter.count].depthBits = depth.bits;
            ++sorter.count;
        }
    }
}
#endif
