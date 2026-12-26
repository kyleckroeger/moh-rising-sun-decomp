#ifndef EAPAD_H
#define EAPAD_H
#include <dolphin/pad.h>

/* the controllers' state for the game, from vgPadStatus at each update (ipad.cpp) */
extern PADStatus gPadStatus[4];

int iPAD_init();
int iPAD_restore();
void iPAD_update();

#endif
