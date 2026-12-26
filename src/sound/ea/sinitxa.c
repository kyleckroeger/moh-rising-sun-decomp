// MIXI_initunpackxa: register the XA ADPCM unpackers (init function and state size) with the mixer.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDMixer.h"
#include "SNDUnpack.h"

void SFILTER_unpackxafinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackxalfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackxapfinit(void*, UNPACKINITPARAMS*);

// The formats are MIX_playinit's; each has an unpacker for once, looping and from packets.
extern "C" void MIXI_initunpackxa(void) {
    sndmix.unpackInit[1][0] = SFILTER_unpackxafinit;
    sndmix.unpackSize[1][0] = sizeof(UNPACKXASTATE);
    sndmix.unpackSize[1][1] = sizeof(UNPACKXALOOPSTATE);
    sndmix.unpackInit[1][1] = SFILTER_unpackxalfinit;
    sndmix.unpackInit[1][2] = SFILTER_unpackxapfinit;
    sndmix.unpackSize[1][2] = sizeof(UNPACKXAPACKETSTATE);
}
