// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

#if defined(DECOMP_COMPARE)
int SNDDRV_getmastervoice(int voice) {
    voice += sndgs.firstvoice;
    int master = sndgs.voices[voice].master;
    if (master != -1)
        voice = master;
    return voice;
}
#endif
