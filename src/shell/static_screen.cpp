// AI-assisted reconstruction from GR8E69. Part of the original StaticScreen.cpp. The screen owns two
// loading-screen sprites and a small state block. Member names are inferred from these functions.
#include "CameraShake.h"
#include "StaticScreen.h"

class CScreen;
extern "C" void *DWI_alloc(const char *, int, int);

CStaticScreen::CStaticScreen() {
    screen = 0;
    progressBar = 0;
    icon = 0;
    frame = 0;
    state = 0;
    intro = LevelIntro;
}

CStaticScreen::~CStaticScreen() {
    if (icon)
        delete icon;
    if (progressBar)
        delete progressBar;
    if (state)
        delete state;
}

void CStaticScreen::Init(CScreen *newScreen) {
    StaticScreenState *current = state;
    screen = newScreen;
    if (!current) {
        state = (StaticScreenState *)DWI_alloc("source/shell/StaticScreen.cpp:109", 16, 1024);
        state->unknown0c = 0;
        name[0] = 0;
    }
}
