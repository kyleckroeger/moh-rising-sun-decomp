// EA's software mixer (smixer.c). A voice is a chain of filter stages that ends in one of the unpackers; MIX_audioslice
// pulls samples through every playing voice's chain and mixes them into the outputs and the effect send, ramping over 16
// samples when a gain changed. sndmix, sndfx and the functions are named by the symbols; the views are inferred.
// AI-assisted reconstruction from GR8E69. Adapted from the Frontline decompilation's src/ea/smixer.c (CC0); see
// docs/Sound.md, docs/research/frontline-mixer.md and docs/research/ea-audio-service.md.
#include "SNDMixer.h"
#include "SNDUnpack.h"
#include "SNDGlobals.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void MIXI_initunpack16(void);
void MIXI_initunpackxa(void);
void MIXI_initunpackmt(void);
void MIX_reset(void);
void mixc(int, float, float*, float*);
void decode16x87(int, short*, float*);
void* memset(void*, int, unsigned long);
SNDMIX sndmix;
}

/* Fades a 16-sample block from the given level to zero (sample i gets (16 - i) / 17 of the level) and clears the level. */
void MIXI_interpolateto0(float* level, float* buffer) {
    buffer[0] += (16.0f / 17.0f) * *level;
    buffer[1] += (15.0f / 17.0f) * *level;
    buffer[2] += (14.0f / 17.0f) * *level;
    buffer[3] += (13.0f / 17.0f) * *level;
    buffer[4] += (12.0f / 17.0f) * *level;
    buffer[5] += (11.0f / 17.0f) * *level;
    buffer[6] += (10.0f / 17.0f) * *level;
    buffer[7] += (9.0f / 17.0f) * *level;
    buffer[8] += (8.0f / 17.0f) * *level;
    buffer[9] += (7.0f / 17.0f) * *level;
    buffer[10] += (6.0f / 17.0f) * *level;
    buffer[11] += (5.0f / 17.0f) * *level;
    buffer[12] += (4.0f / 17.0f) * *level;
    buffer[13] += (3.0f / 17.0f) * *level;
    buffer[14] += (2.0f / 17.0f) * *level;
    buffer[15] += (1.0f / 17.0f) * *level;
    *level = 0.0f;
}

/* Mixes a 16-sample block into another while the level moves from one value toward another in 17 steps (sample i gets
   from + (i + 1) * (to - from) / 17). */
void MIXI_interpolatemix(float from, float to, float* src, float* dst) {
    float step = (1.0f / 17.0f) * (to - from);
    dst[0] += src[0] * (from + step);
    dst[1] += src[1] * (from + 2.0f * step);
    dst[2] += src[2] * (from + 3.0f * step);
    dst[3] += src[3] * (from + 4.0f * step);
    dst[4] += src[4] * (from + 5.0f * step);
    dst[5] += src[5] * (from + 6.0f * step);
    dst[6] += src[6] * (from + 7.0f * step);
    dst[7] += src[7] * (from + 8.0f * step);
    dst[8] += src[8] * (from + 9.0f * step);
    dst[9] += src[9] * (from + 10.0f * step);
    dst[10] += src[10] * (from + 11.0f * step);
    dst[11] += src[11] * (from + 12.0f * step);
    dst[12] += src[12] * (from + 13.0f * step);
    dst[13] += src[13] * (from + 14.0f * step);
    dst[14] += src[14] * (from + 15.0f * step);
    dst[15] += src[15] * (from + 16.0f * step);
}

// The entire GR8E69 implementation at 0x80225964 is a return.
extern "C" void SNDMIX_setmasterlowpass(float) {
}

int SNDMIXI_volramp(SNDMIXVOICE* voice) {
    int i;

    if (voice->filters->process(voice->filters, 16, sndmix.alignedWork[0], sndmix.alignedWork[1], 0) <= 0) {
        for (i = 0; i < 1; i++)
            voice->wet[i] = voice->targetWet[i];
        for (i = 0; i < sndmix.outputs; i++)
            voice->dry[i] = voice->targetDry[i];
        return 0;
    }
    voice->last = sndmix.alignedWork[1][15];
    for (i = 0; i < 1; i++) {
        if (sndmix.effects[i]) {
            if (voice->wet[i] != voice->targetWet[i]) {
                MIXI_interpolatemix(voice->wet[i], voice->targetWet[i], sndmix.alignedWork[1], sndfx.samples);
                voice->wet[i] = voice->targetWet[i];
            } else if (0.0f != voice->targetWet[i]) {
                sndmix.scalemix(16, voice->targetWet[i], sndmix.alignedWork[1], sndfx.samples);
            }
        }
    }
    for (i = 0; i < sndmix.outputs; i++) {
        if (voice->dry[i] != voice->targetDry[i]) {
            MIXI_interpolatemix(voice->dry[i], voice->targetDry[i], sndmix.alignedWork[1], sndmix.alignedMix[i]);
            voice->dry[i] = voice->targetDry[i];
        } else if (0.0f != voice->targetDry[i]) {
            sndmix.scalemix(16, voice->targetDry[i], sndmix.alignedWork[1], sndmix.alignedMix[i]);
        }
    }
    return 16;
}

