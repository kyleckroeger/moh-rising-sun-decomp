// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "MohLoader.h"
#include "BootClock.h"
#include "GCPADStatus.h"

extern "C" void PAD_update();
extern "C" long long OSGetTime();
extern int gotReset[4] asm("got_reset.9270");
extern unsigned int resetTime[4] asm("reset_time.9271");

void MohLoaderGc::CheckForControllerReset() {
    PAD_update();
    for (int i = 0; i < 4; ++i) {
        GCPADStatus pad = *PAD_getdataptr(i);
        if (pad.error == 0) {
            if ((pad.buttons & 0x1600) == 0x1600) {
                unsigned int now = OSGetTime() / (((BootClock *)0x80000000)->busClock / 4 / 1000);
                if (!gotReset[i])
                    resetTime[i] = now;
                if (now - resetTime[i] > 500) {
                    InvalidateGameData();
                    RequestReset();
                }
                gotReset[i] = 1;
            } else {
                gotReset[i] = 0;
            }
        }
    }
}
