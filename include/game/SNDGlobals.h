// The run-time state of EA's sound library: the sound globals `sndgs` (804 bytes, defined by salloc.c), the
// system options inside them, the voice records (140 bytes each, sndgs.voices) and the sound memory pool.
//
// Names: only `sndgs` and the functions come from the symbols; the types and members are inferred from the
// code that uses them, and a member no code explains keeps an offset name (its offset in sndgs).
// Adapted from the Frontline decompilation's include/game/SNDSystem.h (CC0); see docs/research/frontline-audio.md.
#ifndef GAME_SNDGLOBALS_H
#define GAME_SNDGLOBALS_H

struct SNDBANKSLOT; /* SNDBank.h */

/* a voice: one playing channel. A sound with several channels takes several voices; the first one (the group's
   lead) holds the handle, the voice numbers and the settings, the others point back to it. */
struct SNDVOICEVIEW {
    int handle;                    /* 0x00: the sound's handle (its low byte is the lead voice's number), -1 in
                                      the group's other voices */
    short channels[6];             /* 0x04: the voice number of each channel (lead voice) */
    short patch;                   /* 0x10: the patch number (SNDBANK_play) */
    short bank;                    /* 0x12: the bank (SNDbankremove stops its voices), -1 for a packet player */
    unsigned int length;           /* 0x14: the sample's length in frames */
    int loopEnd;                   /* 0x18: -1 or 0 when it doesn't loop (SNDtimeremaining) */
    short azimuth;                 /* 0x1c: baseAzimuth plus the position set by SND3dpos */
    short elevation;               /* 0x1e */
    unsigned short rate;           /* 0x20: the sample's rate in Hz */
    unsigned char type;            /* 0x22: the sample format (7: 16-bit, 18: ADPCM) */
    unsigned char channelCount;    /* 0x23 */
    unsigned short rendermode;     /* 0x24: how it plays (0x200: a DSP voice, 4: the software mixer) */
    unsigned char patchKey;        /* 0x26: shared by the voices one patch started, 0 for a single one */
    unsigned char lastOfPatch;     /* 0x27 */
    short master;                  /* 0x28: the group's lead voice, -1 in the lead itself */
    unsigned char priority;        /* 0x2a: 0..100, 101: never stolen */
    signed char soundVolume;       /* 0x2b: the timbre's volume times the velocity */
    unsigned int starttime;        /* 0x2c: sndgs.ticks when it was taken or freed */
    int fadeRate;                  /* 0x30: SNDautovol's fade, 16.16 per tick */
    int fadeTarget;                /* 0x34 */
    int volume;                    /* 0x38: the program volume, 16.16 */
    int envRate;                   /* 0x3c: the envelope's step, level (16.16) and ticks left in the stage */
    int envLevel;                  /* 0x40 */
    int envTime;                   /* 0x44 */
    float outVolume;               /* 0x48: the resulting volume (iSNDcalcvol) */
    unsigned short baseAzimuth;    /* 0x4c: the timbre's pan */
    unsigned char unknown4e[2];
    unsigned short azimuths[6];    /* 0x50: each channel's azimuth */
    signed char envStages;         /* 0x5c */
    signed char envStage;          /* 0x5d */
    unsigned char unknown5e;       /* the timbre's tag 8; 0 for a packet player; not read */
    signed char dryLevel;          /* 0x5f */
    signed char fxSend[1];         /* 0x60: the timbre's own send to the effect bus */
    signed char fxLevel[1];        /* 0x61: the level SNDfxlevel sets, per bus */
    short fxVolume[1];             /* 0x62: the resulting send (SNDI_calcfxlevel), per bus */
    signed char pitchWheel;        /* 0x64: 0..127, 64 is the centre */
    unsigned char volLfoLength;    /* 0x65: the volume and pitch oscillators: ticks per cycle and position */
    unsigned char pitchLfoLength;  /* 0x66 */
    unsigned char volLfoPhase;     /* 0x67 */
    unsigned char pitchLfoPhase;   /* 0x68 */
    unsigned char state;           /* 0x69: 0 free, 1 playing, 2 finished but its patch still plays */
    unsigned short timeMult;       /* 0x6a: 4096 is 1.0 */
    int* envelope;                 /* 0x6c: pairs of (ticks, level) */
    signed char* volumeCurve;      /* 0x70: maps the resulting volume */
    signed char* wheelCurve;       /* 0x74: maps the pitch wheel */
    signed char* volLfo;           /* 0x78: one cycle of each oscillator */
    signed char* pitchLfo;         /* 0x7c */
    short pitchLfoDepth;           /* 0x80: cents */
    unsigned short wheelRange;     /* 0x82: cents */
    short detune;                  /* 0x84: cents */
    unsigned short pitch;          /* 0x86: the linear pitch (4096 is 1.0); 0 has iSNDcalcpitch work it out */
    unsigned short pitchMult;      /* 0x88: SNDpitchmult's factor, 4096 is 1.0 */
    unsigned short outPitch;       /* 0x8a: the resulting pitch */
};

