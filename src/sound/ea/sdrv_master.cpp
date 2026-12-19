// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

int SNDDRV_getmastervoice(int voice) {
    voice += sndgs.firstvoice;
    SNDVOICEVIEW *v = &sndgs.voices[voice];
    return v->master == -1 ? voice : v->master;
}
