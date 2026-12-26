// SNDmastervol: set the master volume and recompute every playing voice.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDGlobals.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
}
void iSNDcalcvol(int);
void SNDPLATFORM_setvol(int);

extern "C" int SNDmastervol(int volume) {
    int i;

    SNDSYS_entercritical();
    sndgs.masterVolume = volume;
    for (i = 0; i < sndgs.voiceCount; i++) {
        SNDVOICEVIEW* entry = &sndgs.voices[i];

        if ((int)entry->state == 1 && entry->handle >= 0) {
            iSNDcalcvol(i);
            SNDPLATFORM_setvol(i);
        }
    }
    SNDSYS_leavecritical();
    return 0;
}
