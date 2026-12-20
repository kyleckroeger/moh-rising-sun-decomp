// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "EAGLRenderContext.h"

void CScreenEAGL::SetClear(bool value) {
    CScreen::SetClear(value);
    EAGL::RenderContextExtension::SetScreenClearOptimization(clear);
}
