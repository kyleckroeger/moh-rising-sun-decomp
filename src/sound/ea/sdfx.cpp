// Platform effect handling (sdfx.c): SNDDRV_setfx initialises the mixer reverb
// when bus 0's type is 1 and restores it otherwise, SNDPLATFORM_fxinit installs
// that as the driver's effect hook, and SNDPLATFORM_setfxlevel applies a voice's
// send level either as a DSP aux bus level (hardware voices, flag 0x200) or as
// the software mixer's wet gain (flag 4). The driver's and voices' views are
// inferred; AXVPB is named by the mangled symbols.
#include "SNDGlobals.h"
#include "SNDDriver.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void MIX_restorereverb(void);
void MIX_initreverb(int rate, void* params);
void SNDMIX_setwetgain(int channel, int output, float gain);
}
void SNDDRV_initmixer();
void SNDDRV_DSPMixerSetAuxBus(AXVPB* voice, unsigned short level, int bus);

void SNDDRV_setfx(int) {
    SNDSYS_entercritical();
    if (sndgs.reverb[0].type == 1)
        MIX_initreverb(sndgs.opts.outputRate, (void*)sndgs.reverb[0].param1);
    else
        MIX_restorereverb();
    SNDSYS_leavecritical();
}

int SNDPLATFORM_fxinit(int, int bus) {
    snddrv.setfx = SNDDRV_setfx;
    if (!snddrv.mixerinited)
        SNDDRV_initmixer();
    SNDDRV_setfx(bus);
    return 0;
}

int SNDPLATFORM_setfxlevel(int voice, int bus) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];
    int i;

    if (entry->rendermode & 0x200) {
        float level = entry->outVolume * (float)entry->fxVolume[bus];

        for (i = 0; i < entry->channelCount; i++) {
            if (i == 5)
                level = 0.0f;
            SNDDRV_DSPMixerSetAuxBus(snddrv.voices[entry->channels[i]].axvoice, (int)level, 1);
        }
    } else if (entry->rendermode & 4) {
        float gain = entry->outVolume * (float)entry->fxVolume[bus] * (1.0f / 32767.0f);

        for (i = 0; i < entry->channelCount; i++) {
            if (i == 5)
                gain = 0.0f;
            SNDMIX_setwetgain(entry->channels[i] - sndgs.opts.dspVoices, bus, gain);
        }
    } else {
        return -15;
    }
    return 0;
}