void* SNDMEMI_allocz(int size);
void SNDMEMI_free(void* memory);

void* SNDI_New(unsigned int size) {
    return SNDMEMI_allocz(size);
}

void SNDI_Delete(void* memory) {
    SNDMEMI_free(memory);
}

namespace Snd {
void CODASetNew(void* (*)(unsigned int));
void CODASetDelete(void (*)(void*));
}

void SFILTER_ft24_32init(FT24_32STATE*);

extern "C" void MIX_create(SNDMIXOPTS* opts) {
    int i;

    Snd::CODASetNew(SNDI_New);
    Snd::CODASetDelete(SNDI_Delete);
    for (i = 0; i < 1; i++)
        sndmix.effects[i] = 0;
    (SNDMIXOPTS&)sndmix = *opts;
    SNDSYS_entercritical();
    for (i = 0; i < 2; i++) {
        sndmix.work[i] = SNDMEMI_allocz(5308);
        sndmix.alignedWork[i] = (float*)((char*)sndmix.work[i] + 8);
        while ((unsigned long)sndmix.alignedWork[i] & 63)
            sndmix.alignedWork[i]++;
    }
    for (i = 0; i < sndmix.outputs; i++) {
        sndmix.mix[i] = SNDMEMI_allocz(704);
        sndmix.alignedMix[i] = (float*)sndmix.mix[i];
        while ((unsigned long)sndmix.alignedMix[i] & 63)
            sndmix.alignedMix[i]++;
    }
    if (sndmix.voiceCount) {
        sndmix.voices = (SNDMIXVOICE*)SNDMEMI_allocz(sndmix.voiceCount * sizeof(SNDMIXVOICE));
        memset(sndmix.voices, 0, sndmix.voiceCount * sizeof(SNDMIXVOICE));
    }
    SNDSYS_leavecritical();
    MIXI_initunpack16();
    MIXI_initunpackxa();
    MIXI_initunpackmt();
    MIX_reset();
    for (i = 0; i < sndmix.outputs; i++) {
        sndmix.filters[i] = 0;
        SFILTER_ft24_32init(&sndmix.ft[i]);
        {
            SNDMIX* shifted = (SNDMIX*)((char*)&sndmix + i * sizeof(FT24_32STATE));

            shifted->ft[0].priority = 0;
            shifted->ft[0].port = 0;
        }
        SFILTER_add(&sndmix.filters[i], &sndmix.ft[i]);
        memset(sndmix.alignedMix[i], 0, 640);
    }
}

extern "C" void MIX_destroy(void) {
    int i;

    SNDSYS_entercritical();
    if (sndmix.voices) {
        SNDMEMI_free(sndmix.voices);
        sndmix.voices = 0;
    }
    for (i = 0; i < 2; i++) {
        if (sndmix.work[i]) {
            SNDMEMI_free(sndmix.work[i]);
            sndmix.work[i] = 0;
        }
    }
    for (i = 0; i < sndmix.outputs; i++) {
        if (sndmix.mix[i]) {
            SNDMEMI_free(sndmix.mix[i]);
            sndmix.mix[i] = 0;
        }
    }
    SNDMIX_setmasterlowpass(2.0f);
    SNDSYS_leavecritical();
}

extern "C" void MIX_reset(void) {
    sndmix.scalemix = mixc;
    sndmix.decode16 = decode16x87;
    sndmix.frameSamples = 320;
}

int SFILTER_timestretchinit(TIMESTRETCHSTATE*, unsigned char*, int);

extern "C" void MIX_playinit(int index, int format, int memory, void* data, void* loopdata,
                             unsigned char* stretch, int channels, int length, int loopstart,
                             int loopend, int, int, int codecVersion, int port) {
    SNDMIXVOICE* voice = &sndmix.voices[index];
    UNPACKINITPARAMS params;
    int unpack;
    int mode;

    mode = 0;
    voice->filters = 0;
    voice->unpack = 0;
    voice->resample = 0;
    voice->lowpass = 0;
    voice->highpass = 0;
    voice->stretch = 0;
    params.convert = 1;
    params.getframe = 0;
    // Callers supply one of six formats, each with three source modes.
    unpack = -1;
    if (format == 7)
        unpack = 0;
    else if (format == 10)
        unpack = 1;
    else if (format == 4)
        unpack = 2;
    else if (format == 22)
        unpack = 3;
    else if (format == 16)
        unpack = 4;
    else if (format == 23)
        unpack = 5;
    if (memory == 1) {
        if (loopend > 0)
            mode = 1;
    } else if (memory == 0) {
        mode = 2;
    }
    if (sndmix.unpackInit[unpack][mode]) {
        voice->unpack = (SFILTER*)SNDMEMI_allocz(sndmix.unpackSize[unpack][mode]);
        params.data = data;
        params.loopdata = loopdata;
        params.channels = channels;
        params.codecVersion = codecVersion;
        params.length = length;
        params.loopstart = loopstart;
        params.loopend = loopend;
        params.voice = index;
        params.highQuality = sndgs.highQuality;
        voice->unpack->restore = 0;
        voice->unpack->priority = 240;
        voice->unpack->port = port;
        sndmix.unpackInit[unpack][mode](voice->unpack, &params);
        voice->getframe = params.getframe;
        SFILTER_add(&voice->filters, voice->unpack);
    }
    if (stretch) {
        if (memory)
            index = -1;
        voice->stretch = (TIMESTRETCHSTATE*)SNDMEMI_allocz(6184);
        voice->stretch->restore = 0;
        voice->stretch->priority = 200;
        voice->stretch->port = port;
        SFILTER_timestretchinit(voice->stretch, stretch, index);
        SFILTER_add(&voice->filters, voice->stretch);
    }
    voice->state = 1;
}

