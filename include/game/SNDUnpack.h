#ifndef GAME_SNDUNPACK_H
#define GAME_SNDUNPACK_H

#include "SNDFilter.h"
#include "SndEAXA.h"
#include "SndMicroTalk.h"

/* The stages that start a mixer voice's chain: they read a sample from memory (once or looping) or from the packet player and make it
   float. The init functions (SFILTER_unpack...init) are registered in sndmix by the sinit*.c files. UNPACKINITPARAMS and the Snd types
   are named by the mangled symbols; the UNPACK...STATE names and all members are inferred.
   Adapted from the Frontline decompilation's include/game/SNDUnpack.h (CC0); see docs/research/frontline-audio.md. */

/* what MIX_playinit hands to an init function */
struct UNPACKINITPARAMS {
    void* data;                      /* the channel's data, in memory */
    void* loopdata;                  /* the data that a loop of a newer codec restarts from */
    int channels;
    unsigned int length;             /* frames */
    unsigned int loopstart;          /* frames */
    unsigned int loopend;            /* the last frame of the loop, or -1 */
    int convert;                     /* 0: play silence */
    int voice;                       /* the mixer voice */
    int highQuality;
    int codecVersion;                /* the timbre's, SNDIPATCHHEADER */
    int (*getframe)(void*);          /* filled in: the current frame, for samples in memory */
};

/* 16-bit PCM: once, looping, and from packets (supf.c, suplf.c, suppf.c) */
struct UNPACKSTATE : SFILTER {
    char* data;
    unsigned int position;
    unsigned int length;
    int convert;
};

struct UNPACKLOOPSTATE : SFILTER {
    char* data;
    unsigned int position;
    unsigned int loopstart;
    unsigned int loopend;
    int convert;
};

struct UNPACKPSTATE : SFILTER {
    short* packet;
    int packetlength;
    int position;
    int handle;                      /* the packet player */
    unsigned int consumed;           /* frames to give back on the next call */
    unsigned char convert;
    unsigned char channel;
};

/* MicroTalk speech: once, looping and from packets (supmutf.cpp, supmutlf.cpp, supmutpf.cpp) */
struct UNPACKMTSTATE : SFILTER {
    unsigned int length;
    unsigned int position;
    int codecVersion;
    Snd::CMTBLKDecf* decoder;
};

struct UNPACKMTLSTATE : SFILTER {
    Snd::CMTBLKDecf* decoder;
    int position;
    int loopstart;
    int loopend;
    void* loopdata;
};

struct UNPACKMTPACKETSTATE : SFILTER {
    unsigned char* data;
    int length;
    int handle;                      /* the packet player */
    unsigned int consumed;
    unsigned short position;
    int codecVersion;
    Snd::CMTBLKDecf* decoder;
    unsigned char channel;
};

/* EA-XA: once, looping and from packets (supxaf.cpp, supxalf.cpp, supxapf.cpp) */
struct UNPACKXASTATE : SFILTER {
    Snd::CEAXABLKDecf* decoder;
    void* data;
    int length;
    int position;
};

struct UNPACKXALOOPSTATE : SFILTER {
    Snd::CEAXABLKDecf* decoder;
    int position;
    int loopstart;
    int loopend;
    void* loopdata;
    int codecVersion;                /* up to 2: the loop restarts inside the data, below; later: from loopdata */
    void* data;
    int length;
    int savedState;                  /* saved is set */
    int started;                     /* the part before the loop was fed */
    int restartstart;
    int restartend;
    Snd::XAFSTATE saved;
};

struct UNPACKXAPACKETSTATE : SFILTER {
    Snd::CEAXABLKDecf* decoder;
    void* data;
    int length;
    int position;
    int codecVersion;
    int handle;                      /* the packet player */
    unsigned int consumed;
    unsigned char channel;
};

#endif
