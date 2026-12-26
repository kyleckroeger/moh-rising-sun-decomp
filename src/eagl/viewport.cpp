// EAGL's viewport on the GameCube: shapes, projections, clearing and the sphere test. See docs/Rendering.md.
#include "EAGLGCBuffer.h"
#include "EAGLRenderContext.h"
#include <math.h>
#include <dolphin/mtx.h>
#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/vi/vifuncs.h>

using namespace EAGL;
using namespace EAGLInternal;

extern const MATRIX4 identitymatrix4;

// These three are zero in the original's data. Their names are in the strings of Device::~Device, and nothing refers to them.
MATRIX4 *ViewPort::gpViewMatrix = 0;
MATRIX4 *ViewPort::gpProjectionMatrix = &gGlobalProjectionMatrix;
MATRIX4 *ViewPort::gpViewProjectionMatrix = &gGlobalViewProjectionMatrix;
MATRIX4 *ViewPort::gpModelMatrix = 0;
MATRIX4 *ViewPort::gpModelViewMatrix = 0;
MATRIX4 *ViewPort::gpModelViewProjectionMatrix = &gGlobalModelViewProjectionMatrix;
void *ViewPort::gpUnknown = 0;
ViewPort *ViewPortExtension::gpFirstViewPort = 0;
int ViewPortExtension::DEFAULT_BASE_VERBOSITY = 4;
namespace EAGLInternal {
MATRIX4 gGlobalProjectionMatrix = identitymatrix4;
MATRIX4 gGlobalViewMatrix;
MATRIX4 gGlobalModelMatrix;
MATRIX4 gGlobalModelViewMatrix;
MATRIX4 gGlobalViewProjectionMatrix;
MATRIX4 gGlobalModelViewProjectionMatrix;
}

// The original keeps these two with the initialized data, though their values are set at startup.
Colour ViewPortPrivate::gScreenColour __attribute__((section(".data"))) = Colour(0x12345678);
VerbosityControl ViewPortExtension::sVerbosityControl __attribute__((section(".data"))) = 4;

// Inferred: the clipped rectangle is kept as two corner points.
struct Point { float x, y; };

static inline float Radians(float degrees) {
    return degrees * 0.017453292f;
}

void ViewPort::SetShape(float x, float y, float width, float height, float near, float far) {
    float screenWidth, screenHeight;
    Point low, high;
    privateData.x = (int)x;
    privateData.y = (int)y;
    privateData.width = (int)width;
    privateData.height = (int)height;
    privateData.shapeZ[0] = near;
    privateData.shapeZ[1] = far;
    privateData.scissorX = 0;
    privateData.scissorY = 0;
    privateData.scissorWidth = (unsigned int)width;
    privateData.scissorHeight = (unsigned int)height;

    low.x = x; low.y = y; high.x = x + width; high.y = y + height;
    privateData.context->GetSize(screenWidth, screenHeight);
    if (low.x < 0.0f) low.x = 0.0f;
    if (low.y < 0.0f) low.y = 0.0f;
    if (high.x < 0.0f) high.x = 0.0f;
    if (high.y < 0.0f) high.y = 0.0f;
    if (low.x > screenWidth) low.x = screenWidth;
    if (low.y > screenHeight) low.y = screenHeight;
    if (high.x > screenWidth) high.x = screenWidth;
    if (high.y > screenHeight) high.y = screenHeight;
    if (low.x == 0.0f && low.y == 0.0f && high.x == screenWidth && high.y == screenHeight)
        privateData.fullScreen = 1;
    else
        privateData.fullScreen = 0;
    float clippedWidth = high.x - low.x, clippedHeight = high.y - low.y;
    if ((clippedWidth == width && clippedHeight == height) || clippedWidth * clippedHeight == 0.0f) {
        privateData.sideScale[0] = 1.0f;
        privateData.sideScale[1] = 1.0f;
        privateData.sideScale[2] = 1.0f;
        privateData.sideScale[3] = 1.0f;
    } else {
        float halfWidth = width * 0.5f, halfHeight = height * 0.5f;
        float cx = x + halfWidth, cy = y + halfHeight;
        privateData.sideScale[0] = (cx - low.x) / halfWidth;
        privateData.sideScale[1] = (high.x - cx) / halfWidth;
        privateData.sideScale[2] = (cy - low.y) / halfHeight;
        privateData.sideScale[3] = (high.y - cy) / halfHeight;
    }
    if (GetProjectionType() == 0)
        SetPerspective(privateData.fieldOfView, privateData.aspect,
                       privateData.nearClip, privateData.farClip);
}

