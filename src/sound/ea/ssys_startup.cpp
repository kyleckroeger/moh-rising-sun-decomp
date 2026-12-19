// AI-assisted adaptation of kyleckroeger's Frontline ssysinit.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundGlobals.h"
#include "SndOptions.h"

struct SNDBANKSLOT {
    struct BANKVER5 *header;
    unsigned int samples;
    unsigned char loading;
};

extern "C" {
extern char sndlibauthor[];
void *memset(void*, int, unsigned long);
void SNDSYS_entercritical();
void SNDSYS_leavecritical();
}
void SNDMEMI_init(void*, int);
void SNDI_randomseed(unsigned int);
void SNDI_mutexalloc();
void SNDI_mutexfree();
void *SNDMEMI_allocz(int);
int SNDPLATFORM_init();
int SNDPLATFORM_restore();
void SNDI_precalcaztospkrvol();

// The caller supplies a version argument. This build never reads it.
extern "C" int SNDSYSI_init(void *memory, int size, int) {
    int result;
    sndlibauthor[0] = 'S';
    int inited = (signed char)sndgs.inited;
    if (inited)
        return 0;
    memset(memory, 0, size);
    SNDMEMI_init(memory, size);
    if (!sndgs.voicecount) {
        result = SNDSYS_getopts((SNDSYSRECORDHEAD*)&sndgs);
        if (result < 0)
            return result;
        SNDSYS_setopts((SNDSYSRECORD*)&sndgs);
    }
    SNDI_randomseed(sndgs.randomseed);
    SNDI_mutexalloc();
    sndgs.inited = 1;
    SNDSYS_entercritical();
    sndgs.voices = (SNDVOICEVIEW*)SNDMEMI_allocz(sndgs.voicecount * sizeof(SNDVOICEVIEW));
    sndgs.banks = (SNDBANKSLOT*)SNDMEMI_allocz(sndgs.bankcount * sizeof(SNDBANKSLOT));
    SNDSYS_leavecritical();
    sndgs.tick = 0;
    sndgs.mastervolume = 127;
    sndgs.userdataclients = 0;
    sndgs.clientcount = 0;
    sndgs.field178 = 0;
    result = SNDPLATFORM_init();
    if (result < 0) {
        SNDPLATFORM_restore();
        SNDI_mutexfree();
        sndgs.inited = 0;
        return result;
    }

    // Angles for stereo through six-channel layouts, in 16-bit turns.
    if (sndgs.channels == 2) {
        sndgs.channelmap[1][0] = 0xc000;
        sndgs.channelmap[1][1] = 0x4000;
    } else {
        sndgs.channelmap[1][0] = 0xe000;
        sndgs.channelmap[1][1] = 0x2000;
    }
    sndgs.channelmap[2][0] = sndgs.pan[3][2];
    sndgs.channelmap[2][1] = sndgs.pan[3][0];
    sndgs.channelmap[2][2] = sndgs.pan[3][1];
    sndgs.channelmap[3][0] = 0xe000;
    sndgs.channelmap[3][1] = 0x2000;
    sndgs.channelmap[3][2] = 0xa000;
    sndgs.channelmap[3][3] = 0x6000;
    sndgs.channelmap[4][0] = 0xe000;
    sndgs.channelmap[4][1] = 0;
    sndgs.channelmap[4][2] = 0x2000;
    sndgs.channelmap[4][3] = 0xa000;
    sndgs.channelmap[4][4] = 0x6000;
    sndgs.channelmap[5][0] = 0xe000;
    sndgs.channelmap[5][1] = 0;
    sndgs.channelmap[5][2] = 0x2000;
    sndgs.channelmap[5][3] = 0xa000;
    sndgs.channelmap[5][4] = 0x6000;
    sndgs.channelmap[5][5] = 0;
    SNDI_precalcaztospkrvol();
    return 0;
}