extern "C" void MIX_play(int index) {
    SNDMIXVOICE* channel = &sndmix.voices[index];
    int i;

    channel->last = 0.0f;
    channel->dirty = 0;
    for (i = 0; i < 1; i++)
        channel->wet[i] = channel->targetWet[i];
    for (i = 0; i < sndmix.outputs; i++)
        channel->dry[i] = channel->targetDry[i];
    channel->state = 2;
}

extern "C" void MIX_stop(int);

void MIXI_stop(int index) {
    MIX_stop(index);
    sndmix.stop(index);
}

/* Adds the voice's remaining contribution to the mixer's level totals, and frees its filter stages. */
extern "C" void MIX_stop(int index) {
    SNDMIXVOICE* channel = &sndmix.voices[index];
    SFILTER* next;
    int i;

    for (i = 0; i < 1; i++)
        sndmix.wetTotal[i] += channel->wet[i] * channel->last;
    for (i = 0; i < sndmix.outputs; i++)
        sndmix.dryTotal[i] += channel->dry[i] * channel->last;
    do {
        if (channel->filters->restore)
            channel->filters->restore(channel->filters);
        next = channel->filters->in[0];
        SNDMEMI_free(channel->filters);
        channel->filters = next;
    } while (next);
    channel->state = 0;
}

extern "C" void SNDMIX_setdrygain(int channel, int output, float gain) {
    sndmix.voices[channel].targetDry[output] = gain;
    sndmix.voices[channel].dirty = 1;
}

extern "C" void SNDMIX_setwetgain(int channel, int output, float gain) {
    sndmix.voices[channel].targetWet[output] = gain;
    sndmix.voices[channel].dirty = 1;
}

extern "C" void MIX_audioslice(void** out, int samples) {
    SNDMIXVOICE* voice;
    int i;
    int count;
    int ramp;
    int remaining;
    int channel;

    for (i = 0; i < 1; i++) {
        if (sndmix.effects[i] && sndmix.wetTotal[i] != 0.0f)
            MIXI_interpolateto0(&sndmix.wetTotal[i], sndfx.samples);
    }
    for (i = 0; i < sndmix.outputs; i++) {
        memset(sndmix.alignedMix[i], 0, samples * sizeof(float));
        if (sndmix.dryTotal[i] != 0.0f)
            MIXI_interpolateto0(&sndmix.dryTotal[i], sndmix.alignedMix[i]);
    }
    for (channel = 0; channel < sndmix.voiceCount; channel++) {
        voice = &sndmix.voices[channel];
        if (voice->state != 2)
            continue;
        if (voice->dirty) {
            ramp = SNDMIXI_volramp(voice);
            voice->dirty = 0;
            remaining = samples - ramp;
        } else {
            ramp = 0;
            remaining = samples;
        }
        if (!remaining)
            continue;
        count = voice->filters->process(voice->filters, remaining, sndmix.alignedWork[0], sndmix.alignedWork[1], 0);
        if (count < 0) {
            MIXI_stop(channel);
            continue;
        }
        if (!count)
            continue;
        voice->last = sndmix.alignedWork[1][count - 1];
        for (i = 0; i < sndmix.outputs; i++) {
            if (voice->targetDry[i])
                sndmix.scalemix(count, voice->targetDry[i], sndmix.alignedWork[1], sndmix.alignedMix[i] + ramp);
        }
        for (i = 0; i < 1; i++) {
            if (sndmix.effects[i] && voice->targetWet[i]) {
                sndmix.scalemix(count, voice->targetWet[i], sndmix.alignedWork[1], sndfx.samples + ramp);
                sndfx.idle = 0;
            }
        }
    }
    if (sndmix.effect)
        sndmix.effect(samples);
    for (i = 0; i < sndmix.outputs; i++) {
        if (sndmix.effectFilters[i]) {
            sndmix.effectFilters[i]->process(sndmix.effectFilters[i], samples, sndmix.alignedMix[i], sndmix.alignedWork[0], 0);
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedWork[0], out[i], 0);
        } else {
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedMix[i], out[i], 0);
        }
    }
}
