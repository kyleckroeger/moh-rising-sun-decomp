// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include <dolphin/mtx.h>
#include <dolphin/gx/GXTransform.h>
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

// These floats flank the aligned pool containing the signed dimension conversion.
static const float zero[1] __attribute__((section(".rodata.zero"))) = {0.0f};
static const float one[1] __attribute__((section(".rodata.one"))) = {1.0f};

void ViewPort::SetOrthographicScreenSpace(float near, float far) {
    privateData.fieldOfView = zero[0];
    privateData.aspect = 0.75f;
    privateData.nearClip = near;
    privateData.farClip = far;
    C_MTXOrtho(privateData.projectionMatrix, zero[0], privateData.height, zero[0], privateData.width, near,
               far);
    privateData.modelMatrix.m[0][0] = privateData.projectionMatrix[0][0];
    privateData.modelMatrix.m[1][1] = privateData.projectionMatrix[1][1];
    privateData.modelMatrix.m[2][0] = zero[0];
    privateData.modelMatrix.m[2][1] = zero[0];
    privateData.modelMatrix.m[2][2] = privateData.projectionMatrix[2][2];
    privateData.modelMatrix.m[2][3] = zero[0];
    privateData.modelMatrix.m[3][0] = privateData.projectionMatrix[0][3];
    privateData.modelMatrix.m[3][1] = privateData.projectionMatrix[1][3];
    privateData.modelMatrix.m[3][2] = privateData.projectionMatrix[2][3];
    privateData.modelMatrix.m[3][3] = one[0];
    privateData.projectionType = 1;
    GXSetProjection(privateData.projectionMatrix, GX_ORTHOGRAPHIC);
}
