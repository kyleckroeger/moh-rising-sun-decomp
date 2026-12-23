// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#if defined(DECOMP_COMPARE)
#include <math.h>
#include <dolphin/mtx.h>
#include <dolphin/gx/GXTransform.h>
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

// Inferred helper.
struct Rect {
    Rect(float l, float t, float r, float b) : left(l), top(t), right(r), bottom(b) {}
    float left, top, right, bottom;
};

static inline float Radians(float degrees) {
    return degrees * 0.017453292f;
}

void ViewPort::SetShape(float x, float y, float width, float height, float near, float far) {
    float screenWidth, screenHeight;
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

    Rect bounds(x, y, x + width, y + height);
    privateData.context->GetSize(screenWidth, screenHeight);
    if (bounds.left < 0.0f) bounds.left = 0.0f;
    if (bounds.top < 0.0f) bounds.top = 0.0f;
    if (bounds.right < 0.0f) bounds.right = 0.0f;
    if (bounds.bottom < 0.0f) bounds.bottom = 0.0f;
    if (bounds.left > screenWidth) bounds.left = screenWidth;
    if (bounds.top > screenHeight) bounds.top = screenHeight;
    if (bounds.right > screenWidth) bounds.right = screenWidth;
    if (bounds.bottom > screenHeight) bounds.bottom = screenHeight;
    privateData.fullScreen = bounds.left == 0.0f && bounds.top == 0.0f &&
                             bounds.right == screenWidth && bounds.bottom == screenHeight;
    float clippedWidth = bounds.right - bounds.left, clippedHeight = bounds.bottom - bounds.top;
    if ((clippedWidth == width && clippedHeight == height) || clippedWidth * clippedHeight == 0.0f) {
        privateData.sideScale[0] = 1.0f;
        privateData.sideScale[1] = 1.0f;
        privateData.sideScale[2] = 1.0f;
        privateData.sideScale[3] = 1.0f;
    } else {
        float halfWidth = width * 0.5f, halfHeight = height * 0.5f;
        float cx = x + halfWidth, cy = y + halfHeight;
        privateData.sideScale[0] = (cx - bounds.left) / halfWidth;
        privateData.sideScale[1] = (bounds.right - cx) / halfWidth;
        privateData.sideScale[2] = (cy - bounds.top) / halfHeight;
        privateData.sideScale[3] = (bounds.bottom - cy) / halfHeight;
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
#endif
