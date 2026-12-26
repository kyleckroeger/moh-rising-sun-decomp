// EA's GameCube sound driver (snddrv.c). A voice plays either on AX (rendermode flag 0x200: samples in ARAM, or a packet
// player's double buffer that iSNDserve refills) or on the software mixer (flag 4), whose output the audio callback
// hands to AX. sndgs, snddrv, everyother and the functions are named by the symbols; the inline helpers and all
// members are inferred.
// AI-assisted reconstruction from GR8E69. SNDPLATFORM_init and SNDPLATFORM_restore are adapted from the Frontline
// decompilation's src/ea/snddrv.c (CC0); see docs/Sound.md and docs/research/frontline-mixer.md.
#include "SNDDriver.h"
#include "SNDGlobals.h"
#include "SNDMixer.h"
#include "SNDBank.h"
#include "SNDTypes.h"

extern "C" {
BOOL OSDisableInterrupts(void);
BOOL OSEnableInterrupts(void);
BOOL OSRestoreInterrupts(BOOL level);
void AXSetCompressor(u32 enable);
void* memset(void*, int, unsigned long);
void SNDI_memcpy(void*, const void*, int);
}

SNDDRVVIEW snddrv __attribute__((aligned(32)));

void SNDVOICEI_free(int);

void SNDDRV_freenextframe() {
    int i;

    if (snddrv.freeingvoices) {
        for (i = 0; i < 48; i++) {
            if (snddrv.voices[i].freeing) {
                AXFreeVoice(snddrv.voices[i].axvoice);
                snddrv.voices[i].freeing = 0;
                snddrv.freeingvoices--;
                snddrv.voices[i].axvoice = 0;
                if (!snddrv.freeingvoices)
                    return;
            }
        }
    }
}

void SNDDRV_mixvoicefree(int voice) {
    SNDVOICEI_free(voice + sndgs.opts.dspVoices);
}

// The AX voice carries the dropped channel's index as its user context.
void SNDDRV_freeaxvoice(int, int);

static inline int masterOf(int index, SNDVOICEVIEW* voice) {
    int master = voice->master;
    if (master == -1)
        return index;
    return master;
}

void SNDDRV_callbackdropvoice(void* data) {
    AXVPB *dropped = (AXVPB*)data;
    int index = dropped->userContext;
    SNDVOICEVIEW* voice = &sndgs.voices[index];
    voice = &sndgs.voices[masterOf(index, voice)];
    for (int i = 0; i < voice->channelCount; i++) {
        if (snddrv.voices[voice->channels[i]].axvoice) {
            if (voice->channels[i] == dropped->userContext)
                SNDDRV_freeaxvoice(voice->channels[i], 1);
            else
                SNDDRV_freeaxvoice(voice->channels[i], 2);
            snddrv.voices[voice->channels[i]].playing = 0;
        }
    }
}

void SNDI_aztospkrvol(int, float*);
void SNDDRV_DSPMixerInitChannel(AXVPB*, unsigned long, int, unsigned short, unsigned short, float*, unsigned short, int);

int SNDDRV_allocateaxvoice(int voice) {
    SNDVOICEVIEW* entry = &(sndgs.voices)[voice];
    int volume = (int)(entry->outVolume * (float)entry->dryLevel);
    int fxlevel = (int)(entry->outVolume * (float)entry->fxVolume[0]);
    int i;

    for (i = 0; i < entry->channelCount; i++) {
        int priority;

        if (entry->priority == 101)
            priority = 31;
        else
            priority = (unsigned char)(entry->priority / 3);
        if (priority <= 0)
            priority = 1;
        else if (priority > 31)
            priority = 30;
        if ((snddrv.voices[entry->channels[i]].axvoice = AXAcquireVoice(priority, SNDDRV_callbackdropvoice, entry->channels[i])) != 0) {
            int rear;

            snddrv.voices[entry->channels[i]].idle = 0;
            if (i > 4) {
                rear = 1;
                fxlevel = 0;
            } else {
                rear = 0;
            }
            SNDI_aztospkrvol((unsigned short)entry->azimuth, snddrv.voices[entry->channels[i]].levels);
            SNDDRV_DSPMixerInitChannel(snddrv.voices[entry->channels[i]].axvoice, 0, (int)((float)volume * 258.0f), fxlevel, 0, snddrv.voices[entry->channels[i]].levels, (unsigned short)entry->azimuth, rear);
        } else {
            snddrv.voices[entry->channels[i]].idle = 1;
            if (i > 0) {
                int j;

                for (j = i; j >= 0; j--) {
                    if (snddrv.voices[entry->channels[j]].axvoice) {
                        AXFreeVoice(snddrv.voices[entry->channels[j]].axvoice);
                        snddrv.voices[entry->channels[j]].idle = 1;
                        snddrv.voices[entry->channels[j]].axvoice = 0;
                    }
                    if ((sndgs.voices)[entry->channels[j]].state)
                        SNDVOICEI_free(entry->channels[j]);
                }
            }
            return 0;
        }
    }
    return 1;
}

// Mode 0 frees the AX voice at once, 2 at the next frame; 1: AX has taken it back.
void SNDDRV_DSPMixerReleaseChannel(AXVPB*);

void SNDDRV_freeaxvoice(int channel, int mode) {
    SNDVOICEVIEW* entry = &sndgs.voices[channel];
    SNDDRVVOICE* drv = &snddrv.voices[channel];
    AXVPB* axvoice = drv->axvoice;

    SNDDRV_DSPMixerReleaseChannel(axvoice);
    drv->start = -1;
    if (entry->state)
        SNDVOICEI_free(channel);
    if (mode == 0) {
        if (axvoice) {
            AXFreeVoice(axvoice);
            drv->axvoice = 0;
        }
    } else if (mode == 2) {
        if (!drv->idle && axvoice) {
            drv->freeing = 1;
            snddrv.freeingvoices++;
        }
    } else if (mode == 1) {
        if (drv->freeing == 1) {
            drv->freeing = 0;
            snddrv.freeingvoices--;
        }
        drv->axvoice = 0;
    }
    if (!drv->idle)
        drv->idle = 1;
}

