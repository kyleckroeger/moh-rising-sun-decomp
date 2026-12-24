// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "PauseMenu.h"

void WaitScreen();

// These entry points wait for three frames in GR8E69. No movie calls follow.
// Both reserve 336 bytes including the eight-byte linkage area. Local types are unknown.
void CPauseMenu::PlayHistoricalMovie() {
    unsigned char frameStorage[336 - 8];
    WaitScreen();
    WaitScreen();
    WaitScreen();
}

void CPauseMenu::PlayLettersMovie() {
    unsigned char frameStorage[336 - 8];
    WaitScreen();
    WaitScreen();
    WaitScreen();
}
