// The sound system's options, start-up and shut-down (ssysinit.c). SNDSYS_getopts asks the platform for its output
// capabilities once, setting three default options and keeping a copy of the options as applied, and hands the caller
// the global record's options with the capability result. SNDSYS_setopts copies the caller's options in, applies the
// output settings and keeps the applied copy. SNDSYSI_init lays out the sound memory and starts the platform;
// SNDSYS_restore runs the module hooks, stops every voice, restores the platform and frees the voice and bank tables.
// AI-assisted reconstruction from GR8E69. Adapted from the Frontline decompilation's src/ea/ssysinit.c (CC0); see
// docs/research/frontline-mixer.md.
#include "SNDGlobals.h"
#include "SNDBank.h"

int SNDPLATFORM_outputcaps();
void SNDPLATFORM_outputset();
static int gotcaps = 0;

extern "C" int SNDSYS_getopts(SNDSYSTEM* out) {
    static int ret = 0;

    if (!gotcaps) {
        SNDSYSTEM* defaults;

        ret = SNDPLATFORM_outputcaps();
        gotcaps = 1;
        defaults = &sndgs;
        defaults->opts.bankCount = 16;
        defaults->opts.unknown4b = 90;
        defaults->opts.stealEqual = 1;
        defaults->opts.serviceRate = -1.0f;
        sndgs.applied = sndgs.opts;
    }
    *out = *&sndgs;
    return ret;
}

extern "C" int SNDSYS_setopts(SNDSYSTEM* options) {
    sndgs.opts = options->opts;
    sndgs.hooks = options->hooks;
    SNDPLATFORM_outputset();
    sndgs.applied = sndgs.opts;
    return 0;
}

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
    int inited = sndgs.running;
    if (inited)
        return 0;
    memset(memory, 0, size);
    SNDMEMI_init(memory, size);
    if (!sndgs.voiceCount) {
        result = SNDSYS_getopts(&sndgs);
        if (result < 0)
            return result;
        SNDSYS_setopts(&sndgs);
    }
    SNDI_randomseed(sndgs.opts.randomSeed);
    SNDI_mutexalloc();
    sndgs.running = 1;
    SNDSYS_entercritical();
    sndgs.voices = (SNDVOICEVIEW*)SNDMEMI_allocz(sndgs.voiceCount * sizeof(SNDVOICEVIEW));
    sndgs.banks = (SNDBANKSLOT*)SNDMEMI_allocz(sndgs.opts.bankCount * sizeof(SNDBANKSLOT));
    SNDSYS_leavecritical();
    sndgs.ticks = 0;
    sndgs.masterVolume = 127;
    sndgs.userdataclients = 0;
    sndgs.hzclients = 0;
    sndgs.serverclients = 0;
    result = SNDPLATFORM_init();
    if (result < 0) {
        SNDPLATFORM_restore();
        SNDI_mutexfree();
        sndgs.running = 0;
        return result;
    }

    // Angles for stereo through six-channel layouts, in 16-bit turns.
    if (sndgs.opts.speakers == 2) {
        sndgs.pan[1][0] = 0xc000;
        sndgs.pan[1][1] = 0x4000;
    } else {
        sndgs.pan[1][0] = 0xe000;
        sndgs.pan[1][1] = 0x2000;
    }
    sndgs.pan[2][0] = sndgs.opts.azimuths[3][2];
    sndgs.pan[2][1] = sndgs.opts.azimuths[3][0];
    sndgs.pan[2][2] = sndgs.opts.azimuths[3][1];
    sndgs.pan[3][0] = 0xe000;
    sndgs.pan[3][1] = 0x2000;
    sndgs.pan[3][2] = 0xa000;
    sndgs.pan[3][3] = 0x6000;
    sndgs.pan[4][0] = 0xe000;
    sndgs.pan[4][1] = 0;
    sndgs.pan[4][2] = 0x2000;
    sndgs.pan[4][3] = 0xa000;
    sndgs.pan[4][4] = 0x6000;
    sndgs.pan[5][0] = 0xe000;
    sndgs.pan[5][1] = 0;
    sndgs.pan[5][2] = 0x2000;
    sndgs.pan[5][3] = 0xa000;
    sndgs.pan[5][4] = 0x6000;
    sndgs.pan[5][5] = 0;
    SNDI_precalcaztospkrvol();
    return 0;
}

extern "C" {
int SNDfxinitbus(int bus, int level, int type, int param1, int param2);
void SNDstopall(void);
int SNDSYS_inited(void);
}

int SNDMEMI_restore();
void SNDMEMI_free(void* memory);
void SNDI_freespkrtable();

extern "C" int SNDSYS_restore(void) {
    int result;

    if (!SNDSYS_inited())
        return -14;
    SNDfxinitbus(0, 0, 0, -1, -1);
    if (sndgs.aemsRestore)
        sndgs.aemsRestore();
    if (sndgs.unknown1dc)
        sndgs.unknown1dc();
    if (sndgs.unknown1e0)
        sndgs.unknown1e0();
    if (sndgs.destroystreams)
        sndgs.destroystreams();
    if (sndgs.streamclient)
        sndgs.streamclient();
    SNDI_freespkrtable();
    SNDstopall();
    if (sndgs.removebank)
        sndgs.removebank(-1);
    SNDPLATFORM_restore();
    SNDSYS_entercritical();
    SNDMEMI_free(sndgs.voices);
    SNDMEMI_free(sndgs.banks);
    SNDSYS_leavecritical();
    result = SNDMEMI_restore();
    sndgs.running = 0;
    SNDI_mutexfree();
    return result;
}

extern "C" int SNDSYS_inited(void) {
    return sndgs.running;
}