int SNDDRV_dmaslotenter(int id) {
    int level = OSDisableInterrupts();
    int i;

    for (i = 0; i < 64; i++) {
        if (snddrv.dma[i].id == -1)
            break;
    }
    snddrv.dma[i].id = id;
    OSRestoreInterrupts(level);
    return i;
}

void SNDDRV_dmcallback(unsigned long request) {
    int i;

    snddrv.lastdma = ((ARQRequest*)request)->owner;
    for (i = 0; i < 64; i++) {
        if (snddrv.dma[i].id == ((ARQRequest*)request)->owner) {
            snddrv.dma[i].id = -1;
            return;
        }
    }
}

// Restoring a request reuses the slot's id and saved parameters.
int SNDDRV_dmapost(unsigned long priority, void* source, void* dest, unsigned long length, int reuse) {
    int level = OSDisableInterrupts();
    int id, slot;
    if (reuse == -1) {
        slot = SNDDRV_dmaslotenter(snddrv.nextdma);
        id = snddrv.nextdma;
        snddrv.dma[slot].priority = priority;
        snddrv.dma[slot].source = (unsigned int)source;
        snddrv.dma[slot].dest = (unsigned int)dest;
        snddrv.dma[slot].length = (length + 31) & ~31;
        snddrv.dma[slot].time = sndgs.ticks;
    } else {
        slot = reuse;
        id = snddrv.dma[slot].id;
    }
    ARQPostRequest(&snddrv.dma[slot].request, id, 0, priority, (unsigned int)source,
                   (unsigned int)dest, (length + 31) & ~31, SNDDRV_dmcallback);
    OSRestoreInterrupts(level);
    return snddrv.nextdma++;
}

void SNDDRV_restoredma(int id) {
    int level = OSDisableInterrupts();
    int i;

    for (i = 0; i < 64; i++) {
        if (snddrv.dma[i].id == id) {
            ARQRemoveRequest(&snddrv.dma[i].request);
            SNDDRV_dmapost(snddrv.dma[i].priority, (void*)snddrv.dma[i].source, (void*)snddrv.dma[i].dest, snddrv.dma[i].length, i);
        }
    }
    OSRestoreInterrupts(level);
}

extern "C" {
float* MIX_getwetbuffer(void);
void SNDSYS_linkmaincpumixer(void);
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
extern void (*MIXinitfn)(SNDMIXOPTS*);
extern void (*MIXrestorefn)(void);
}

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
static int everyother = 0;

void SNDDRV_audiocallback(void* buffers, void* context) {
    int enabled = OSEnableInterrupts();

    if (snddrv.mixerinited) {
        static float* ptr;
        int* src;
        float* dst;
        int i;

        dst = MIX_getwetbuffer();
        src = ((int**)buffers)[0];
        ptr = dst;
        for (i = 0; i < 160; i++)
            dst[i] = (float)src[i];
        if (sndgs.opts.speakers <= 3) {
            SNDI_memcpy(((void**)buffers)[1], snddrv.mixbuffer[0], 640);
            SNDI_memcpy(((void**)buffers)[0], snddrv.mixbuffer[1], 640);
        } else {
            SNDI_memcpy(((void**)buffers)[1], snddrv.mixbuffer[0], 640);
            SNDI_memcpy(((void**)buffers)[2], snddrv.mixbuffer[2], 640);
            SNDI_memcpy(((void**)buffers)[0], snddrv.mixbuffer[3], 640);
            SNDI_memcpy(((void**)buffers)[3], snddrv.mixbuffer[1], 640);
        }
    }
    OSWakeupThread(&snddrv.threadqueue);
    everyother++;
    OSRestoreInterrupts(enabled);
}

void SNDDRV_initmixer() {
    SNDMIXOPTS params;
    int i;

    SNDSYS_linkmaincpumixer();
    params.voices = sndgs.opts.mixVoices;
    if (sndgs.opts.speakers != 1)
        params.outputs = sndgs.opts.speakers;
    else
        params.outputs = 2;
    params.rate = sndgs.opts.outputRate;
    params.stop = SNDDRV_mixvoicefree;
    params.unknown06 = 0;
    MIXinitfn(&params);
    SNDSYS_entercritical();
    for (i = 0; i < params.outputs; i++) {
        snddrv.mixalloc[i] = SNDMEMI_allocz(672);
        snddrv.mixbuffer[i] = (void*)(((unsigned long)snddrv.mixalloc[i] + 31) & ~31);
    }
    SNDSYS_leavecritical();
    snddrv.mixerinited = 1;
}

void SNDDRV_restoremixer() {
    int i;

    snddrv.mixerinited = 0;
    SNDSYS_entercritical();
    for (i = 0; i < sndgs.opts.speakers; i++)
        SNDMEMI_free(snddrv.mixalloc[i]);
    SNDSYS_leavecritical();
    MIXrestorefn();
}

// The driver stores the packet's size and read offset in bytes, while
// SNDPKTPLAYI_get and the per-half counters measure 16-bit sample frames.
struct CHANPUB {
    char pad00[35];
    unsigned char channels;
};

void *SNDPKTPLAYI_get(int, int, int*, int*);

void SNDDRV_fillbufwithpackets(int handle, SNDDRVPKTCHAN* chan, CHANPUB* pub) {
    int count;
    int avail;
    int i;
    int first;
    int remaining = 1536;
    int size;
    unsigned char* src[6];

    while (remaining > 0) {
        if (!chan->packet[0]) {
            for (i = 0; i < pub->channels; i++)
                chan->packet[i] = (unsigned char*)SNDPKTPLAYI_get(handle, i, &size, &first);
            chan->offset = 0;
            chan->size = size << 1;
        }
        count = remaining;
        if (chan->packet[0]) {
            avail = chan->size - chan->offset;
            if (avail <= 0) {
                chan->packet[0] = 0;
                continue;
            }
            if (remaining > avail)
                count = avail;
            chan->frames[chan->half] += count >> 1;
            for (i = 0; i < pub->channels; i++)
                src[i] = chan->packet[i] + chan->offset;
            chan->offset += count;
        } else {
            for (i = 0; i < pub->channels; i++)
                src[i] = snddrv.silencebuffer;
        }
        for (i = 0; i < pub->channels; i++)
            SNDI_memcpy(chan->staging[i] + (1536 - remaining), src[i], count);
        remaining -= count;
    }
    for (i = 0; i < pub->channels; i++) {
        DCFlushRange(chan->staging[i], 1536);
        SNDDRV_dmapost(1, chan->staging[i], (void*)(chan->dsp[i] + chan->half * 1536), 1536, -1);
    }
}

