// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#ifdef DECOMP_COMPARE
#include "PauseMenu.h"

void WaitScreen();

// These entry points wait for three frames in GR8E69. No movie calls follow.
void CPauseMenu::PlayHistoricalMovie() {
    WaitScreen();
    WaitScreen();
    WaitScreen();
}

void CPauseMenu::PlayLettersMovie() {
    WaitScreen();
    WaitScreen();
    WaitScreen();
}
#endif
