// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

int SNDBANKI_findfreekey() {
    static unsigned char freekey = 0;
retry:
    if (!++freekey)
        ++freekey;
    for (int i = 0; i < sndgs.voicecount; ++i) {
        SNDVOICEVIEW* voice = &sndgs.voices[i];
        if (voice->state && voice->patch == freekey)
            goto retry;
    }
    return freekey;
}
