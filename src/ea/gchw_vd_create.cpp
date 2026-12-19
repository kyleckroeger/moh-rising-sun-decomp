// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "VideoDriver.h"
#include "BigSwizzler.h"
#include "GCHWFrame.h"
#include "EAGLRenderContext.h"

inline void *GCHW_VD::operator new(unsigned int size) {
    return RCMP::rcmp_sys.allocate("", size, 0, 0, (int)RCMP::rcmp_sys.field8);
}

namespace RCMP {
VIDEO_DRIVER *EAGL_VD_create(DECODER *decoder, FRAME *frame, EAGL::Device *, EAGL::RenderContext *context) {
    void *buffer;
    GXRenderModeObj *mode;
    context->extensionData.GetXFBInformation(buffer, mode);
    return new GCHW_VD(decoder, frame, mode);
}
}

GCHW_VD::GCHW_VD(RCMP::DECODER *d, RCMP::FRAME *initial, GXRenderModeObj *mode) : VIDEO_DRIVER(d) {
    FrameImage *image = ((FrameView *)initial)->image;
    int w = image->width;
    int h = image->height;
    renderMode = mode;
    width = w;
    height = h;
    GXInitTexObjCI(Texture(textures, 0), 0, w, h, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE, 2);
    GXInitTexObjLOD(Texture(textures, 0), GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjCI(Texture(textures, 2), 0, w / 2, h / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE, 1);
    GXInitTexObjLOD(Texture(textures, 2), GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjCI(Texture(textures, 1), 0, w / 2, h / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE, 0);
    GXInitTexObjLOD(Texture(textures, 1), GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    swizzler = NEW_tBigYUVSwizzlerTexture(Texture(textures, 0), Texture(textures, 2), Texture(textures, 1));
    frame = 0;
    int left = (renderMode->fbWidth - w) / 2;
    int top = (renderMode->efbHeight - h) / 2;
    z = 0.0f;
    scaleX = 1.0f;
    scaleY = 1.0f;
    x = left;
    y = top;
    right = x + w;
    bottom = y + h;
}
