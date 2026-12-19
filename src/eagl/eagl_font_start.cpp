// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLFont.h"
#include <dolphin/gx/GXTransform.h>

#include "EAGLMaterial.h"
#include <dolphin/mtx.h>

using namespace EAGL;

void EAGLFont::startdraw(FONT *font) {
    FontDrawData *data = DrawData(font);
    viewport = Device::Get()->GetCurrentContext()->GetCurrentViewPort();
    savestate = GeoPrimStateExtension::gCurrentState;
    GeoPrimState state;
    state.SetPrimitiveType((PrimitiveType)GX_QUADS);
    state.SetCullEnable(false);
    if (!font->field4c) {
        state.extension.SetZWritesEnable(false);
        state.SetDepthTestMethod((DepthTestMethod)GX_ALWAYS);
    }
    state.extension.Use();
    projection = viewport->GetProjectionType();
    Mtx44 matrix;
    float unused, width, height;
    viewport->GetShape(unused, unused, width, height, unused, unused);
    if (!viewport->privateData.unknown_194) {
        C_MTXOrtho(matrix, 0.0f, height, 0.0f, width, 0.0f, 1.0f);
        GXSetProjection(matrix, GX_ORTHOGRAPHIC);
    }
    GXSetCurrentMtx(GX_IDENTITY);
    GeoPrimStateExtension::SetCurrentVertex(0x5200, 1);
    GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GeoPrimStateExtension::SetAttributeFormat(7, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    if (!font->field48)
        GXInitTexObjLOD(&data->states->texture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    else
        GXInitTexObjLOD(&data->states->texture, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    if (data->states->clut)
        GXLoadTlut(&data->states->palette, 0);
    GXLoadTexObj(&data->states->texture, GX_TEXMAP0);
}