namespace Snd {
extern void (*gMutexLockFn)();
extern void (*gMutexUnlockFn)();
}

extern "C" {
extern void (*MIXaudioslicefn)(void**, int);
}

void SNDPKTPLAYI_flushcallbackdata();
void SNDSYSI_100hzserver();
void SNDSYSI_variabletimerservice();

static inline int roundTick(float curTick) {
    return (int)(!(curTick < 0.0f) ? curTick + 0.5f : curTick - 0.5f);
}

void SNDDRV_thread(void*) {
    static float curTick = 0.1f;
    for (;;) {
        Snd::gMutexLockFn();
        if (sndgs.premix)
            sndgs.premix();
        if (snddrv.mixerinited) {
            MIXaudioslicefn(snddrv.mixbuffer, 160);
            SNDPKTPLAYI_flushcallbackdata();
        }
        if (everyother & 1) {
            SNDSYSI_100hzserver();
            curTick += snddrv.tickStep;
            sndgs.ticksnapped = roundTick(curTick);
            if (!(curTick <= 30.0f))
                curTick -= 30.0f;
            SNDSYSI_variabletimerservice();
        }
        if (sndgs.postmix)
            sndgs.postmix();
        Snd::gMutexUnlockFn();
        OSSleepThread(&snddrv.threadqueue);
    }
}

int SNDPLATFORM_outputcaps() {
    unsigned int base;

    sndgs.caps.maxMixVoices = 32;
    sndgs.caps.maxDspVoices = 48;
    sndgs.caps.unknown00 = 32000;
    sndgs.caps.unknown02 = 32000;
    sndgs.caps.minSpeakers = 1;
    sndgs.caps.maxSpeakers = 4;
    sndgs.opts.unknown49 = 1;
    sndgs.caps.rendermodeCount = 2;
    sndgs.caps.rendermodes[0] = 544;
    sndgs.caps.rendermodes[1] = 36;
    sndgs.opts.rendermodeCount = 2;
    sndgs.opts.rendermodes[0] = 544;
    sndgs.opts.rendermodes[1] = 36;
    sndgs.opts.mixVoices = 8;
    sndgs.opts.dspVoices = 48;
    sndgs.opts.packetPlayers = 8;
    sndgs.opts.outputRate = 32000;
    sndgs.opts.speakers = 2;
    sndgs.opts.useAram = 1;
    base = ARGetBaseAddress() + 256;
    sndgs.opts.aramBase = base;
    sndgs.opts.aramSize = 0x800000 - base;
    sndgs.opts.azimuths[1][0] = 0;
    sndgs.opts.azimuths[2][0] = 0x4000;
    sndgs.opts.azimuths[2][1] = 0xc000;
    sndgs.opts.azimuths[3][0] = 0x4000;
    sndgs.opts.azimuths[3][1] = 0x8000;
    sndgs.opts.azimuths[3][2] = 0xc000;
    sndgs.opts.azimuths[4][0] = 0x2000;
    sndgs.opts.azimuths[4][1] = 0x6000;
    sndgs.opts.azimuths[4][2] = 0xa000;
    sndgs.opts.azimuths[4][3] = 0xe000;
    return 0;
}

int SNDPLATFORM_outputset() {
    SNDSYSOPTS settings = sndgs.opts;

    if (sndgs.running)
        sndgs.opts = sndgs.applied;
    settings.outputRate = 32000;
    if (settings.speakers < sndgs.caps.minSpeakers)
        settings.speakers = sndgs.caps.minSpeakers;
    if (settings.speakers > sndgs.caps.maxSpeakers)
        settings.speakers = sndgs.caps.maxSpeakers;
    if (settings.mixVoices > sndgs.caps.maxMixVoices)
        settings.mixVoices = sndgs.caps.maxMixVoices;
    if (settings.dspVoices > sndgs.caps.maxDspVoices)
        settings.dspVoices = sndgs.caps.maxDspVoices;
    if (settings.packetPlayers > 32)
        settings.packetPlayers = 32;
    if (sndgs.running)
        return 0;
    sndgs.voiceCount = settings.mixVoices + settings.dspVoices;
    sndgs.opts = settings;
    return 0;
}

void SNDDRV_DSPMixerInit(int);
void SNDARAM_init(int);
void SNDARAM_setpool(unsigned int, int);
void* SNDPLATFORM_memalloc(int, int);
void SNDDOWNMIX_inittables();

static inline float limitRate(float rate, float low, float high) {
    if (rate < low)
        return low;
    if (!(rate <= high))
        return high;
    return rate;
}

static inline unsigned int minimum(unsigned int a, unsigned int b) {
    if (a > b)
        return b;
    return a;
}

