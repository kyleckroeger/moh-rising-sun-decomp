// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "EAGLMaterial.h"
#include "DrawContext.h"
#include "EAGLDynamicLoader.h"

void CScreenEAGL::Shutdown() {
    if (orthographic) {
        delete orthographic;
        orthographic = 0;
    }
    if (context) {
        device->DeleteRenderContext(context);
        context = 0;
    }
    if (loader) {
        delete loader;
        loader = 0;
    }
    if (device) {
        delete device;
        device = 0;
    }
}

CDrawContext *CScreenEAGL::GetOrthographicDrawContext() const {
    return orthographic;
}