void ViewPort::SetPerspective(float fov, float aspect, float near, float far) {
    privateData.fieldOfView = fov;
    privateData.aspect = aspect;
    privateData.nearClip = near;
    privateData.farClip = far;
    C_MTXPerspective(privateData.projectionMatrix, fov, 1.0f, near, far);
    privateData.projectionMatrix[1][1] *= aspect;
    privateData.modelMatrix.m[0][0] = privateData.projectionMatrix[0][0];
    privateData.modelMatrix.m[1][1] = privateData.projectionMatrix[1][1];
    privateData.modelMatrix.m[2][0] = privateData.projectionMatrix[0][2];
    privateData.modelMatrix.m[2][1] = privateData.projectionMatrix[1][2];
    privateData.modelMatrix.m[2][2] = privateData.projectionMatrix[2][2];
    privateData.modelMatrix.m[2][3] = -1.0f;
    privateData.modelMatrix.m[3][2] = privateData.projectionMatrix[2][3];
    privateData.modelMatrix.m[3][0] = 0.0f;
    privateData.modelMatrix.m[3][1] = 0.0f;
    privateData.modelMatrix.m[3][3] = 0.0f;
    GXSetProjection(privateData.projectionMatrix, GX_PERSPECTIVE);
    privateData.projectionType = 0;

    float slope = tanf(Radians(fov * 0.5f));
    float left = atanf(-slope * privateData.sideScale[0]);
    float right = atanf(slope * privateData.sideScale[1]);
    float top = atanf(slope * privateData.sideScale[2] / aspect);
    float bottom = atanf(-slope * privateData.sideScale[3] / aspect);
    privateData.sidePlanes[0].tangent = tanf(left);
    privateData.sidePlanes[0].sine = sinf(1.570796327f - left);
    privateData.sidePlanes[1].tangent = tanf(right);
    privateData.sidePlanes[1].sine = sinf(1.570796327f - right);
    privateData.sidePlanes[2].tangent = tanf(top);
    privateData.sidePlanes[2].sine = sinf(1.570796327f - top);
    privateData.sidePlanes[3].tangent = tanf(bottom);
    privateData.sidePlanes[3].sine = sinf(1.570796327f - bottom);
}

void ViewPort::GetShape(float &outX, float &outY, float &outWidth, float &outHeight, float &outNear, float &outFar) const {
    outX = privateData.x;
    outY = privateData.y;
    outWidth = privateData.width;
    outHeight = privateData.height;
    outNear = privateData.shapeZ[0];
    outFar = privateData.shapeZ[1];
}

// Stand-in for a function that the linker dropped. The numbers 0, -1 and 1 stand here in the pool; this use is a guess.
float ViewPort::UnknownSign(float value) {
    if (value < 0.0f)
        return -1.0f;
    return 1.0f;
}

void ViewPort::SetViewMatrix(const MATRIX4 &matrix) {
    privateData.viewMatrix = matrix;
    if (privateData.active)
        privateData.ReBegin();
}

void ViewPort::SetOrthographicScreenSpace(float near, float far) {
    privateData.fieldOfView = 0.0f;
    privateData.aspect = 0.75f;
    privateData.nearClip = near;
    privateData.farClip = far;
    C_MTXOrtho(privateData.projectionMatrix, 0.0f, privateData.height, 0.0f, privateData.width, near,
               far);
    privateData.modelMatrix.m[0][0] = privateData.projectionMatrix[0][0];
    privateData.modelMatrix.m[1][1] = privateData.projectionMatrix[1][1];
    privateData.modelMatrix.m[2][0] = 0.0f;
    privateData.modelMatrix.m[2][1] = 0.0f;
    privateData.modelMatrix.m[2][2] = privateData.projectionMatrix[2][2];
    privateData.modelMatrix.m[2][3] = 0.0f;
    privateData.modelMatrix.m[3][0] = privateData.projectionMatrix[0][3];
    privateData.modelMatrix.m[3][1] = privateData.projectionMatrix[1][3];
    privateData.modelMatrix.m[3][2] = privateData.projectionMatrix[2][3];
    privateData.modelMatrix.m[3][3] = 1.0f;
    privateData.projectionType = 1;
    GXSetProjection(privateData.projectionMatrix, GX_ORTHOGRAPHIC);
}

static inline RenderContext *ScreenContext(RenderContextBase *base) {
    if (!base->skipped)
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
        if (privateData.backgroundColour.packed == ViewPortPrivate::gScreenColour.packed)
            return;
        ViewPortPrivate::gScreenColour.packed = privateData.backgroundColour.packed;
        GXSetCopyClear(*(GXColor *)&ViewPortPrivate::gScreenColour, 0xffffff);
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

// Stand-in for a function that the linker dropped. A second 1 stands here in the pool; this use is a guess.
float ViewPort::UnknownScale() {
    return 1.0f;
}

void ViewPort::EndView() {
    privateData.context->privateData->SetCurrentViewPort(0);
    ViewPort *view = previous;
    privateData.active = 0;
    if ((unsigned int)view > 1)
        view->BeginView();
    previous = 0;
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

void ViewPort::SetGuardBandScale(float) {}

ViewPortExtension::ViewPortExtension(ViewPort *viewPort) : owner(viewPort) {}

ViewPortExtension::~ViewPortExtension() {}

void ViewPortPrivate::ReBegin() {
    owner->EndView();
    owner->BeginView();
}
