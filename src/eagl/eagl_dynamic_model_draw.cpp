// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

using namespace EAGL;
using namespace EAGLInternal;

void DynamicModel::Draw() {
    gGlobalModelMatrix = transform;
    Transform t;
    t.BuildMatrix(&gGlobalViewProjectionMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewProjectionMatrix = *(MATRIX4*)&t;
    t.BuildMatrix(&gGlobalViewMatrix);
    t.PrependMatrix(&gGlobalModelMatrix);
    gGlobalModelViewMatrix = *(MATRIX4*)&t;
    CurrentVariation = 0;
    if (RenderContextExtension::GetDebugTokenEnable())
        RenderContextExtension::SendDebugToken();
    GeoPrim::gLastIdentifier = 0;
    GeoPrim::gLastCompBlockIdx = -1;
    for (int i = 0; i < count; ++i) {
        if (arrays[i]) {
            arrays[i]->SetLocalMatrix(transform);
            arrays[i]->Draw(arrays[i]->unknown_34);
        } else {
            primitives[i]->method->draw(primitives[i]);
        }
    }
    if (RenderMethod::gCleanUpFunction) {
        RenderMethod::gCleanUpFunction();
        RenderMethod::gCleanUpFunction = 0;
    }
}
