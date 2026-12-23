#ifndef GAME_SOUND_DRIVER_WORK_H
#define GAME_SOUND_DRIVER_WORK_H

// Inferred fields used during sound driver setup and servicing. The array of
// per-channel records reaches the tick increment at +0x1400, but only the
// first 48 records are initialized by SNDPLATFORM_init.
struct _AXVPB;
struct SNDDRVVOICE {
    char pad00[24];
    volatile int start;
    signed char player;
    char pad1d[2];
    unsigned char freeing;
    char pad20[4];
    volatile unsigned char playing;
    volatile unsigned char idle;
    char pad26[22];
    _AXVPB *axvoice;
};

struct OSThreadQueue {
    void *head;
    void *tail;
};

struct SNDDRVDMA {
    int id;
    char pad04[60];
};

struct SNDDRVVIEW {
    SNDDRVVOICE voices[80];
    float tickStep;
    unsigned int silence;
    unsigned int silencePcm;
    unsigned int silenceAdpcm;
    char pad1410[5280 - 5136];
    unsigned char buffer[6848 - 5280];
    unsigned char *silencebuffer;
    char pad1ac4[4];
    int thread[198];
    OSThreadQueue threadqueue;
    unsigned char stack[32768];
    char pad9de8[0x9e30 - 0x9de8];
    SNDDRVDMA dma[64];
    char padae30[0xc048 - 0xae30];
    signed char mixerinited;
    unsigned char activevoices;
    char padc04a[6];
    void* mixalloc[6];
    void* mixbuffer[4];
};
extern SNDDRVVIEW snddrv;
#endif
