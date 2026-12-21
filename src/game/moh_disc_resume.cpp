// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "Screen.h"
#include "EAGLMaterial.h"

extern int g_beginEndNestLevel;
void SOUND_PauseAll(bool);
void WaitScreen();

void DiscErrorCleared() {
    EAGL::RenderContext *context = EAGL::Device::Get()->GetCurrentRenderContext();
    bool started = false;
    CScreen *screen = CScreen::m_spScreen;
    bool clear = screen->GetClear();
    screen->SetClear(true);
    if (!g_beginEndNestLevel) {
        started = true;
        context->BeginFrame();
        ++g_beginEndNestLevel;
    }
    WaitScreen();
    WaitScreen();
    if (started) {
        context->EndFrame();
        --g_beginEndNestLevel;
    }
    screen->SetClear(clear);
    SOUND_PauseAll(false);
}