int SNDPLATFORM_init() {
    static int araminited = 0;
    int i;
    unsigned long aram;
    SNDDRV_DSPMixerInit(sndgs.opts.speakers);
    sndgs.rate = sndgs.opts.serviceRate;
    if (sndgs.rate == -1.0f)
        sndgs.rate = 20.0f;
    sndgs.rate = limitRate(sndgs.rate, 10.0f, 100.0f);
    snddrv.tickStep = 10.0f / sndgs.rate;

    if (sndgs.opts.useAram && !araminited) {
        ARInit(0, 0);
        ARQInit();
        araminited = 1;
    }
    for (i = 0; i < 64; ++i)
        snddrv.dma[i].id = -1;
    if (!sndgs.hooks.memalloc || !sndgs.hooks.memfree) {
        int players = minimum(sndgs.opts.packetPlayers, sndgs.opts.dspVoices);
        players += 2;
        SNDARAM_init(sndgs.opts.bankCount + players);
        SNDARAM_setpool(sndgs.opts.aramBase, sndgs.opts.aramSize);
    }
    aram = (unsigned long)SNDPLATFORM_memalloc(0, 1280);
    snddrv.silence = aram;
    snddrv.silencePcm = aram >> 1;
    snddrv.silenceAdpcm = aram << 1;
    snddrv.silencebuffer = (unsigned char*)((unsigned long)(snddrv.buffer + 31) & ~31);
    SNDDRV_dmapost(1, snddrv.silencebuffer, (void*)snddrv.silence, 1280, -1);
    SNDDRV_dmapost(1, snddrv.silencebuffer, (void*)ARGetBaseAddress(), 256, -1);
    AIInit(0);
    AXInit();
    AXSetCompressor(0);
    if (sndgs.opts.speakers > 2) {
        AXSetMode(2);
        sndgs.opts.speakers = 4;
    } else {
        AXSetMode(0);
    }
    for (i = 0; i < 48; i++) {
        SNDDRVVOICE* voice = &snddrv.voices[i];
        voice->start = -1;
        voice->player = -1;
        voice->axvoice = 0;
        voice->playing = 0;
        voice->idle = 1;
        voice->freeing = 0;
    }
    for (i = 0; i < sndgs.opts.rendermodeCount; i++) {
        if ((sndgs.opts.rendermodes[i] & 4) && !snddrv.mixerinited) {
            SNDDRV_initmixer();
            break;
        }
    }
    SNDDOWNMIX_inittables();
    snddrv.freeingvoices = 0;
    OSCreateThread(&snddrv.thread, (void* (*)(void*))SNDDRV_thread, 0,
                   snddrv.stack + sizeof(snddrv.stack), sizeof(snddrv.stack), 1, 1);
    OSInitThreadQueue(&snddrv.threadqueue);
    OSResumeThread(&snddrv.thread);
    AXRegisterAuxACallback(SNDDRV_audiocallback, 0);
    sndgs.running = 1;
    return 0;
}

void SNDARAM_restore(void);

int SNDPLATFORM_restore() {
    if (snddrv.setfx)
        snddrv.setfx(4);
    AXRegisterAuxACallback(0, 0);
    if (snddrv.mixerinited)
        SNDDRV_restoremixer();
    SNDARAM_restore();
    while (sndgs.critical)
        SNDSYS_leavecritical();
    OSCancelThread(&snddrv.thread);
    AXQuit();
    return 0;
}

/* The driver's service pass. For each packet player: when its start countdown runs out, sets up its AX voices
   as looping 16-bit PCM over the channel buffers and starts them; when the playback
   position crosses to the other half of the buffer, frees the frames consumed from
   that half and refills it. Then frees the AX voices of finished voices. */

int SNDPLATFORM_setpitch(int);
void SNDPLATFORM_set3dpos(int);
void SNDPLATFORM_setvol(int);
void SNDPKTPLAYI_freeframes(int, int, int);
void SNDDRV_DSPMixerUpdate();

void iSNDserve() {
    int i;
    int j;
    SNDVOICEVIEW* voice;
    SNDDRVVOICE* own;
    AXPBADPCM adpcm;
    AXPBADPCMLOOP loop;
    AXPBADDR addr;

    for (i = 0; i < sndgs.opts.packetPlayers; i++) {
        SNDDRVPKTCHAN* packet = snddrv.packets[i];

        if (packet && packet->voice >= 0) {
            int half;

            voice = &sndgs.voices[packet->voice];
            own = &snddrv.voices[packet->voice];

            if (!(packet->delay & 0x80)) {
                if (--packet->delay & 0x80) {
                    addr.format = 10;
                    adpcm.gain = 2048;
                    addr.loopFlag = 1;
                    memset(&loop, 0, 6);
                    SNDPLATFORM_setpitch(packet->voice);
                    SNDPLATFORM_set3dpos(packet->voice);
                    SNDPLATFORM_setvol(packet->voice);
                    for (j = 0; j < voice->channelCount; j++) {
                        unsigned int start = packet->dsp[j];
                        unsigned int end = start + 3070;
                        unsigned int startlow = start >> 1;
                        unsigned int endlow = end >> 1;

                        AXSetVoiceAdpcm(snddrv.voices[voice->channels[j]].axvoice, &adpcm);
                        AXSetVoiceAdpcmLoop(snddrv.voices[voice->channels[j]].axvoice, &loop);
                        unsigned int starthi = start >> 17;
                        unsigned int endhi = end >> 17;

                        addr.endAddressHi = endhi;
                        addr.endAddressLo = endlow;
                        addr.currentAddressHi = starthi;
                        addr.currentAddressLo = startlow;
                        addr.loopAddressHi = starthi;
                        addr.loopAddressLo = startlow;
                        AXSetVoiceAddr(snddrv.voices[voice->channels[j]].axvoice, &addr);
                        AXSetVoiceState(snddrv.voices[voice->channels[j]].axvoice, 1);
                        snddrv.voices[voice->channels[j]].playing = 1;
                    }
                }
            }
            half = (own->axvoice->pb.addr.currentAddressHi << 16) + own->axvoice->pb.addr.currentAddressLo > packet->middle;
            if (half != packet->half) {
                if (packet->frames[packet->half]) {
                    for (j = 0; j < voice->channelCount; j++)
                        SNDPKTPLAYI_freeframes(i, j, packet->frames[packet->half]);
                    packet->frames[packet->half] = 0;
                }
                SNDDRV_fillbufwithpackets(i, packet, (CHANPUB*)voice);
                packet->half = half;
            }
        }
    }
    SNDPKTPLAYI_flushcallbackdata();
    for (i = 0; i < sndgs.opts.dspVoices; i++) {
        voice = &sndgs.voices[i];
        own = &snddrv.voices[i];

        if (own->axvoice && own->playing && !own->axvoice->pb.state && own->start >= 0 && own->playing == 1) {
            for (j = 0; j < sndgs.voices[i].channelCount; j++) {
                if (snddrv.voices[voice->channels[j]].playing) {
                    SNDDRV_freeaxvoice(voice->channels[j], 0);
                    snddrv.voices[voice->channels[j]].playing = 0;
                }
            }
        }
    }
    SNDDRV_freenextframe();
    SNDDRV_DSPMixerUpdate();
}

void SNDPLATFORM_getvoicerange(int mode, int* low, int* high) {
    if (mode & 0x200) {
        *low = 0;
        *high = sndgs.opts.dspVoices;
    } else if (mode & 4) {
        *low = sndgs.opts.dspVoices;
        *high = sndgs.voiceCount;
    }
}

