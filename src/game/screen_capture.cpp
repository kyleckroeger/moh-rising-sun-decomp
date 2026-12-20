// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "Screen.h"

void DebugMsg(const char *, ...);

int CScreen::CaptureCB() {
    DebugMsg("CScreen::CaptureCB() does nothing...\n");
    return 0;
}
