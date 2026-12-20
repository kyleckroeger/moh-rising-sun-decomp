// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "Screen.h"

extern "C" unsigned int VIGetRetraceCount();
extern unsigned int g_WaitFrameNum;

void CScreen::ResetTimer() {
    unsigned int &previous = g_WaitFrameNum;
    previous = VIGetRetraceCount();
    m_sFrameNum = previous + 1;
}
