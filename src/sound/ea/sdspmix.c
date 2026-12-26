// The DSP mixer's channels (sdspmix.c): the volume, pan and aux levels of each AX voice. A changed level is ramped: the update
// moves the target into the current value and gives AX the difference over a frame of 320 samples. The functions, AXVPB,
// SNDDRVMIXCHANNEL, __MIXChannel and numoutputchannels are named by the symbols; the record's members are inferred.
// AI-assisted reconstruction from GR8E69. Adapted from the Frontline decompilation (CC0); see docs/research/frontline-mixer.md.
#include <dolphin/ax.h>
#include "SNDGlobals.h"

struct SNDDRVMIXCHANNEL {
    AXVPB* voice;
    unsigned long mode;
    int volume;
    int field0C;
    int field10;
    char field14[16];
    unsigned short v;
    unsigned short v1;
    unsigned short vL;
    unsigned short vL1;
    unsigned short vR;
    unsigned short vR1;
    unsigned short vS;
    unsigned short vS1;
    unsigned short vAL;
    unsigned short vAL1;
    unsigned short vAR;
    unsigned short vAR1;
    unsigned short vAS;
    unsigned short vAS1;
    unsigned short vBL;
    unsigned short vBL1;
    unsigned short vBR;
    unsigned short vBR1;
    unsigned short vBS;
    unsigned short vBS1;
};

static SNDDRVMIXCHANNEL __MIXChannel[64];
static int numoutputchannels;

void SNDDRV_DSPMixerResetChannel(SNDDRVMIXCHANNEL* channel) {
    channel->mode = 0x50000000;
    channel->volume = 0;
    channel->vL = channel->vR = channel->vS =
        channel->vAL = channel->vAR = channel->vAS =
        channel->vBL = channel->vBR = channel->vBS = 0;
    channel->v = 0;
}

extern unsigned short SNDDRV_dolbypl2balances[256][4];

extern "C" {
int OSDisableInterrupts();
int OSRestoreInterrupts(int);
}

void SNDDRV_DSPMixerSetAuxBus(AXVPB*, unsigned short, int);

/* Sets the pan levels: from the Dolby balance table with four outputs (none for a rear channel), else from the speaker
   levels. */
void SNDDRV_DSPMixerSetPan(AXVPB* voice, float* speakers, unsigned short azimuth, int rear) {
    SNDDRVMIXCHANNEL* channel = &__MIXChannel[voice->index];

    if (numoutputchannels == 4) {
        unsigned int balance = azimuth >> 8;

        if (rear == 0) {
            channel->vR1 = SNDDRV_dolbypl2balances[balance][1];
            channel->vBR1 = SNDDRV_dolbypl2balances[balance][3];
            channel->vBL1 = SNDDRV_dolbypl2balances[balance][2];
            channel->vL1 = SNDDRV_dolbypl2balances[balance][0];
        } else {
            channel->vL1 = 0;
            channel->vBL1 = 0;
            channel->vBR1 = 0;
            channel->vR1 = 0;
        }
    } else {
        channel->vR1 = (int)(speakers[0] * 32767.0f);
        channel->vL1 = (int)(speakers[1] * 32767.0f);
    }
    channel->mode |= 0x40000000;
}

/* Sets the aux send of bus 1 (A) or 2 (B). */
void SNDDRV_DSPMixerSetAuxBus(AXVPB* voice, unsigned short level, int bus) {
    SNDDRVMIXCHANNEL* channel = &__MIXChannel[voice->index];

    if (bus == 1) {
        channel->vAR1 = level;
        channel->vAL1 = level;
        if (numoutputchannels == 4) {
            channel->vAS1 = level;
            channel->vBS1 = level;
        }
    } else if (bus == 2) {
        channel->vBR1 = level;
        channel->vBL1 = level;
        if (numoutputchannels == 3)
            channel->vBS1 = level;
    }
    channel->mode |= 0x40000000;
}

void SNDDRV_DSPMixerInit(int outputs) {
    int i;

    for (i = 0; i < 64; i++)
        SNDDRV_DSPMixerResetChannel(&__MIXChannel[i]);
    numoutputchannels = outputs;
}

void SNDDRV_DSPMixerInitChannel(AXVPB* voice, unsigned long mode, int input, unsigned short auxA, unsigned short, float* speakers, unsigned short azimuth, int rear) {
    SNDDRVMIXCHANNEL* channel = &__MIXChannel[voice->index];
    int ctrl = 0;
    int enabled;

    channel->voice = voice;
    channel->mode = mode & 4;
    channel->volume = input;
    SNDDRV_DSPMixerSetAuxBus(voice, auxA, 1);
    channel->vAL = channel->vAL1;
    channel->vAR = channel->vAR1;
    channel->vAS = channel->vAS1;
    SNDDRV_DSPMixerSetPan(voice, speakers, azimuth, rear);
    channel->vL = channel->vL1;
    channel->vR = channel->vR1;
    channel->vBL = channel->vBL1;
    channel->vBR = channel->vBR1;
    if (channel->mode & 4)
        channel->v = ctrl;
    else
        channel->v = input;
    enabled = OSDisableInterrupts();
    voice->pb.ve.currentVolume = channel->v;
    voice->pb.ve.currentDelta = 0;
    if ((voice->pb.mix.vL = channel->vL) != 0)
        ctrl |= 1;
    voice->pb.mix.vDeltaL = 0;
    if ((voice->pb.mix.vR = channel->vR) != 0)
        ctrl |= 2;
    voice->pb.mix.vDeltaR = 0;
    if ((voice->pb.mix.vAuxAL = channel->vAL) != 0)
        ctrl |= 16;
    voice->pb.mix.vDeltaAuxAL = 0;
    if ((voice->pb.mix.vAuxAR = channel->vAR) != 0)
        ctrl |= 32;
    voice->pb.mix.vDeltaAuxAR = 0;
    if ((voice->pb.mix.vAuxBL = channel->vBL) != 0)
        ctrl |= 512;
    voice->pb.mix.vDeltaAuxBL = 0;
    if ((voice->pb.mix.vAuxBR = channel->vBR) != 0)
        ctrl |= 1024;
    voice->pb.mix.vDeltaAuxBR = 0;
    if ((voice->pb.mix.vAuxBS = channel->vBS) != 0)
        ctrl |= 4096;
    voice->pb.mix.vDeltaAuxBS = 0;
    if ((voice->pb.mix.vS = channel->vS) != 0)
        ctrl |= 4;
    voice->pb.mix.vDeltaS = 0;
    if ((voice->pb.mix.vAuxAS = channel->vAS) != 0)
        ctrl |= 128;
    voice->pb.mixerCtrl = ctrl;
    voice->sync |= 530;
    voice->pb.mix.vDeltaAuxAS = 0;
    OSRestoreInterrupts(enabled);
}

