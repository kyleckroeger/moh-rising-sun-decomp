// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"
#include "EAGLModel.h"

using namespace EAGL;
using namespace EAGLInternal;

void Model::CheckIfSafeToDelete() {
    if (RenderContext::gCurrentFrameNumber - lastFrame <= 1)
        RenderContextExtension::WaitForDrawsToComplete();
}
