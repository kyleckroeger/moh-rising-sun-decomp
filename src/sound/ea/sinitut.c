// MIXI_initunpackmt: register the MT unpackers (init function and state size) with the mixer.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDMixer.h"
#include "SNDUnpack.h"

void SFILTER_unpackmtfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackmtlfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackmtpfinit(void*, UNPACKINITPARAMS*);

// The formats are MIX_playinit's; each has an unpacker for once, looping and from packets.
extern "C" void MIXI_initunpackmt(void) {
    sndmix.unpackInit[2][0] = SFILTER_unpackmtfinit;
    sndmix.unpackSize[2][0] = sizeof(UNPACKMTSTATE);
    sndmix.unpackInit[2][2] = SFILTER_unpackmtpfinit;
    sndmix.unpackInit[3][0] = SFILTER_unpackmtfinit;
    sndmix.unpackSize[2][2] = sizeof(UNPACKMTPACKETSTATE);
    sndmix.unpackInit[2][1] = SFILTER_unpackmtlfinit;
    sndmix.unpackSize[3][0] = sizeof(UNPACKMTSTATE);
    sndmix.unpackSize[2][1] = sizeof(UNPACKMTLSTATE);
    sndmix.unpackInit[3][2] = SFILTER_unpackmtpfinit;
    sndmix.unpackSize[3][2] = sizeof(UNPACKMTPACKETSTATE);
    sndmix.unpackInit[3][1] = SFILTER_unpackmtlfinit;
    sndmix.unpackSize[3][1] = sizeof(UNPACKMTLSTATE);
}
