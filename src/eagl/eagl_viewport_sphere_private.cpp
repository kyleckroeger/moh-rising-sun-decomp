// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLRenderContext.h"
#include <dolphin/mtx.h>
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/vi/vifuncs.h>

using namespace EAGL;
using namespace EAGLInternal;

namespace EAGLInternal {
extern MATRIX4 gGlobalViewProjectionMatrix;
}

static inline RenderContext *ScreenContext(RenderContextBase *base) {
    if (!base->unknown_4)
        return (RenderContext *)base;
    return 0;
}

void ViewPort::BeginView() {
    if (!ViewPortExtension::gpFirstViewPort)
        ViewPortExtension::gpFirstViewPort = this;
    if (privateData.context->GetCurrentViewPort() &&
        privateData.context->GetCurrentViewPort()->privateData.active) {
        previous = privateData.context->GetCurrentViewPort();
        ViewPort *saved = previous->previous;
        previous->EndView();
        previous->previous = saved;
    }
    if (!previous)
        previous = (ViewPort *)1;
    privateData.active = 1;
    privateData.context->privateData->SetCurrentViewPort(this);
    Transform transform;
    transform.BuildMatrix(&privateData.viewMatrix);
    transform.AppendMatrix(&privateData.modelMatrix);
    privateData.viewProjectionMatrix = *(MATRIX4 *)&transform;
    gGlobalViewMatrix = privateData.viewMatrix;
    // Both globals receive the view matrix in this build.
    gGlobalViewProjectionMatrix = privateData.viewMatrix;

    float right, bottom;
    privateData.context->GetSize(right, bottom);
    RenderContext *context = ScreenContext(privateData.context);
    if (context && context->privateMembers.renderMode->field_rendering)
        GXSetViewportJitter(privateData.x, privateData.y, privateData.width, privateData.height,
                            privateData.shapeZ[0], privateData.shapeZ[1], VIGetNextField());
    else
        GXSetViewport(privateData.x, privateData.y, privateData.width, privateData.height,
                      privateData.shapeZ[0], privateData.shapeZ[1]);

    int left = privateData.x + privateData.scissorX;
    int top = privateData.y + privateData.scissorY;
    int viewRight = privateData.x + privateData.width;
    int viewBottom = privateData.y + privateData.height;
    int endX = left + privateData.scissorWidth;
    int endY = top + privateData.scissorHeight;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (viewRight < right)
        right = viewRight;
    if (viewBottom < bottom)
        bottom = viewBottom;
    if (endX < right)
        right = endX;
    if (endY < bottom)
        bottom = endY;
    GXSetScissor(left, top, right - left, bottom - top);
    if (!privateData.projectionType)
        GXSetProjection(privateData.projectionMatrix, GX_PERSPECTIVE);
    else
        GXSetProjection(privateData.projectionMatrix, GX_ORTHOGRAPHIC);
    privateData.EnactFogSettings();
}

union ClearPort {
    float position;
    unsigned int colour;
};
volatile ClearPort clearFifo __attribute__((address(0xcc008000)));

static inline void ClearPosition(float x, float y) {
    clearFifo.position = x;
    clearFifo.position = y;
    clearFifo.position = 0.9999999f;
}

