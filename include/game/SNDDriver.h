#ifndef GAME_SNDDRIVER_H
#define GAME_SNDDRIVER_H

/* The GameCube sound driver's state (snddrv.c, and sdfx.c's effects). snddrv, SNDDRVPKTCHAN and _AXVPB are named by the symbols, the
   other types and all members inferred. Adapted from the Frontline decompilation's include/game/SNDDriver.h (CC0); see docs/research/frontline-audio.md. */
#include <dolphin/types.h>
typedef s64 OSTime; // As in dolphin/os.h, whose variadic macros ProDG rejects.
#include <dolphin/os/OSInterrupt.h>
#include <dolphin/os/OSCache.h>
#include <dolphin/os/OSMutex.h>
#include <dolphin/os/OSThread.h>
#include <dolphin/ai.h>
#include <dolphin/ar.h>
#include <dolphin/ax.h>

/* a driver voice (64 bytes): the first dspVoices play on AX, the rest on the software mixer */
struct SNDDRVVOICE {
    float levels[6];                 /* 0x00: the volume on each output */
    volatile int start;              /* 0x18: the sample's address in ARAM, or -1 */
    signed char player;              /* 0x1c: the packet player, or -1 */
    unsigned char unknown1d[2];
    unsigned char freeing;           /* 0x1f: axvoice is to be freed at the next 100 Hz tick */
    unsigned char unknown20[4];
    volatile unsigned char playing;  /* 0x24 */
    volatile unsigned char idle;     /* 0x25: it has no AX voice */
    unsigned char unknown26[22];
    AXVPB* axvoice;                  /* 0x3c */
};

/* a packet player's AX streaming: two 1536-byte halves per channel in ARAM, refilled from the staging areas as playback passes */
struct SNDDRVPKTCHAN {
    unsigned char buffer[9600];
    unsigned char* staging[6];       /* 0x2580: 32-byte aligned, in buffer */
    signed char voice;               /* 0x2598: or -1 */
    unsigned char half;              /* 0x2599: the half being refilled */
    signed char delay;               /* 0x259a: driver updates until the AX voices start */
    unsigned char channels;
    unsigned int dsp[6];             /* 0x259c: each channel's buffer in ARAM */
    unsigned int middle;             /* 0x25b4: the address where the second half starts */
    short frames[6];                 /* 0x25b8: frames from packets in each half; the last four are only cleared */
    unsigned char* packet[6];        /* 0x25c4: each channel's current packet */
    int size;                        /* 0x25dc: bytes */
    int offset;                      /* 0x25e0 */
};

/* a transfer to ARAM (64 bytes) */
struct SNDDRVDMA {
    volatile int id;                 /* -1: free */
    ARQRequest request;
    int priority;
    unsigned int source;
    unsigned int dest;
    unsigned int length;
    unsigned int time;               /* in ticks */
    unsigned char unknown38[8];
};

struct SNDDRVVIEW {
    SNDDRVVOICE voices[80];
    float tickStep;                  /* 0x1400 */
    unsigned int silence;            /* 0x1404: silence in ARAM: its address, */
    unsigned int silencePcm;         /* 0x1408: in 16-bit samples, */
    unsigned int silenceAdpcm;       /* 0x140c: and in ADPCM nibbles */
    void (*setfx)(int bus);          /* 0x1410: installed with the first effect (sdfx.c) */
    unsigned char unknown1414[4];
    SNDDRVPKTCHAN* packets[8];       /* 0x1418 */
    unsigned char unknown1438[0x14a0 - 0x1438];
    unsigned char buffer[0x1ac0 - 0x14a0];
    unsigned char* silencebuffer;    /* 0x1ac0: 32-byte aligned, in buffer */
    unsigned char unknown1ac4[4];
    OSThread thread;                 /* 0x1ac8 */
    OSThreadQueue threadqueue;       /* 0x1de0 */
    unsigned char stack[0x8000];
    int lastdma;                     /* 0x9de8: the last transfer finished */
    int nextdma;                     /* 0x9dec */
    unsigned char unknown9df0[0x9e30 - 0x9df0];
    SNDDRVDMA dma[64];               /* 0x9e30 */
    unsigned char unknownae30[0xbe30 - 0xae30];
    OSMutex mutex;                   /* 0xbe30 */
    unsigned char unknownbe48[0xc048 - 0xbe48];
    signed char mixerinited;         /* 0xc048 */
    unsigned char freeingvoices;     /* 0xc049: voices with freeing set */
    unsigned char unknownc04a[6];
    void* mixalloc[6];               /* 0xc050 */
    void* mixbuffer[4];              /* 0xc068: 32-byte aligned, in mixalloc */
    unsigned char unknownc078[0xc0c0 - 0xc078];
};

extern SNDDRVVIEW snddrv;

void SNDDRV_dmcallback(u32 request);

#endif
