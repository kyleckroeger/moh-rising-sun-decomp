// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLMaterial.h"
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/mtx.h>

using namespace EAGL;
using namespace EAGLInternal;

union BlurPort {
    float value;
    unsigned int colour;
};
volatile BlurPort blurFifo __attribute__((address(0xcc008000)));

static inline void BlurVertex(float x, float y, unsigned int colour, float u, float v) {
    blurFifo.value = x;
    blurFifo.value = y;
    blurFifo.value = 0.0f;
    blurFifo.colour = colour;
    blurFifo.value = u;
    blurFifo.value = v;
}

void RenderContextPrivate::DrawMotionBlurPoly() {
    unsigned int colour = (unsigned int)(motionBlurAmount * 224.0f);
    if (!colour)
        return;
    colour |= 0xffffff00;
    motionBlurTAR->Use();
    TevStage stage;
    stage.Use(0);
    TevStage::SetNumActiveStages(1);
    TevStage::SetHardware();
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GeoPrimStateExtension::SetCurrentVertex(0x5200, 1);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetCullMode(GX_CULL_NONE);
    Mtx44 projection;
    C_MTXOrtho(projection, 0.0f, height, 0.0f, width, 0.0f, -1.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetCurrentMtx(GX_IDENTITY);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_COPY);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_FALSE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXBegin(GX_QUADS, GX_VTXFMT5, 4);
    BlurVertex(0.0f, 0.0f, colour, 0.0f, 0.0f);
    BlurVertex(width, 0.0f, colour, 1.0f, 0.0f);
    BlurVertex(width, height, colour, 1.0f, 1.0f);
    BlurVertex(0.0f, height, colour, 0.0f, 1.0f);
    GXEnd();
    GeoPrimStateExtension::gStateInitialized = false;
}

namespace {
// Retained diagnostic immediately preceding the frame-end float literal.
// No use of this string survives in the executable instructions.
extern const char frameBufferWarning[60] = "ASSERT - external frame buffer address is out of bounds\n";
}