/* Resolves a timbre's sample data (the data offset is taken from the header when none is given, and the sample
   pointer becomes the buffer plus the remaining offset). */
int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER* header, char* buffer, int* offset) {
    if (*offset == 0)
        *offset = header->offsets[0];
    *header->data = (unsigned char*)(buffer + (header->offsets[0] - *offset));
    return 0;
}

/* Starts a timbre on a voice: through the mixer (each channel's mixer voice initialised with its sample data, length and
   loop, the voice's pitch, position, effect, time and filters set, then played) or through AX (ADPCM or 16-bit PCM
   addresses in nibbles or samples with the loop, or a silent loop, ADPCM coefficients and loop context per channel; -9
   when no AX voice is free). */
extern "C" {
void* memset(void*, int, unsigned long);
void MIX_playinit(int, int, int, void*, void*, unsigned char*, int, int, int, int, int, int, int, int);
void MIX_play(int);
}

int SNDPLATFORM_setfxlevel(int, int);
int SNDPLATFORM_timemult(int, int);
void SNDPLATFORM_lowpass(int, int);
void SNDPLATFORM_highpass(int, int);

int SNDPLATFORM_playtimbre(SNDIPATCHHEADER* header, void* data, int index, int time, int unused, int lowpass, int highpass) {
    SNDVOICEVIEW* voice;
    SNDDRVVOICE* drv;
    unsigned int current;
    unsigned int loopAddress;
    unsigned int endAddress;
    unsigned int step;
    unsigned int offset;
    unsigned int start;
    unsigned int end;
    int i;

    voice = &sndgs.voices[index];
    drv = &snddrv.voices[index];
    voice->rate = header->rate;
    voice->length = header->length;
    step = 0;
    offset = 0;
    voice->channelCount = header->channels;
    if (voice->rendermode & 0x200) {
        AXPBADDR addr;
        AXPBADPCM adpcm;
        AXPBADPCMLOOP loop;

        memset(&loop, 0, sizeof(loop));
        if (header->loopEnd >= 0) {
            addr.loopFlag = 1;
            end = header->loopEnd;
            start = header->loopStart;
        } else {
            addr.loopFlag = 0;
            if (voice->type == 18)
                start = snddrv.silenceAdpcm;
            else
                start = snddrv.silencePcm;
            end = header->length - 1;
        }
        if (voice->type == 18) {
            addr.format = 0;
            adpcm.gain = 0;
            adpcm.yn1 = 0;
            adpcm.yn2 = 0;
            step = ((header->length + 13) / 14 * 14 << 3) / 7;
            offset = (unsigned int)*header->data << 1;
            start = start * 8 / 7;
            end = end * 8 / 7;
        } else if (voice->type == 7) {
            addr.format = 10;
            adpcm.gain = 0x800;
            step = header->length;
            offset = (unsigned int)*header->data >> 1;
        }
        drv->start = offset;
        if (!SNDDRV_allocateaxvoice(index))
            return -9;
        SNDPLATFORM_set3dpos(index);
        SNDPLATFORM_setvol(index);
        SNDPLATFORM_setpitch(index);
        SNDPLATFORM_setfxlevel(voice->channels[0], 0);
        for (i = 0; i < header->channels; i++) {
            if (voice->type == 18) {
                SNDI_memcpy(&adpcm, header->coefs[i], 32);
                adpcm.pred_scale = header->coefs[i][32];
                if (header->loopEnd > 0) {
                    loop.loop_pred_scale = *(unsigned char*)&header->loopContext[i][2];
                    loop.loop_yn1 = header->loopContext[i][0];
                    loop.loop_yn2 = header->loopContext[i][1];
                }
            }
            current = offset + step * i;
            loopAddress = header->loopEnd > 0 ? current + start : start;
            endAddress = current + end;
            endAddress -= 2;
            if (voice->type == 18) {
                current += 2;
                if ((loopAddress & 15) == 0)
                    loopAddress += 2;
                else if ((loopAddress & 15) == 1)
                    loopAddress += 1;
                if ((endAddress & 15) == 0)
                    endAddress += 2;
                else if ((endAddress & 15) == 1)
                    endAddress += 1;
            }
            AXSetVoiceSrcType(snddrv.voices[voice->channels[i]].axvoice, 1);
            AXSetVoiceAdpcm(snddrv.voices[voice->channels[i]].axvoice, &adpcm);
            AXSetVoiceAdpcmLoop(snddrv.voices[voice->channels[i]].axvoice, &loop);
            addr.endAddressHi = endAddress >> 16;
            addr.endAddressLo = endAddress;
            addr.currentAddressHi = current >> 16;
            addr.currentAddressLo = current;
            addr.loopAddressHi = loopAddress >> 16;
            addr.loopAddressLo = loopAddress;
            AXSetVoiceAddr(snddrv.voices[voice->channels[i]].axvoice, &addr);
            AXSetVoiceState(snddrv.voices[voice->channels[i]].axvoice, 1);
            snddrv.voices[voice->channels[i]].playing = 1;
        }
    } else {
        for (i = 0; i < voice->channelCount; i++)
            MIX_playinit(voice->channels[i] - sndgs.opts.dspVoices, header->type, 1, (char*)data + header->offsets[i], (char*)data + header->offsets[0] + header->loopDataOffset[i], (unsigned char*)header->stretch[i], voice->channelCount, voice->length, header->loopStart, header->loopEnd, 0, 0, header->codecVersion, i);
        SNDPLATFORM_setpitch(voice->channels[0]);
        SNDPLATFORM_set3dpos(voice->channels[0]);
        SNDPLATFORM_setfxlevel(voice->channels[0], 0);
        SNDPLATFORM_timemult(voice->channels[0], time);
        SNDPLATFORM_lowpass(voice->channels[0], lowpass);
        SNDPLATFORM_highpass(voice->channels[0], highpass);
        for (i = 0; i < voice->channelCount; i++)
            MIX_play(voice->channels[i] - sndgs.opts.dspVoices);
    }
    return 0;
}

int SNDDRV_getmastervoice(int voice) {
    voice += sndgs.opts.dspVoices;
    SNDVOICEVIEW *v = &sndgs.voices[voice];
    return v->master == -1 ? voice : v->master;
}

