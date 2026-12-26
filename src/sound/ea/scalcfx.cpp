// SNDI_calcfxlevel: a voice's send level to an effect bus (bus level times the voice's two per-bus
// levels).
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDGlobals.h"

SNDFXBUS* SNDCTRLI_getfxbus(int group, int location);

void SNDI_calcfxlevel(int bus, int voice) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];
    SNDFXBUS* fx = SNDCTRLI_getfxbus(bus, entry->rendermode);

    entry->fxVolume[bus] = entry->fxSend[bus] * entry->fxLevel[bus] * fx->level >> 6;
}
