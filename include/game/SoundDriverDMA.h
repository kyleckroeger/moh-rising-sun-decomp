// AI-assisted GR8E69 sound driver request and channel views. See docs/Sound.md.
#ifndef GAME_SOUND_DRIVER_DMA_H
#define GAME_SOUND_DRIVER_DMA_H
struct _AXVPB;

/* inferred view of snddrv: 48 per-channel records, then the DMA request
   table, the mixer flags and the mix buffers */
struct SNDDRVVOICE {
    char field00[24];
    int field08;
    char field0C[3];
    unsigned char active;
    char field10[4];
    unsigned char field14;
    volatile unsigned char field15;
    char field16[22];
    _AXVPB* axvoice;
};

struct ARQRequest {
    unsigned char unknown00[32];
};
struct SNDDRVDMA {
    volatile int id;
    ARQRequest request;
    int priority;
    unsigned int source;
    unsigned int dest;
    unsigned int length;
    unsigned int time;
    unsigned char unknown38[8];
};

struct OSThreadQueue {
    void* head;
    void* tail;
};

struct SNDDRVVIEW {
    SNDDRVVOICE voices[48];
    char fieldb70[0x1858 - 48 * 64];
    OSThreadQueue threadqueue;
    char field1860[0x9de8 - 0x1860];
    int lastdma;
    int requests;
    char field9df0[0x9e30 - 0x9df0];
    SNDDRVDMA dma[64];
    char fieldae30[0xc048 - 0xae30];
    signed char mixerinited;
    unsigned char activevoices;
    char fieldc04a[6];
    void* mixalloc[4];
    void* mixbuffer[3];
};

extern SNDDRVVIEW snddrv;

extern "C" {
void ARQPostRequest(ARQRequest*, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, void (*)(unsigned long));
void ARQRemoveRequest(ARQRequest*);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int);
}
void SNDDRV_dmcallback(unsigned long);
#endif
