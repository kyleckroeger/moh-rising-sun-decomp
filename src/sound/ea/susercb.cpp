// User-data clients of the sound system: a callback list in sndgs. Render-mode selection is in srender.cpp.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDGlobals.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);

void SNDSYS_adduserdataclient(void (*client)(void*)) {
    if (sndgs.running) {
        sndgs.userdataclient[sndgs.userdataclients] = client;
        sndgs.userdataclients++;
    }
}

void SNDSYS_removeuserdataclient(void (*client)(void*)) {
    int i;

    SNDSYS_entercritical();
    for (i = 0; i < sndgs.userdataclients; i++) {
        if (sndgs.userdataclient[i] == client) {
            sndgs.userdataclients--;
            for (; i < sndgs.userdataclients; i++)
                sndgs.userdataclient[i] = sndgs.userdataclient[i + 1];
            break;
        }
    }
    SNDSYS_leavecritical();
}
}
