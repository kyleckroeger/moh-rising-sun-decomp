// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "EAGLRenderContext.h"

extern "C" unsigned int VIGetRetraceCount();
extern unsigned int g_WaitFrameNum;
extern volatile int g_bSwap;
extern int g_beginEndNestLevel;

static inline const int &MaxFrames(const int &a, const int &b) { return a < b ? b : a; }

int CScreenEAGL::Wait() {
    if (g_bSwap) {
        m_sFrameNum = VIGetRetraceCount();
        context->EndFrame();
        --g_beginEndNestLevel;
        context->BeginFrame();
        ++g_beginEndNestLevel;
    }
    int elapsed = m_sFrameNum - g_WaitFrameNum;
    g_WaitFrameNum = m_sFrameNum;
    return MaxFrames(elapsed, 1);
}
