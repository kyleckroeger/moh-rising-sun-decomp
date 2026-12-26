#ifndef GAME_SNDTYPES_H
#define GAME_SNDTYPES_H

/* The small records that the files of EA's sound library hand to each other. The type names come from the mangled symbols; the members
   are named by their uses. Adapted from the Frontline decompilation's include/game/SNDTypes.h (CC0); see docs/research/frontline-audio.md. */

struct TAGGEDPATCH;

/* How to play a sound. The comments give SNDplaysetdef's defaults. Multipliers are 4.12 fixed point. */
struct SNDPLAYOPTS {
    signed char volume;              /* 127 */
    signed char pitchWheel;          /* 64, the centre */
    signed char key;                 /* 60: picks a bank patch's timbre, and its pitch */
    signed char velocity;            /* 127: likewise, and its volume */
    unsigned char dryLevel;          /* 127 */
    signed char fxLevel;             /* 127 */
    unsigned short unknown06;        /* not set */
    unsigned short azimuth;          /* 0, in 1/65536 turns */
    short elevation;                 /* 0 */
    unsigned short pitchMult;        /* 4096 */
    unsigned short timeMult;         /* 4096 */
    unsigned short unknown10;        /* 4096 */
    unsigned short unknown12;        /* 0: passed to the driver, which ignores it */
    unsigned short lowpass;          /* 0xffff, off */
    unsigned short highpass;         /* 0, off */
};

/* a sample's format */
struct SNDSAMPLEFORMAT {
    unsigned short rate;
    unsigned char channels;
    unsigned char type;              /* the codec (patch tag 160) */
};

/* How a sample asks to be played: the patch tags that SNDI_patchtohdr reads. SND_attrsetdef sets the defaults. */
struct SNDSAMPLEATTR {
    short detune;
    unsigned char priority;          /* tag 6 */
    unsigned char volume;            /* 127 */
    unsigned char unknown04;         /* 64 */
    unsigned char fxSend;            /* tag 19 */
    signed char wheelRange;          /* tag 10, in semitones */
    unsigned char codecVersion;      /* 2, tag 128 */
    unsigned short rendermode;       /* 0x200, tag 140 */
    unsigned short unknown0a;
    unsigned short azimuths[6];      /* each channel's */
    void* stretch[6];                /* each channel's time-stretch data (stretch.c), allocated (tags 152..155, 164, 165) */
    int stretchSize[6];
    unsigned char* userdata[4];      /* for the user-data clients (tag 20) */
    int userdatasize[4];
};

/* where a sample's data is */
struct SNDSAMPLEDESC {
    unsigned int frames;
    int address[6];
};

/* what a user-data client is called with */
struct SNDUSERDATACBINFO {
    int event;                       /* 1: a sound starts, 2: the bank is removed, 3: a stream reaches the data */
    unsigned char* data;
    int size;
    int handle;                      /* event 1: the sound */
    int request;                     /* event 3: the stream request */
};

/* a doubly linked list's node, the start of each list's own node type */
struct SNDLINKNODE {
    SNDLINKNODE* next;
    SNDLINKNODE* prev;
};

struct SNDLINKLIST {
    SNDLINKNODE* head;
    SNDLINKNODE* tail;
    int count;
};

/* a tag read from a patch (SNDI_gettag) */
struct SNDTAGINFO {
    unsigned char* p;
    int tag;
    int value;
    unsigned char* data;
    unsigned int length;
};

/* a 64-bit product (iSNDmulu64) */
struct SINT64 {
    unsigned int lo;
    unsigned int hi;
};

/* a patch that is tagged "GSTR" */
namespace Sndgendef {
struct GENTAGGEDPATCH;
}

int SNDI_gettag(SNDTAGINFO*);
void SNDLINKI_init(SNDLINKLIST*);
void SNDLINKI_push(SNDLINKLIST*, SNDLINKNODE*);
void SNDLINKI_pushtail(SNDLINKLIST*, SNDLINKNODE*);
SNDLINKNODE* SNDLINKI_pop(SNDLINKLIST*);
void SNDLINKI_remove(SNDLINKLIST*, SNDLINKNODE*);

extern "C" {
int SND_attrsetdef(SNDSAMPLEATTR*);
int SNDplaysetdef(SNDPLAYOPTS*);
void SNDI_memcpy(void*, const void*, int);
}

#endif
