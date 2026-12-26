// The GameCube video driver of RCMP, the movie player (hwvideodisplaylist.cpp): draws a decoded frame as one quad.
// AI-assisted reconstruction from GR8E69. See docs/Rendering.md and docs/research/frontline-schedules.md.
#include "VideoDriver.h"
#include "BigSwizzler.h"
#include "GCHWFrame.h"
#include "EAGLRenderContext.h"
#include <dolphin/gx/GXBump.h>
#include <dolphin/gx/GXGet.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/os/OSCache.h>

inline void *GCHW_VD::operator new(unsigned int size) { return RCMP::rcmp_sys.Allocate("", size); }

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

void GCHW_VD::SetPosition(float newX, float newY, float newZ) {
    right = width * scaleX + newX;
    bottom = height * scaleY + newY;
    x = newX;
    y = newY;
    z = newZ;
}

void GCHW_VD::SetScale(float newX, float newY) {
    right = width * newX + x;
    scaleX = newX;
    scaleY = newY;
    bottom = height * newY + y;
}

GCHW_VD::~GCHW_VD() {
    DELETE_tBigYUVSwizzler(swizzler);
    if (frame)
        decoder->ReleaseFrame(frame);
}

extern "C" void PPCSync();
// Each FIFO vertex carries XYZ, a packed color and two texture coordinates.
union VideoPort {
    float value;
    unsigned int colour;
};

volatile VideoPort videoFifo __attribute__((address(0xcc008000)));

static inline void VideoVertex(float x, float y, float z, float u, float v) {
    videoFifo.value = x;
    videoFifo.value = y;
    videoFifo.value = z;
    videoFifo.colour = 0xffffffff;
    videoFifo.value = u;
    videoFifo.value = v;
}

void GCHW_VD::iDraw() {
    FrameImage *image = ((FrameView *)frame)->image;
    unsigned char *luma;
    if (image->flags & 0x10000000)
        luma = (unsigned char *)image + *(unsigned int *)(image + 1);
    else
        luma = (unsigned char *)(image + 1);
    int w = image->width;
    int h = image->height;
    unsigned int pixels = w * h;
    unsigned char *first = luma + pixels;
    unsigned char *second = first + (w / 2) * (h / 2);

    EAGL::GeoPrimState state;
    state.SetPrimitiveType((EAGL::PrimitiveType)GX_QUADS);
    state.SetCullEnable(false);
    state.extension.Use();
    GXSetCurrentMtx(GX_IDENTITY);
    EAGL::GeoPrimStateExtension::SetCurrentVertex(0x5200, 1);
    EAGL::GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    EAGL::GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    EAGL::GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

    DCFlushRangeNoSync(luma, pixels);
    DCFlushRangeNoSync(second, pixels / 4);
    DCFlushRangeNoSync(first, pixels / 4);
    GXInitTexObjCI(Texture(textures, 0), luma, w, h, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE, 2);
    GXInitTexObjLOD(Texture(textures, 0), GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjCI(Texture(textures, 2), second, w / 2, h / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE, 1);
    GXInitTexObjLOD(Texture(textures, 2), GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjCI(Texture(textures, 1), first, w / 2, h / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE, 0);
    GXInitTexObjLOD(Texture(textures, 1), GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    tBigYUVSwizzler_DrawSetup(swizzler, Texture(textures, 0), Texture(textures, 2), Texture(textures, 1));

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    unsigned int i;
    GXAttr attrs[] = {GX_VA_POS, GX_VA_CLR0, GX_VA_TEX0};
    GXCompCnt count[3];
    GXCompType type[3];
    unsigned char frac[3];
    for (i = 0; i < 3; ++i)
        GXGetVtxAttrFmt(GX_VTXFMT0, attrs[i], &count[i], &type[i], &frac[i]);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    PPCSync();
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    VideoVertex(x, y, z, 0.0f, 0.0f);
    VideoVertex(right, y, z, 1.0f, 0.0f);
    VideoVertex(right, bottom, z, 1.0f, 1.0f);
    VideoVertex(x, bottom, z, 0.0f, 1.0f);
    GXEnd();

    GXSetNumIndStages(0);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTevDirect(GX_TEVSTAGE3);
    GXSetTevDirect(GX_TEVSTAGE4);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    for (i = 0; i < 3; ++i)
        GXSetVtxAttrFmt(GX_VTXFMT0, attrs[i], count[i], type[i], frac[i]);
}

// GCHW_VD: showing a frame, redrawing the current one and the empty completion hook.
void GCHW_VD::Draw(RCMP::FRAME *newFrame) {
    if (frame)
        decoder->ReleaseFrame(frame);
    frame = newFrame;
    iDraw();
}

void GCHW_VD::ReDraw() {
    iDraw();
}

void GCHW_VD::CompleteDraw() {
}
