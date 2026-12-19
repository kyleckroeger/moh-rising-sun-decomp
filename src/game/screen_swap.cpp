// AI-assisted GR8E69 reconstruction. See docs/research/frontline-review.md.
#include "Screen.h"
#include "Fader.h"

// Screen.cpp private storage. The retrace path can change the swap flag.
extern volatile int g_bSwap;
extern unsigned int g_WaitFrameNum;

int CScreen::Flip() {
    g_bSwap = 1;
    return 0;
}

int CScreen::Wait() {
    while (g_bSwap == 1) {}
    unsigned int elapsed = m_sFrameNum - g_WaitFrameNum;
    g_WaitFrameNum = m_sFrameNum;
    CFader::Update((float)elapsed);
    return elapsed;
}
