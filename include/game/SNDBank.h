// EA sound banks (EA's sound library: a bank file, loaded whole by SNDbankadd, sbadd.c, or read in
// chunks by the asynchronous loader, sbasync.c): the bank header as the files read it, and the
// run-time bank slot that holds a loaded bank.
// Adapted from the Frontline decompilation's include/game/SNDBank.h (CC0); see docs/research/frontline-audio.md.
//
// Byte order: big-endian on the disc; nothing swaps it.
//
// Stored offsets: the patch table holds self-relative offsets (patch = &patches[i] + patches[i]),
// added on use and never stored back, so no field is a pointer in the file. The sample data
// (samplesize bytes at headersize) is downloaded to sound memory; only the header stays loaded.
//
// Names: BANKVER5 from the mangled symbols (SNDBANKI_getppatch__FP8BANKVER5i); SNDBANKSLOT is
// inferred. The fields are inferred.
#ifndef GAME_SNDBANK_H
#define GAME_SNDBANK_H

/* a bank file's header (version 5) */
struct BANKVER5 {
    unsigned char unknown00[6];
    unsigned short patchcount;
    int headersize;          /* the header's size (SNDbankheadersize returns it; the loaders copy this
                                much) */
    int samplesize;          /* the sample data's size (0: no samples to download) */
    int sampleoffset;        /* added to headersize for where the sample data starts */
    unsigned int patches[1]; /* patchcount self-relative offsets (0: no patch) */
};

/* inferred: a bank slot (sndgs.banks, allocated by SNDSYS_init, ssysinit.c): the loaded header, the sample data in sound memory and a flag while
   the bank is still loading (the asynchronous loader claims a slot by storing 1 as its header) */
struct SNDBANKSLOT {
    BANKVER5* header;
    char* samples;
    signed char loading;
};

/* a timbre's parsed header (name from the mangled symbols, e.g. SNDI_parsetimbre__FPPvP15SNDIPATCHHEADER;
   the fields are inferred). SNDI_parsetimbre (stpparse.c) fills it from the timbre's tag stream in a
   bank's patch, so it is run-time memory (callers keep it on the stack), but its pointers point into
   the loaded patch. Field names follow the readers (stagpat, snddrv, sbadd, susercb); fields only the
   parser touches keep offset names, with the tag that fills them. The parser sets each
   channel's azimuth from sndgs.pan (its row for that many channels) plus tags 156..159. */
struct SNDIPATCHHEADER {
    short detuneRange;              /* tag 36 */
    unsigned char codecVersion;     /* tag 128: handed to the codecs (SNDSAMPLEATTR too) */
    signed char channels;           /* tag 130 (1..6); voices per timbre */
    short detune;                   /* tag 16 */
    short detuneRandom;             /* tag 17 */
    signed char lowVelocity;        /* tags 1, 2, 3, 4: the volume and key ranges */
    signed char highVelocity;
    signed char lowKey;
    signed char highKey;
    signed char priority;           /* tag 6 */
    signed char rootKey;            /* tag 7 */
    unsigned char unknown0e;        /* tag 8 */
    unsigned char envStages;        /* tag 9 */
    signed char wheelRange;         /* tag 10 */
    signed char pan;                /* tag 12 */
    signed char panRandom;          /* tag 13 */
    unsigned char type;             /* tag 160 */
    signed char volume;             /* tag 14 */
    signed char volumeRandom;       /* tag 15 */
    unsigned char fxSend;           /* tag 19 */
    signed char userdatacount;      /* tag 20 count */
    unsigned short rendermode;      /* tag 140: the render-mode flags SNDI_validrendermode checks */
    signed char envelopeLevel;      /* tag 28 */
    unsigned char volLfoLength;     /* tag 30 */
    signed char volLfoRandom;       /* tag 31 */
    unsigned char pitchLfoLength;   /* tag 33 */
    unsigned char pitchLfoRandom;   /* tag 35 */
    unsigned char unknown1f;        /* tag 37 */
    signed char* volumeCurve;       /* tag 18 (data + value), as the three pointers below */
    signed char* wheelCurve;        /* tag 23 */
    int* envelope;                  /* tag 25 (data + value; default snddefaultenvelope) */
    signed char* volLfo;            /* tag 29 */
    signed char* pitchLfo;          /* tag 32 */
    unsigned char* userdata[4];     /* tag 20: data and length, up to four (sbadd's callback) */
    int userdatasize[4];
    short pitchLfoDepth;            /* tag 34 */
    unsigned short rate;            /* tag 132 */
    unsigned int length;            /* tag 133 */
    unsigned int loopStart;         /* tag 134 */
    int loopEnd;                    /* tag 135 */
    unsigned char** data;           /* tag 138's data: the patch's 32-bit sample address slot, which
                                       SNDPLATFORM_asyncresolvetimbre sets once the samples are in
                                       sound memory */
    int offsets[6];                 /* tags 136, 137, 148, 149, 162, 163: each channel's sample offset */
    int loopDataOffset[6];          /* tags 26, 38..42: a looping codec restarts from the data there */
    int stretch[6];                 /* tags 152..155, 164, 165 data: each channel's time-stretch data (stretch.c) */
    short stretchSize[6];           /* their length */
    unsigned short azimuths[6];     /* each channel's azimuth */
    unsigned char* coefs[6];        /* each channel's ADPCM coefficients */
    unsigned short* loopContext[6]; /* each channel's loop context */
    unsigned char* start;           /* the timbre's first tag */
};

#endif
