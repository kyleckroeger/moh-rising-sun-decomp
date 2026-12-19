// AI-assisted adaptation of kyleckroeger's Frontline snddrv.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundGlobals.h"
#include "SoundDriverWork.h"

// The AX voice carries the dropped channel's index as its user context.
struct _AXVPB {
    char pad00[20];
    int userContext;
};
void SNDDRV_freeaxvoice(int, int);

static inline int masterOf(int index, SNDVOICEVIEW* voice) {
    int master = voice->master;
    if (master == -1)
        return index;
    return master;
}

void SNDDRV_callbackdropvoice(void* data) {
    _AXVPB *dropped = (_AXVPB*)data;
    int index = dropped->userContext;
    SNDVOICEVIEW* voice = &sndgs.voices[index];
    voice = &sndgs.voices[masterOf(index, voice)];
    for (int i = 0; i < voice->count; i++) {
        if (snddrv.voices[voice->channels[i]].axvoice) {
            if (voice->channels[i] == dropped->userContext)
                SNDDRV_freeaxvoice(voice->channels[i], 1);
            else
                SNDDRV_freeaxvoice(voice->channels[i], 2);
            snddrv.voices[voice->channels[i]].playing = 0;
        }
    }
}
