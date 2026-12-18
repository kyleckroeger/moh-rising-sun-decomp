// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "LoopScreen.h"

extern int g_LoopState;
extern int g_bGameLoopDrawNeedsWait;
extern float g_frameDel;

void WaitScreen() {
    g_bGameLoopDrawNeedsWait = 0;
    g_LoopState = 3;
    g_screen.Flip();
    float tick = CScreen::m_sTickValue;
    g_frameDel = tick * g_screen.Wait();
}
