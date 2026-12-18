// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

// The low byte names the voice. The remaining bits distinguish successive owners.
int SNDVOICEI_get(int handle) {
    if (handle < 0)
        return -8;
    int voice = handle & 0xff;
    if (voice >= sndgs.voicecount)
        return -8;
    SNDVOICEVIEW *entry = &sndgs.voices[voice];
    if (!entry->state || entry->handle != handle)
        voice = -8;
    return voice;
}
