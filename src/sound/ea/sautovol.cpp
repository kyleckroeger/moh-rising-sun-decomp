// SNDautovol: fade a sound's volume over `time` updates on every platform voice.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDGlobals.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);

extern "C" int SNDautovol(int handle, int time, int volume) {
    int voice = SNDVOICEI_get(handle);

    if (voice >= 0) {
        int key;

        if (time <= 0)
            time = 1;
        key = -1;
        while (iSNDpatchkey(voice, &key)) {
            SNDVOICEVIEW* entry = &sndgs.voices[key];

            entry->fadeTarget = volume << 16;
            entry->fadeRate = (entry->fadeTarget - entry->volume) / time;
        }
    }
    return voice;
}