/* the platform's limits (32 bytes; values set by SNDPLATFORM_outputcaps) */
struct SNDSYSCAPS {
    unsigned short unknown00;
    unsigned short unknown02;
    unsigned char minSpeakers;       /* 0x04 */
    unsigned char maxSpeakers;       /* 0x05 */
    unsigned char maxMixVoices;      /* 0x06 */
    unsigned char unknown07[4];
    unsigned char maxDspVoices;      /* 0x0b */
    unsigned char unknown0c[7];
    unsigned char rendermodeCount;   /* 0x13: inferred from the two below, which are the options' default render modes */
    unsigned short rendermodes[2];   /* 0x14 */
    int unknown18[2];
};

/* the part of the system options that the sound system keeps a second copy of as applied (160 bytes) */
struct SNDSYSOPTS {
    int unknown20;
    unsigned int randomSeed;         /* 0x24 */
    unsigned short bankCount;        /* 0x28: entries in sndgs.banks */
    unsigned short outputRate;       /* 0x2a: Hz */
    unsigned short unknown2c;
    unsigned char mixVoices;         /* 0x2e: voices of the software mixer */
    unsigned char unknown2f[4];
    unsigned char dspVoices;         /* 0x33: voices the DSP plays; the mixer's voices follow them */
    float serviceRate;               /* 0x34 */
    int unknown38;
    unsigned char stealEqual;        /* 0x3c: a new voice may steal one of equal priority */
    unsigned char unknown3d[8];
    unsigned char useAram;           /* 0x45 */
    unsigned char packetPlayers;     /* 0x46: entries used in sndpps.players */
    unsigned char speakers;          /* 0x47: the number of output channels */
    unsigned char unknown48;
    unsigned char unknown49;
    unsigned char unknown4a;
    unsigned char unknown4b;
    unsigned char rendermodeCount;   /* 0x4c */
    unsigned char unknown4d;
    unsigned short rendermodes[4];   /* 0x4e: tried in this order for a new sound */
    unsigned short unknown56;
    int unknown58;
    unsigned int aramBase;           /* 0x5c: the ARAM range for samples */
    int aramSize;                    /* 0x60 */
    int unknown64;
    int unknown68;
    unsigned short azimuths[7][6];   /* 0x6c: the speakers' azimuths, a row per speaker count */
};

/* replaceable functions (20 bytes) */
struct SNDSYSHOOKS {
    void* (*memalloc)(int);          /* 0xc0: both set: used instead of the ARAM allocator */
    void (*memfree)(unsigned int);   /* 0xc4 */
    void (*abortmsg)(char*);         /* 0xc8 */
    int unknowncc;
    int unknownd0;
};

/* what SNDSYS_getopts hands out and SNDSYS_setopts takes back (212 bytes) */
struct SNDSYSTEM {
    SNDSYSCAPS caps;                 /* 0x00 */
    SNDSYSOPTS opts;                 /* 0x20 */
    SNDSYSHOOKS hooks;               /* 0xc0 */
};

