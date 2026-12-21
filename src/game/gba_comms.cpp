// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include "GbaThread.h"

extern OSThread Thread[4];
extern u8 ThreadStack[4][4096];
extern unsigned int gPacketCounter;
extern u8 Pos[512];
void OpenCallback(GbaThreadParam *, void *);
void GBAComms_ResetPacketCounter();

void GBAComms_Init() {
    GBAInit();
    unsigned long now = OSGetTick();
    HostID = now;
    for (int i = 0; i < 4; ++i)
        GbaThreadInit(i, &Param[i], &Thread[i], ThreadStack[i] + 4096, 4096, 8, OpenCallback, 0, 0);
    GBAComms_ResetPacketCounter();
    unsigned long session = OSGetTick();
    SESSION_ID = session;
}

void GBAComms_IncPacketCounter() { ++gPacketCounter; }

void GBAComms_ResetPacketCounter() { gPacketCounter = OSGetTick() & 15; }

unsigned int GBAComms_GetPacketCounter() { return gPacketCounter; }

u8 *GBAComms_GetCommsBuffer() { return Pos; }
