// EAGL's viewport.cpp for every platform: the constructor, the destructor and the accessors. See docs/Rendering.md.
#include "EAGLRenderContext.h"

using namespace EAGL;
using namespace EAGLInternal;

static float fidentity[4][4] = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 1.0f},
};
static MATRIX4 *identity = (MATRIX4 *)fidentity;

// The startup function is named after this variable, so it is the first one here that other files can see. Nothing reads
// it. Model::DEFAULT_BASE_VERBOSITY is a constant 4 in read-only data; this one was probably the same, and dropped by the
// linker with the rest of the file's unused constants. The zero word after identity stands in for it here.
int ViewPort::DEFAULT_BASE_VERBOSITY = 0;
VerbosityControl ViewPort::sVerbosityControl(4);

ViewPort::ViewPort(RenderContextBase *context) : extension(this), privateData(this) {
    previous = 0;
    modelSphereCull = 0;
    privateData.modelMatrix = *identity;
    privateData.viewMatrix = *identity;
    privateData.viewProjectionMatrix = *identity;
    privateData.context = context;
}

void ViewPort::SetEnableModelSphereCull(int enable) {
    modelSphereCull = enable;
}

int ViewPort::GetEnableModelSphereCull() {
    return modelSphereCull;
}

ViewPort::~ViewPort() {}

int ViewPort::GetProjectionType() const {
    return privateData.projectionType;
}

void ViewPort::SetBackgroundColour(Colour colour) {
    privateData.backgroundColour = colour;
}
