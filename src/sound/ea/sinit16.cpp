// MIXI_initunpack16: register the 16-bit PCM unpackers (init function and state size) with the
// mixer.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDMixer.h"
#include "SNDUnpack.h"

void SFILTER_unpackfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpacklfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackpfinit(void*, UNPACKINITPARAMS*);

// The formats are MIX_playinit's; each has an unpacker for once, looping and from packets.
extern "C" void MIXI_initunpack16(void) {
    sndmix.unpackInit[0][0] = SFILTER_unpackfinit;
    sndmix.unpackSize[0][0] = sizeof(UNPACKSTATE);
    sndmix.unpackInit[0][1] = SFILTER_unpacklfinit;
    sndmix.unpackSize[0][1] = sizeof(UNPACKLOOPSTATE);
    sndmix.unpackInit[0][2] = SFILTER_unpackpfinit;
    sndmix.unpackSize[0][2] = sizeof(UNPACKPSTATE);
}