void ViewPort::ClearViewPort(ClearFlags flags) {
    if (privateData.fullScreen && ViewPortExtension::gpFirstViewPort == this &&
        (flags & 3) == 3 && RenderContextExtension::GetScreenClearOptimization()) {
        if (privateData.backgroundColour.packed == ViewPortPrivate::gScreenColour)
            return;
        ViewPortPrivate::gScreenColour = privateData.backgroundColour.packed;
        GXSetCopyClear(*(GXColor *)&privateData.backgroundColour, 0xffffff);
    }
    Mtx44 projection;
    GXSetNumChans(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GeoPrimStateExtension::SetCurrentVertex(0x1200, 1);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GeoPrimStateExtension::SetAttributeFormat(5, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetCullMode(GX_CULL_NONE);
    C_MTXOrtho(projection, privateData.y, privateData.y + privateData.height,
               privateData.x, privateData.x + privateData.width, 0.0f, -1.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetCurrentMtx(GX_IDENTITY);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_FALSE);
    if (!(flags & ClearColour))
        GXSetColorUpdate(GX_FALSE);
    if (flags & ClearDepth)
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    else
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);

    GXBegin(GX_QUADS, GX_VTXFMT5, 4);
    ClearPosition(privateData.x, privateData.y);
    clearFifo.colour = privateData.backgroundColour.packed;
    ClearPosition(privateData.x + privateData.width, privateData.y);
    clearFifo.colour = privateData.backgroundColour.packed;
    ClearPosition(privateData.x + privateData.width, privateData.y + privateData.height);
    clearFifo.colour = privateData.backgroundColour.packed;
    ClearPosition(privateData.x, privateData.y + privateData.height);
    clearFifo.colour = privateData.backgroundColour.packed;
    GXEnd();

    GXSetColorUpdate(GX_TRUE);
    if (!privateData.projectionType)
        GXSetProjection(privateData.projectionMatrix, GX_PERSPECTIVE);
    else
        GXSetProjection(privateData.projectionMatrix, GX_ORTHOGRAPHIC);
    GeoPrimStateExtension::gStateInitialized = false;
}

bool ViewPort::IsSphereInView(const COORD3 &center, float radius) {
    COORD3 p;
    Transform view;
    Transform *transform = &view;
    transform->BuildMatrix(&EAGLInternal::gGlobalViewMatrix);
    transform->TransformPoint(center, p);
    float d = p.z + privateData.nearClip;
    if (d > radius)
        return false;
    d = p.z + privateData.farClip;
    d = -d;
    if (d > radius)
        return false;
    if (privateData.projectionType == 0) {
        d = p.z * privateData.sidePlanes[1].tangent + p.x;
        if (d > 0.0f) {
            d *= privateData.sidePlanes[1].sine;
            if (d > radius)
                return false;
        } else {
            d = p.z * privateData.sidePlanes[0].tangent + p.x;
            if (d < 0.0f) {
                d *= -privateData.sidePlanes[0].sine;
                if (d > radius)
                    return false;
            }
        }
        d = p.z * privateData.sidePlanes[2].tangent + p.y;
        if (d > 0.0f) {
            d *= privateData.sidePlanes[2].sine;
            if (d > radius)
                return false;
        } else {
            d = p.z * privateData.sidePlanes[3].tangent + p.y;
            if (d < 0.0f) {
                d *= -privateData.sidePlanes[3].sine;
                if (d > radius)
                    return false;
            }
        }
    }
    return true;
}
ViewPortPrivate::ViewPortPrivate(ViewPort *viewPort) {
    context = 0;
    projectionType = 1;
    backgroundColour.packed = 0;
    active = 0;
    unknown_194 = 0;
    next = 0;
    owner = viewPort;
    x = -1;
    y = -1;
    width = -1;
    height = -1;
    shapeZ[0] = -1.0f;
    shapeZ[1] = -1.0f;
    fieldOfView = -1.0f;
    aspect = -1.0f;
    nearClip = -1.0f;
    farClip = -1.0f;
    projectionMatrix[0][0] = 1.0f;
    projectionMatrix[0][1] = 0.0f;
    projectionMatrix[0][2] = 0.0f;
    projectionMatrix[0][3] = 0.0f;
    projectionMatrix[1][0] = 0.0f;
    projectionMatrix[1][1] = 1.0f;
    projectionMatrix[1][2] = 0.0f;
    projectionMatrix[1][3] = 0.0f;
    projectionMatrix[2][0] = 0.0f;
    projectionMatrix[2][1] = 0.0f;
    projectionMatrix[2][2] = 1.0f;
    projectionMatrix[2][3] = 0.0f;
    projectionMatrix[3][0] = 0.0f;
    projectionMatrix[3][1] = 0.0f;
    projectionMatrix[3][2] = 0.0f;
    projectionMatrix[3][3] = 1.0f;
}
void ViewPortPrivate::EnactFogSettings() {
    if (!context)
        return;
    RenderContextExtension *extension = context->extension;
    GXColor colour = *(const GXColor *)&extension->fogColour;
    if (extension->fogEnable) {
        GXSetFog((GXFogType)context->extension->fogMode, context->extension->fogStart, context->extension->fogEnd,
                 nearClip, farClip, colour);
        if (context->extension->fogRangeAdjust) {
            GXFogAdjTable table;
            GXInitFogAdjTable(&table, (unsigned short)width, projectionMatrix);
            int center = x + width / 2;
            if (center < 0)
                center = 0;
            GXSetFogRangeAdj(1, (unsigned short)center, &table);
        } else {
            GXSetFogRangeAdj(0, 0, 0);
        }
    } else {
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, colour);
    }
}
