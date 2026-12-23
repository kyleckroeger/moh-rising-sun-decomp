// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include <math.h>
#include <dolphin/mtx.h>
#include <dolphin/gx/GXTransform.h>
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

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
