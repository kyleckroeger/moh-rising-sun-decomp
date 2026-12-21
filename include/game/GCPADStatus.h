// AI-assisted reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#ifndef GAME_GCPAD_STATUS_H
#define GAME_GCPAD_STATUS_H

struct GCPADStatus {
    unsigned short buttons;
    signed char stickX, stickY;
    signed char substickX, substickY;
    unsigned char left, right;
    unsigned char unknown08[2];
    signed char error;
};

extern "C" GCPADStatus *PAD_getdataptr(int);
void ClampStickSquare(GCPADStatus *, float &, float &, float);
void ClampSubstickSquare(GCPADStatus *, float &, float &, float);

#endif