/* The channel a driver voice occupies within its master voice (1 to 5, or 0). The voice table is reached through byte
   offsets, which gives the table base first in the additions. */
int SNDDRV_getsamplechan(int voice) {
    int index = voice + sndgs.opts.dspVoices;
    char* voices = (char*)sndgs.voices;
    char* entry = voices + index * sizeof(SNDVOICEVIEW);
    int master = ((SNDVOICEVIEW*)entry)->master;
    short* channels;
    int i;

    if (master == -1)
        return 0;
    entry = voices + master * sizeof(SNDVOICEVIEW);
    channels = ((SNDVOICEVIEW*)entry)->channels;
    for (i = 1; i < 6; i++) {
        if (channels[i] == index)
            return i;
    }
    return 0;
}

int SNDPLATFORM_packetoverhead(void) {
    return sizeof(SNDDRVPKTCHAN);
}

int SNDPLATFORM_packetplaycreate(int index, void* memory) {
    SNDDRVPKTCHAN* packet = (SNDDRVPKTCHAN*)memory;
    int i;

    memset(packet, 0, sizeof(SNDDRVPKTCHAN));
    packet->dsp[0] = (unsigned int)SNDPLATFORM_memalloc(0, 18432);
    if (!packet->dsp[0])
        return -9;
    for (i = 0; i < 6; i++) {
        packet->dsp[i] = packet->dsp[0] + i * 3072;
        packet->staging[i] = (unsigned char*)(((unsigned int)packet->buffer + i * 1600 + 31) & ~31);
    }
    packet->voice = -1;
    snddrv.packets[index] = packet;
    return 0;
}

/* Starts a packet player's voice: through the software mixer's hooks when the voice is mixed, else by resetting the
   packet record and clearing and posting its ARAM buffers. */

extern void (*MIXplayinitfn)(int, int, int, void*, void*, unsigned char*, int, int, int, int, int, int, int, int);
extern void (*MIXplayfn)(int);

int SNDPLATFORM_packetplay(int index, int voiceindex, int timemult, int, int lowpass, int highpass, SNDSAMPLEFORMAT* format, SNDSAMPLEATTR* attr) {
    SNDVOICEVIEW* voice = &sndgs.voices[voiceindex];
    SNDDRVVOICE* own = &snddrv.voices[voiceindex];
    int i;

    voice->rate = format->rate;
    voice->length = 0;
    own->player = index;
    voice->channelCount = format->channels;
    if (voice->rendermode & 4) {
        for (i = 0; i < voice->channelCount; i++)
            MIXplayinitfn(voice->channels[i] - sndgs.opts.dspVoices, voice->type, 0, 0, 0, (unsigned char*)attr->stretch[i], voice->channelCount, 0, -1, -1, 0, 0, attr->codecVersion, i);
        SNDPLATFORM_setpitch(voice->channels[0]);
        SNDPLATFORM_set3dpos(voice->channels[0]);
        SNDPLATFORM_setvol(voice->channels[0]);
        SNDPLATFORM_setfxlevel(voice->channels[0], 0);
        SNDPLATFORM_timemult(voice->channels[0], timemult);
        SNDPLATFORM_lowpass(voice->channels[0], lowpass);
        SNDPLATFORM_highpass(voice->channels[0], highpass);
        for (i = 0; i < voice->channelCount; i++)
            MIXplayfn(voice->channels[i] - sndgs.opts.dspVoices);
    } else {
        SNDDRVPKTCHAN* packet = snddrv.packets[index];

        for (i = 0; i <= 5; i++)
            packet->frames[i] = 0;
        packet->packet[0] = 0;
        packet->delay = 2;
        packet->half = 1;
        packet->voice = voiceindex;
        packet->channels = format->channels;
        SNDDRV_allocateaxvoice(voiceindex);
        for (i = 0; i < format->channels; i++) {
            unsigned int start = packet->dsp[i];
            unsigned int low = start >> 1;
            unsigned int high = (start + 3070) >> 1;

            if (i == 0)
                packet->middle = (low + high) >> 1;
            memset(packet->staging[i], 0, 1536);
            DCFlushRange(packet->staging[i], 1536);
            SNDDRV_dmapost(1, packet->staging[i], (void*)packet->dsp[i], 1536, -1);
            AXSetVoiceSrcType(snddrv.voices[voice->channels[i]].axvoice, 1);
            snddrv.voices[voice->channels[i]].playing = 1;
        }
    }
    return 0;
}

int SNDPLATFORM_memfree(int, unsigned int);
void SNDDRV_DSPMixerSetVol(AXVPB*, int);
extern "C" void SNDMIX_setdrygain(int, int, float);

int SNDPLATFORM_packetplaydestroy(int index) {
    SNDDRVPKTCHAN* packet = snddrv.packets[index];
    int i;

    SNDPLATFORM_memfree(0, packet->dsp[0]);
    for (i = 0; i < 6; i++)
        packet->dsp[i] = 0;
    snddrv.packets[index] = 0;
    return 0;
}

int SNDPLATFORM_outputlatency(void) {
    return -15;
}

/* Applies a voice's volume to each of its channels: through the DSP mixer for hardware voices, else as dry gains of the
   software mixer per output. */
void SNDPLATFORM_setvol(int index) {
    SNDVOICEVIEW* voice = &sndgs.voices[index];
    SNDDRVVIEW* driver = &snddrv;
    int i;
    float gain;

    if (voice->rendermode & 0x200) {
        gain = voice->outVolume * (float)voice->dryLevel;
        for (i = 0; i < voice->channelCount; i++)
            SNDDRV_DSPMixerSetVol(driver->voices[voice->channels[i]].axvoice, (int)(gain * 258.0f));
    } else {
        gain = voice->outVolume * (float)voice->dryLevel * (1.0f / 127.0f);
        int channels = sndgs.opts.speakers;
        int outputs;
        int j;

        if (channels == 1)
            outputs = 2;
        else
            outputs = channels;
        for (i = 0; i < voice->channelCount; i++) {
            SNDDRVVOICE* channel = &snddrv.voices[voice->channels[i]];

            for (j = 0; j < outputs; j++)
                SNDMIX_setdrygain(voice->channels[i] - sndgs.opts.dspVoices, j, gain * channel->levels[j]);
        }
    }
}

