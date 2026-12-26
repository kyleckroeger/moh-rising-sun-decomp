// Adapted from Frontline src/ea/slib.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SNDGlobals.h"

void iSNDcalcvol(int voice) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];
    entry->outVolume = entry->soundVolume * (entry->volume >> 16) * (entry->envLevel >> 16)
                       * (1.0f / (127 * 127 * 127));
    if (entry->volLfo)
        entry->outVolume = entry->outVolume * entry->volLfo[entry->volLfoPhase] * (1.0f / 127);
    if (entry->volumeCurve) {
        float index = entry->outVolume * 127.0f;
        int rounded = (int)(!(index < 0.0f) ? index + 0.5f : index - 0.5f);
        entry->outVolume = entry->volumeCurve[rounded];
    }
    entry->outVolume = entry->outVolume * (signed char)sndgs.masterVolume * (1.0f / 127);
}
