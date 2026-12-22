// AI-assisted adaptation of kyleckroeger's Frontline snddrv.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundGlobals.h"
#include "SoundDriverWork.h"

struct OSThread;
extern "C" {
unsigned long ARInit(unsigned long*, unsigned long);
unsigned long ARGetBaseAddress();
void ARQInit();
void AIInit(void*);
void AXInit();
void AXSetCompressor(int);
void AXSetMode(unsigned long);
int OSCreateThread(OSThread*, void* (*)(void*), void*, void*, unsigned long, int, unsigned short);
void OSInitThreadQueue(OSThreadQueue*);
int OSResumeThread(OSThread*);
void AXRegisterAuxACallback(void (*)(void*, void*), void*);
}
void SNDDRV_DSPMixerInit(int);
void SNDARAM_init(int);
void SNDARAM_setpool(unsigned int, int);
void* SNDPLATFORM_memalloc(int, int);
int SNDDRV_dmapost(unsigned long, void*, void*, unsigned long, int);
void SNDDRV_initmixer();
void SNDDOWNMIX_inittables();
void SNDDRV_thread(void*);
void SNDDRV_audiocallback(void*, void*);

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
    SNDDRV_DSPMixerInit(sndgs.channels);
    sndgs.rate = sndgs.fieldrate;
    if (sndgs.rate == -1.0f)
        sndgs.rate = 20.0f;
    sndgs.rate = limitRate(sndgs.rate, 10.0f, 100.0f);
    snddrv.tickStep = 10.0f / sndgs.rate;

    if (sndgs.usesaram && !araminited) {
        ARInit(0, 0);
        ARQInit();
        araminited = 1;
    }
    for (i = 0; i < 64; ++i)
        snddrv.dma[i].id = -1;
    if (!sndgs.memallochook || !sndgs.memfreehook) {
        int players = minimum(sndgs.packetplayercount, sndgs.firstvoice);
        players += 2;
        SNDARAM_init(sndgs.bankcount + players);
        SNDARAM_setpool(sndgs.arambase, sndgs.aramsize);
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
    if (sndgs.channels > 2) {
        AXSetMode(2);
        sndgs.channels = 4;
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
    for (i = 0; i < sndgs.outputcount; i++) {
        if ((sndgs.outputflags[i] & 4) && !snddrv.mixerinited) {
            SNDDRV_initmixer();
            break;
        }
    }
    SNDDOWNMIX_inittables();
    snddrv.activevoices = 0;
    OSCreateThread((OSThread*)snddrv.thread, (void* (*)(void*))SNDDRV_thread, 0,
                   snddrv.stack + sizeof(snddrv.stack), sizeof(snddrv.stack), 1, 1);
    OSInitThreadQueue(&snddrv.threadqueue);
    OSResumeThread((OSThread*)snddrv.thread);
    AXRegisterAuxACallback(SNDDRV_audiocallback, 0);
    sndgs.inited = 1;
    return 0;
}
