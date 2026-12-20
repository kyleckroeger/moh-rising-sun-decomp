// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#include "SoundGlobals.h"
#include <string.h>

extern SNDSPEAKERPAN snddownmixdefault[6];
extern SNDSPEAKERPAN snddownmix51to50[6];
extern SNDSPEAKERPAN snddownmix51to40[6];
extern SNDSPEAKERPAN snddownmix51to20[6];
extern SNDSPEAKERPAN snddownmix51to10[6];
extern SNDSPEAKERPAN snddownmix40to20[4];
extern SNDSPEAKERPAN snddownmix40to10[4];

void SNDDOWNMIX_inittables() {
    memcpy(sndgs.speakerpan[0], snddownmixdefault, sizeof(snddownmixdefault));
    memcpy(sndgs.speakerpan[1], snddownmix51to50, sizeof(snddownmix51to50));
    memcpy(sndgs.speakerpan[2], snddownmix51to40, sizeof(snddownmix51to40));
    memcpy(sndgs.speakerpan[3], snddownmix51to20, sizeof(snddownmix51to20));
    memcpy(sndgs.speakerpan[4], snddownmix51to10, sizeof(snddownmix51to10));
    memcpy(sndgs.speakerpan[5], snddownmix40to20, sizeof(snddownmix40to20));
    memcpy(sndgs.speakerpan[6], snddownmix40to10, sizeof(snddownmix40to10));
}
