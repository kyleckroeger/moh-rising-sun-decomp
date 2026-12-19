// Adapted from Frontline src/ea/slib.c (CC0) with Codex. See docs/research/frontline-audio.md.
#include "SoundGlobals.h"

void iSNDcalcvol(int voice) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];
    entry->outvolume = entry->soundvolume * (entry->volume >> 16) * (entry->envelope >> 16)
                       * (1.0f / (127 * 127 * 127));
    if (entry->keyscale)
        entry->outvolume = entry->outvolume * entry->keyscale[entry->key] * (1.0f / 127);
    if (entry->curve) {
        float index = entry->outvolume * 127.0f;
        int rounded = (int)(!(index < 0.0f) ? index + 0.5f : index - 0.5f);
        entry->outvolume = entry->curve[rounded];
    }
    entry->outvolume = entry->outvolume * (signed char)sndgs.mastervolume * (1.0f / 127);
}
