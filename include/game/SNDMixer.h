#ifndef GAME_SNDMIXER_H
#define GAME_SNDMIXER_H

#include "SNDFilter.h"

/* The software mixer's state (smixer.c and the smix*.c files). sndmix, sndfx, SNDMIXVOICE and MIXFXFILTHEADER are named by the
   symbols, the other types and all members inferred.
   Adapted from the Frontline decompilation's include/game/SNDMixer.h (CC0); see docs/research/frontline-audio.md. */
struct UNPACKINITPARAMS;
struct MIXFXFILTHEADER;

enum { MIX_OUTPUTS = 6, MIX_SENDS = 1 };

/* a voice (96 bytes) */
struct SNDMIXVOICE {
    unsigned char state;                    /* 1 ready, 2 playing */
    signed char dirty;                      /* a gain was set */
    unsigned char unknown02[2];
    float dry[MIX_OUTPUTS];                 /* 0x04: the current gains */
    float targetDry[MIX_OUTPUTS];           /* 0x1c: the gains as set */
    float wet[MIX_SENDS];                   /* 0x34 */
    float targetWet[MIX_SENDS];             /* 0x38 */
    float last;                             /* 0x3c: the last sample mixed */
    SFILTER* filters;                       /* 0x40: the chain */
    int (*getframe)(void*);                 /* 0x44: from the unpacker, with its stage */
    SFILTER* unpack;                        /* 0x48: the chain's stages */
    TIMESTRETCHSTATE* stretch;
    RSFSTATE* resample;                     /* 0x50 */
    int unknown54;
    LPFRCSTATE* lowpass;                    /* 0x58 */
    HPFSTATE* highpass;                     /* 0x5c */
};

/* what MIX_create gets */
struct SNDMIXOPTS {
    unsigned int rate;
    unsigned char voiceCount;
    unsigned char outputs;
    unsigned char unknown06;
    unsigned char unknown07;                /* not set by the driver */
    void (*stop)(int);                      /* called when a voice ends */
};

struct SNDMIX : SNDMIXOPTS {
    short frameSamples;                     /* 0x0c */
    unsigned char quality;                  /* inferred; 50 or more: the resampler keeps its interpolation function */
    signed char effects[MIX_SENDS];         /* 0x0f: the send's mode; 0 none, 1 a version 10 effect file, 2 the reverb */
    void (*effect)(int);                    /* 0x10: called before the outputs' filters run */
    void (*unpackInit[6][3])(void*, UNPACKINITPARAMS*);  /* 0x14: per format: once, looping, from packets */
    int unpackSize[6][3];                   /* 0x5c */
    void* work[2];                          /* 0xa4 */
    float* alignedWork[2];
    void* mix[MIX_OUTPUTS];                 /* 0xb4 */
    float* alignedMix[MIX_OUTPUTS];
    float dryTotal[MIX_OUTPUTS];            /* 0xe4: what the stopped voices put out last */
    float wetTotal[MIX_SENDS];
    SFILTER* filters[MIX_OUTPUTS];          /* 0x100 */
    SFILTER* effectFilters[MIX_OUTPUTS];
    FT24_32STATE ft[MIX_OUTPUTS];           /* 0x130 */
    SNDMIXVOICE* voices;                    /* 0x1d8 */
    void (*scalemix)(int count, float scale, float* source, float* destination);
    void (*decode16)(int count, short* source, float* destination);  /* 0x1e0 */
};

/* the effect send's buffer and the calls since something was last sent to it */
struct SNDFX {
    float samples[480];
    int idle;
};

/* a version 10 effect file's header: big-endian counts per number of output channels, less one */
struct MIXFXFILTHEADER {
    unsigned char unknown00[2];
    unsigned char version;
    unsigned char unknown03[5];
    int filtercount[6];
    int entrycount[6];
};

/* the loaded version 10 effect (sfxrevc.c), in the order its file defines it */
extern MIXFXFILTHEADER* pheaderinfo;        /* filehead while an effect is loaded */
extern SFILTER** pfilterlist;               /* its filter stages, one per module */
extern SFILTER** phead;                     /* the last stage for each output, by remap's channel */
extern unsigned char* plisthead;            /* the module and connection lists in use */
extern unsigned char* pconhead;
extern int lastoutputchannels;
extern int validstructoutputs;              /* the number of outputs whose lists are used */
extern "C" SNDFX sndfx;
extern MIXFXFILTHEADER filehead;
extern unsigned char* modlist;
extern unsigned char* conlist;
extern "C" SNDMIX sndmix;
int SNDMIXI_volramp(SNDMIXVOICE*);

/* The mixer as the driver reaches it (slinkmix.c), so that a program which doesn't link it goes without. */
extern "C" {
extern void (*MIXinitfn)(SNDMIXOPTS*);
extern void (*MIXrestorefn)(void);
extern void (*MIXaudioslicefn)(void** out, int samples);
extern void (*MIXplayinitfn)(int, int, int, void*, void*, unsigned char*, int, int, int, int, int, int, int, int);
extern void (*MIXplayfn)(int);
extern void (*MIXstopfn)(int);
extern void (*MIXsetpitchfn)(int, int);
void SNDSYS_linkmaincpumixer(void);
}

#endif
