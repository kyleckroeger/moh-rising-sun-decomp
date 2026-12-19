// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

extern "C" SHAPE *SHAPE_create(int, int, int, int, int, int, int, int);

void RenderContextExtension::EnableMotionBlur(float amount, bool halfSize) {
    RenderContextPrivate *p = &context->privateMembers;
    int w, h;
    if (halfSize) {
        w = (int)(p->width * 0.5f);
        h = (int)(p->height * 0.5f);
    } else {
        w = (int)p->width;
        h = (int)p->height;
    }
    if (!p->motionBlurTAR) {
        SHAPE *shape = SHAPE_create(w, h, 16, 0, 0, 0, 0, 0);
        ((ShapeHeaderView *)shape)->flags |= 0x20000000;
        p->motionBlurTAR = new (EAGLMalloc(sizeof(TAR), 0)) TAR(shape);
    } else if (halfSize != p->motionBlurHalfSize) {
        MEM_free((void *)p->motionBlurTAR->GetShape());
        SHAPE *shape = SHAPE_create(w, h, 16, 0, 0, 0, 0, 0);
        ((ShapeHeaderView *)shape)->flags |= 0x20000000;
        p->motionBlurTAR->SwapShape(shape);
    }
    p->motionBlurHalfSize = halfSize;
    p->motionBlurAmount = amount;
}