/* an effect bus */
struct SNDFXBUS {
    short type;
    signed char level;
    unsigned char unknown03;
    int param1;
    int param2;
    char unknown0c[8];
};

/* a speaker's azimuth offset and gain, per speaker layout and channel */
struct SNDSPEAKERPAN {
    short pan;
    short gain;
};

/* a timer (sserver.c), linked from sndgs.timers */
struct SNDTIMER {
    SNDTIMER* next;
    int unknown04;
    void (*callback)(void*);
    void* data;
};

/* an allocation in the sound memory pool; the table grows down from the pool's end */
struct SNDMEMRECORDVIEW {
    unsigned int offset;
    int size;
};

/* the sound memory pool's header (smemman.c) */
struct SNDMEMPOOLVIEW {
    char* base;
    SNDMEMRECORDVIEW* records;
    int size;
    unsigned int free;
    int lowest;                      /* the least `free` has been */
    int count;                       /* records in use, negative: they are indexed 0, -1, -2, ... */
};

struct SNDGSVIEW : SNDSYSTEM {
    SNDSYSOPTS applied;              /* 0xd4: the options as last applied */
    signed char running;             /* 0x174 */
    signed char masterVolume;        /* 0x175: 0..127 */
    signed char critical;            /* 0x176: SNDSYS_entercritical calls without their leave */
    signed char hzclients;           /* 0x177 */
    signed char serverclients;       /* 0x178 */
    signed char userdataclients;     /* 0x179 */
    unsigned char highQuality;       /* 0x17a: passed to the mixer's rate converter */
    unsigned char unknown17b[3];
    short voiceCount;                /* 0x17e: entries in voices */
    volatile unsigned int ticks;     /* 0x180: 100 Hz */
    void (*hzclient[6])(void);       /* 0x184: called every tick */
    void (*serverclient[6])(void);   /* 0x19c: called by SNDSYS_service */
    SNDTIMER* timers;                /* 0x1b4 */
    int unknown1b8[2];
    int ticksnapped;                 /* 0x1c0 */
    float rate;                      /* 0x1c4 */
    void (*userdataclient[4])(void*); /* 0x1c8: called with the user data of a patch or a stream */
    void (*aemsRestore)(void);       /* 0x1d8: shutdown hooks, set by the modules that need one */
    void (*unknown1dc)(void);
    void (*unknown1e0)(void);
    int (*removebank)(int);          /* 0x1e4 */
    void (*streamclient)(void);      /* 0x1e8 */
    void (*destroystreams)(void);    /* 0x1ec */
    SNDVOICEVIEW* voices;            /* 0x1f0 */
    SNDBANKSLOT* banks;              /* 0x1f4 */
    SNDFXBUS reverb[1];              /* 0x1f8: the software mixer's effect bus */
    SNDFXBUS auxbus[1];              /* 0x20c: the DSP voices' effect bus */
    SNDMEMPOOLVIEW* pool;            /* 0x220 */
    SNDSPEAKERPAN speakerpan[7][6];  /* 0x224 */
    unsigned short pan[6][6];        /* 0x2cc: each channel's azimuth, a row per channel count */
    void (*premix)(void);            /* 0x314: called by the driver's thread before and after it mixes */
    void (*postmix)(void);           /* 0x318 */
    unsigned char unknown31c[8];
};

extern "C" {
extern short sndvoicereserved[6];   /* salloc.c: the voices it is about to hand out */
extern SNDGSVIEW sndgs;
int SNDSYS_getopts(SNDSYSTEM*);
int SNDSYS_setopts(SNDSYSTEM*);
int SNDSYS_restore();
int SNDSYS_inited(void);
void SNDSYS_service(void);
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
int SNDPROFILE_outputlatency(void);
int SNDSYSI_init(void* heap, int size, int);
}

#endif
