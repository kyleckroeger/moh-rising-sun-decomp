// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "Screen.h"

extern float g_frameDel;

void ClearTimer() {
    g_frameDel = 1.0f;
    CScreen::ResetTimer();
}