/* Computes each channel's speaker levels for a voice. Mono output gives equal front levels; otherwise a mono voice uses
   its azimuth, and a multichannel voice its channel azimuths offset by a per-layout table, whose gains then scale the
   levels. The levels are handed to the DSP mixer or the voice's volume is reapplied. */
extern unsigned short SNDDRV_dolbypl2balances[256][4];
void SNDDRV_DSPMixerSetPan(AXVPB*, float*, unsigned short, int);

void SNDPLATFORM_set3dpos(int index) {
    SNDVOICEVIEW* voice = &sndgs.voices[index];
    SNDDRVVOICE* own = &snddrv.voices[index];
    int outputs = sndgs.opts.speakers;
    int layout = 0;
    int i;

    if (outputs == 1) {
        for (i = 0; i < voice->channelCount; i++) {
            snddrv.voices[voice->channels[i]].levels[0] = 0.707106829f;
            snddrv.voices[voice->channels[i]].levels[1] = 0.707106829f;
        }
        if (voice->channelCount == 6) {
            snddrv.voices[voice->channels[5]].levels[0] = 0.0f;
            snddrv.voices[voice->channels[5]].levels[1] = 0.0f;
        }
        if (voice->rendermode & 0x200) {
            for (i = 0; i < voice->channelCount; i++)
                SNDDRV_DSPMixerSetPan(snddrv.voices[voice->channels[i]].axvoice, snddrv.voices[voice->channels[i]].levels, voice->azimuth, i > 4);
        } else {
            SNDPLATFORM_setvol(index);
        }
        return;
    }
    if ((unsigned int)(voice->channelCount - 5) <= 1) {
        if (outputs == 4)
            layout = 1;
        else if (outputs == 2)
            layout = 3;
        else if (outputs == 1)
            layout = 4;
    } else if (voice->channelCount == 4) {
        if (outputs == 2)
            layout = 5;
        else if (outputs == 1)
            layout = 6;
    }
    if (voice->channelCount == 1) {
        if (voice->rendermode & 0x200) {
            if (sndgs.opts.speakers == 2)
                SNDI_aztospkrvol((unsigned short)voice->azimuth, own->levels);
        } else if (sndgs.opts.speakers == 2) {
            SNDI_aztospkrvol((unsigned short)voice->azimuth, own->levels);
        } else {
            snddrv.voices[voice->channels[0]].levels[0] = (float)SNDDRV_dolbypl2balances[(unsigned short)voice->azimuth >> 8][1] * (1.0f / 32767.0f);
            snddrv.voices[voice->channels[0]].levels[1] = (float)SNDDRV_dolbypl2balances[(unsigned short)voice->azimuth >> 8][3] * (1.0f / 32767.0f);
            snddrv.voices[voice->channels[0]].levels[2] = (float)SNDDRV_dolbypl2balances[(unsigned short)voice->azimuth >> 8][2] * (1.0f / 32767.0f);
            snddrv.voices[voice->channels[0]].levels[3] = (float)SNDDRV_dolbypl2balances[(unsigned short)voice->azimuth >> 8][0] * (1.0f / 32767.0f);
        }
    } else {
        for (i = 0; i < voice->channelCount; i++) {
            if (voice->rendermode & 0x200) {
                if (sndgs.opts.speakers == 2)
                    SNDI_aztospkrvol(voice->azimuths[i] + sndgs.speakerpan[layout][i].pan, snddrv.voices[voice->channels[i]].levels);
                else
                    voice->azimuths[i] += sndgs.speakerpan[layout][i].pan;
            } else if (sndgs.opts.speakers == 2) {
                SNDI_aztospkrvol(voice->azimuths[i] + sndgs.speakerpan[layout][i].pan, snddrv.voices[voice->channels[i]].levels);
            } else {
                int balance = (voice->azimuths[i] + sndgs.speakerpan[layout][i].pan) / 256;

                snddrv.voices[voice->channels[i]].levels[0] = (float)SNDDRV_dolbypl2balances[balance][1] * (1.0f / 32767.0f);
                snddrv.voices[voice->channels[i]].levels[1] = (float)SNDDRV_dolbypl2balances[balance][3] * (1.0f / 32767.0f);
                snddrv.voices[voice->channels[i]].levels[2] = (float)SNDDRV_dolbypl2balances[balance][2] * (1.0f / 32767.0f);
                snddrv.voices[voice->channels[i]].levels[3] = (float)SNDDRV_dolbypl2balances[balance][0] * (1.0f / 32767.0f);
            }
        }
    }
    for (i = 0; i < voice->channelCount; i++) {
        int j;

        for (j = 0; j < sndgs.opts.speakers; j++)
            snddrv.voices[voice->channels[i]].levels[j] = snddrv.voices[voice->channels[i]].levels[j] * (1.0f / 32767.0f) * (float)sndgs.speakerpan[layout][i].gain;
    }
    if (voice->rendermode & 0x200) {
        for (i = 0; i < voice->channelCount; i++) {
            int rear = i > 4;

            if (sndgs.opts.speakers == 4 && voice->channelCount > 1 && !rear)
                SNDDRV_DSPMixerSetPan(snddrv.voices[voice->channels[i]].axvoice, snddrv.voices[voice->channels[i]].levels, voice->azimuths[i], rear);
            else
                SNDDRV_DSPMixerSetPan(snddrv.voices[voice->channels[i]].axvoice, snddrv.voices[voice->channels[i]].levels, voice->azimuth, rear);
        }
    } else {
        SNDPLATFORM_setvol(index);
    }
}

/* Sets a voice's pitch from its rate over the output rate and its resulting pitch: through the AX voice's source ratio for
   each channel of a hardware voice (-8 when a channel has no AX voice) or through the mixer's hook. */
extern void (*MIXsetpitchfn)(int, int);

