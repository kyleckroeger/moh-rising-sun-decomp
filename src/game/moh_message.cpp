// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "Screen.h"
#include "EAGLMaterial.h"
#include "Shell.h"
#include <dolphin/mtx.h>

extern int g_beginEndNestLevel;
extern MATRIX4 identitymatrix4;
void SOUND_PauseAll(bool);
void WaitScreen();
void DrawMessage(int, int, const char *);

void TEMP_DisplayMessage(const char *first, const char *second, const char *third, const char *fourth) {
    CScreen *screen = CScreen::m_spScreen;
    int width = CScreen::m_sWidth;
    int height = CScreen::m_sHeight;
    bool clear = screen->GetClear();
    screen->SetClear(false);
    EAGL::RenderContext *context = EAGL::Device::Get()->GetCurrentRenderContext();
    EAGL::ViewPort *view = context->NewViewPort();
    // The original retains an ownership check even on this always-created path.
    bool ownsView = true;
    context->extensionData.EnableMotionBlur(0.0f, true);
    if (CScreen::m_sVideoMode == 1) {
        EAGL::Transform scale;
        scale.BuildScale(width * (1.0f / 640.0f), 1.0f, 1.0f, 1.0f);
        view->SetViewMatrix((const MATRIX4 &)scale);
    } else {
        view->SetViewMatrix(identitymatrix4);
    }
    view->SetShape(0.0f, 0.0f, width, height, 0.0f, 1.0f);
    view->SetOrthographicScreenSpace(0.0f, 1.0f);
    bool started = false;
    if (!g_beginEndNestLevel) {
        started = true;
        context->BeginFrame();
        ++g_beginEndNestLevel;
    }
    view->BeginView();
    view->ClearViewPort((EAGL::ClearFlags)7);
    EAGL::GeoPrimState state;
    state.extension.Use();
    if (CScreen::m_sVideoMode == 1) {
        Mtx44 projection;
        float left = (width - 660.0f) * 0.5f;
        C_MTXOrtho(projection, 0.0f, height, left, left + 660.0f, 0.0f, 1.0f);
        GXSetProjection(projection, GX_ORTHOGRAPHIC);
        GXSetCurrentMtx(GX_IDENTITY);
    }
    DrawMessage(width, 196, first);
    DrawMessage(width, 232, second);
    DrawMessage(width, 268, third);
    DrawMessage(width, 304, fourth);
    EAGL::TevStage::ResetToDefault();
    EAGL::GeoPrimStateExtension::gVertexFormat = 0;
    EAGL::GeoPrimStateExtension::gVertexDataType = 0;
    EAGL::GeoPrimStateExtension::gStateInitialized = false;
    state.extension.Use();
    view->EndView();
    WaitScreen();
    if (started) {
        context->EndFrame();
        --g_beginEndNestLevel;
    }
    if (ownsView)
        context->DeleteViewPort(view);
    for (int i = 0;; ++i) {
        CInputManager &input = g_inputMgr;
        if (i >= (unsigned char)input.GetNumPorts())
            break;
        input.SetFeedback(i, 0, 0, 0.0f, 0.0f);
        input.Update(1.0f);
    }
    SOUND_PauseAll(true);
    screen->SetClear(clear);
}