void SNDDRV_DSPMixerReleaseChannel(AXVPB* voice) {
    __MIXChannel[voice->index].voice = 0;
}

void SNDDRV_DSPMixerSetVol(AXVPB* voice, int volume) {
    SNDDRVMIXCHANNEL* channel = &__MIXChannel[voice->index];

    channel->volume = volume;
    channel->mode |= 0x10000000;
}

void SNDDRV_DSPMixerUpdate();

void SNDDRV_DSPMixerUpdate() {
    int i;

    for (i = 0; i < 64; i++) {
        int volumechanged = 0;
        int panchanged = 0;
        SNDDRVMIXCHANNEL* channel = &__MIXChannel[i];
        AXVPB* voice = channel->voice;

        if (voice) {
            int ctrl = 0;

            if (channel->mode & 0x20000000) {
                channel->mode &= ~0x20000000;
                volumechanged = 1;
                channel->v = channel->v1;
            }
            if (channel->mode & 0x10000000) {
                if (channel->mode & 4)
                    channel->v1 = ctrl;
                else
                    channel->v1 = channel->volume;
                channel->mode = (channel->mode & ~0x10000000) | 0x20000000;
                volumechanged = 1;
            }
            if (channel->mode & 0x80000000) {
                channel->vL = channel->vL1;
                channel->vR = channel->vR1;
                channel->vS = channel->vS1;
                channel->vAL = channel->vAL1;
                channel->vAR = channel->vAR1;
                channel->vAS = channel->vAS1;
                channel->vBL = channel->vBL1;
                channel->vBR = channel->vBR1;
                channel->vBS = channel->vBS1;
                channel->mode &= ~0x80000000;
                panchanged = 1;
            }
            if (channel->mode & 0x40000000) {
                channel->mode = (channel->mode & ~0x40000000) | 0x80000000;
                panchanged = 1;
            }
            if (volumechanged && voice) {
                voice->pb.ve.currentVolume = channel->v1;
                voice->sync |= 512;
                voice->pb.ve.currentDelta = 0;
            }
            if (panchanged) {
                if ((voice->pb.mix.vL = channel->vL) != 0)
                    ctrl |= 1;
                if ((voice->pb.mix.vDeltaL = (channel->vL1 - channel->vL) / 320) != 0)
                    ctrl |= 8;
                if ((voice->pb.mix.vR = channel->vR) != 0)
                    ctrl |= 2;
                if ((voice->pb.mix.vDeltaR = (channel->vR1 - channel->vR) / 320) != 0)
                    ctrl |= 8;
                if ((voice->pb.mix.vAuxAL = channel->vAL) != 0)
                    ctrl |= 16;
                if ((voice->pb.mix.vDeltaAuxAL = (channel->vAL1 - channel->vAL) / 320) != 0)
                    ctrl |= 64;
                if ((voice->pb.mix.vAuxAR = channel->vAR) != 0)
                    ctrl |= 32;
                if ((voice->pb.mix.vDeltaAuxAR = (channel->vAR1 - channel->vAR) / 320) != 0)
                    ctrl |= 64;
                if ((voice->pb.mix.vAuxBL = channel->vBL) != 0)
                    ctrl |= 512;
                if ((voice->pb.mix.vDeltaAuxBL = (channel->vBL1 - channel->vBL) / 320) != 0)
                    ctrl |= 2048;
                if ((voice->pb.mix.vAuxBR = channel->vBR) != 0)
                    ctrl |= 1024;
                if ((voice->pb.mix.vDeltaAuxBR = (channel->vBR1 - channel->vBR) / 320) != 0)
                    ctrl |= 2048;
                if ((voice->pb.mix.vAuxBS = channel->vBS) != 0)
                    ctrl |= 4096;
                if ((voice->pb.mix.vDeltaAuxBS = (channel->vBS1 - channel->vBS) / 320) != 0)
                    ctrl |= 8192;
                if ((voice->pb.mix.vS = channel->vS) != 0)
                    ctrl |= 4;
                if ((voice->pb.mix.vDeltaS = (channel->vS1 - channel->vS) / 320) != 0)
                    ctrl |= 8;
                if ((voice->pb.mix.vAuxAS = channel->vAS) != 0)
                    ctrl |= 128;
                if ((voice->pb.mix.vDeltaAuxAS = (channel->vAS1 - channel->vAS) / 320) != 0)
                    ctrl |= 256;
                if (sndgs.opts.speakers == 4)
                    ctrl |= 16384;
                voice->pb.mixerCtrl = ctrl;
                voice->sync |= 18;
            }
        }
    }
}