int SNDPLATFORM_setpitch(int index) {
    SNDVOICEVIEW* voice = &sndgs.voices[index];
    int i;
    unsigned int pitch;

    if (voice->rendermode & 0x200) {
        pitch = (voice->rate << 12) / sndgs.opts.outputRate;
        pitch = pitch * voice->outPitch >> 12;
        float ratio = (float)pitch * (1.0f / 4096.0f);
        for (i = 0; i < voice->channelCount; i++) {
            AXVPB* ax = snddrv.voices[voice->channels[i]].axvoice;
            if (!ax)
                return -8;
            AXSetVoiceSrcRatio(ax, ratio);
        }
    } else {
        pitch = (voice->rate << 15) / sndgs.opts.outputRate;
        pitch = pitch * voice->outPitch >> 11;
        for (i = 0; i < voice->channelCount; i++)
            MIXsetpitchfn(voice->channels[i] - sndgs.opts.dspVoices, pitch);
    }
    return 0;
}

extern "C" void MIX_settimemult(int, int);
extern "C" void MIX_setlowpass(int, float);

int SNDPLATFORM_timemult(int voice, int value) {
    SNDVOICEVIEW* sound = &(sndgs.voices)[voice];
    int i;

    if (sound->rendermode & 4) {
        for (i = 0; i < sound->channelCount; i++)
            MIX_settimemult(sound->channels[i] - sndgs.opts.dspVoices, value);
    }
    return 0;
}

void SNDPLATFORM_lowpass(int voice, int value) {
    SNDVOICEVIEW* sound = &(sndgs.voices)[voice];
    int i;

    if (sound->rendermode & 4) {
        float cutoff = (float)value * (1.0f / ((float)sndgs.opts.outputRate * 0.5f));
        for (i = 0; i < sound->channelCount; i++)
            MIX_setlowpass(sound->channels[i] - sndgs.opts.dspVoices, cutoff);
    }
}

extern "C" int MIX_getframe(int);

extern "C" void MIX_sethighpass(int, int);

void SNDPLATFORM_highpass(int voice, int value) {
    SNDVOICEVIEW* sound = &(sndgs.voices)[voice];
    int i;

    if (sound->rendermode & 4) {
        for (i = 0; i < sound->channelCount; i++)
            MIX_sethighpass(sound->channels[i] - sndgs.opts.dspVoices, value);
    }
}

/* A voice's current frame: for an AX voice its playback address minus the start, scaled by 7/8 for ADPCM samples. */
int SNDPLATFORM_getcurframe(int voice) {
    SNDDRVVOICE* driver = &snddrv.voices[voice];
    SNDVOICEVIEW* sound = &(sndgs.voices)[voice];

    if (sound->rendermode & 0x200) {
        int position;

        if (!driver->axvoice)
            return -8;
        position = (driver->axvoice->pb.addr.currentAddressHi << 16) + driver->axvoice->pb.addr.currentAddressLo;
        if (sound->type == 18)
            return ((position - driver->start) * 7) >> 3;
        return position - driver->start;
    }
    return MIX_getframe(voice - sndgs.opts.dspVoices);
}

extern "C" void (*MIXstopfn)(int);

/* inferred: detaches a voice from its packet player */
static inline void stoppacket(SNDDRVVOICE* driver) {
    if (driver->player >= 0) {
        snddrv.packets[driver->player]->voice = -1;
        driver->player = -1;
    }
}

int SNDPLATFORM_stop(int voice) {
    SNDVOICEVIEW* sound = &(sndgs.voices)[voice];
    SNDDRVVOICE* driver = &snddrv.voices[voice];
    int i;

    if (sound->rendermode & 0x200) {
        stoppacket(driver);
        for (i = 0; i < sound->channelCount; i++) {
            if (!snddrv.voices[sound->channels[i]].axvoice)
                return -8;
            AXSetVoiceState(snddrv.voices[sound->channels[i]].axvoice, 0);
            if (snddrv.voices[sound->channels[i]].playing) {
                SNDDRV_freeaxvoice(sound->channels[i], 0);
                snddrv.voices[sound->channels[i]].playing = 0;
            }
        }
    } else {
        for (i = 0; i < sound->channelCount; i++) {
            MIXstopfn(sound->channels[i] - sndgs.opts.dspVoices);
            SNDVOICEI_free(sound->channels[i]);
        }
    }
    return 0;
}

struct SNDFILTERDEF;

void* SNDARAM_alloc(int);
void SNDARAM_free(unsigned int);
extern "C" void MIX_filteradd(int, int, SNDFILTERDEF*);

int SNDPLATFORM_filteradd(int voice, SNDFILTERDEF* filter) {
    SNDVOICEVIEW* sound = &sndgs.voices[voice];
    int i;

    if (sound->rendermode & 4) {
        for (i = 0; i < sound->channelCount; i++)
            MIX_filteradd(sound->channels[i] - sndgs.opts.dspVoices, i, filter);
        return 0;
    }
    return -7;
}

void* SNDPLATFORM_memalloc(int, int size) {
    size = (size + 31) & ~31;
    if (sndgs.hooks.memalloc)
        return (sndgs.hooks.memalloc)(size);
    return SNDARAM_alloc(size);
}

int SNDPLATFORM_memfree(int, unsigned int memory) {
    if (!sndgs.hooks.memfree) {
        SNDARAM_free(memory);
    } else {
        sndgs.hooks.memfree(memory);
    }
    return 0;
}

int SNDPLATFORM_download(int, void* source, void* dest, int length) {
    DCFlushRange(source, length);
    return SNDDRV_dmapost(0, source, dest, length, -1);
}

/* Whether a transfer is finished (1 when no slot holds it any more). One that has been pending for more than 200 ticks is
   posted again. */
int SNDPLATFORM_downloadcomplete(int id) {
    int i;
    int level = OSDisableInterrupts();

    for (i = 0; i < 64; i++) {
        if (snddrv.dma[i].id != -1 && snddrv.dma[i].id == id) {
            if (sndgs.ticks - snddrv.dma[i].time > 200) {
                OSRestoreInterrupts(level);
                SNDDRV_restoredma(id);
            } else {
                OSRestoreInterrupts(level);
            }
            return 0;
        }
    }
    OSRestoreInterrupts(level);
    return 1;
}

void SNDI_mutexalloc() {
    OSInitMutex(&snddrv.mutex);
}

void SNDI_mutexfree() {
}

void SNDI_mutexlock() {
    OSLockMutex(&snddrv.mutex);
}

void SNDI_mutexunlock() {
    OSUnlockMutex(&snddrv.mutex);
}
