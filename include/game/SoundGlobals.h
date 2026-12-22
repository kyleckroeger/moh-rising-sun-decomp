// Member views of the sound library's two global records, sndgs and sndmix. Only the
// members the reconstructed code touches are named; all names and types are inferred
// from use (the Frontline reconstruction's names where they apply), and the
// offsets come from GR8E69's disassembly. Each is a single struct object in the
// original: its members are reached through one base register.
#ifndef SOUND_GLOBALS_H
#define SOUND_GLOBALS_H

struct SNDVOICEVIEW {
    int handle;
    short channels[6];
    short patchIndex;
    short field12;
    unsigned int length;
    int field18;
    short azimuth;
    short distance;
    unsigned short rate;
    unsigned char type;
    unsigned char count;
    unsigned short flags;
    unsigned char patch;
    unsigned char last;
    short master;
    unsigned char priority;
    signed char soundvolume;
    unsigned int tick;
    int ramprate;
    int ramptarget;
    int volume;
    int enveloperate;
    int envelope;
    int envelopeleft;
    float outvolume;
    unsigned short baseazimuth;
    char pad4e[2];
    unsigned short azimuths[6];
    signed char segmentcount;
    signed char segment;
    char field5e;
    signed char field5f;
    signed char send[1];
    signed char level[1];
    short fxlevel[1];
    signed char wheel;
    unsigned char volLfoLength;
    unsigned char pitchLfoLength;
    unsigned char key;
    unsigned char lfo;
    unsigned char state;
    unsigned short timeMult;
    int* segments;
    signed char* curve;
    signed char* wheelTable;
    signed char* keyscale;
    signed char* lfoTable;
    short lfoDepth;
    unsigned short bend;
    short detune;
    unsigned short pitch;
    unsigned short pitchrate;
    unsigned short scaled;
};
/* a speaker's azimuth offset and gain, per speaker layout and channel */
struct SNDSPEAKERPAN {
    short pan;
    short gain;
};


/* an effect bus record (20 bytes) */
struct SNDFXBUS {
    short type;
    unsigned char level;
    unsigned char field3;
    int param1;
    int param2;
    char fieldC[8];
};

struct SNDGSVIEW {
    unsigned short outputrate0;
    unsigned short outputrate1;
    unsigned char minchannels;
    unsigned char maxchannels;
    unsigned char maxmixvoices;
    char pad7[4];
    unsigned char maxaxvoices;
    char padc[7];
    unsigned char field13;
    unsigned short field14;
    unsigned short field16;
    char pad18[12];
    unsigned int randomseed;
    unsigned short bankcount;
    unsigned short samplerate;
    char pad2c[2];
    unsigned char field2e;
    char pad2f[4];
    unsigned char firstvoice;
    float fieldrate;
    char pad38[4];
    unsigned char field3c; // Nonzero permits stealing a voice at equal priority.
    char pad3d[8];
    unsigned char usesaram;
    unsigned char packetplayercount;
    unsigned char channels;
    char pad48[1];
    unsigned char field49;
    char pad4a[2];
    unsigned char outputcount;
    char pad4d[1];
    unsigned short outputflags[2];
    char pad52[10];
    unsigned int arambase;
    unsigned int aramsize;
    char pad64[8];
    unsigned short pan[7][6]; // Layout by channel count, then speaker index.
    void* (*memallochook)(int);
    void (* volatile memfreehook)(unsigned int);
    char padc8[172];
    unsigned char inited;
    unsigned char mastervolume;
    unsigned char critical;
    signed char clientcount;
    unsigned char field178;
    signed char userdataclients;
    unsigned char voicequality;
    char pad17b[3];
    short voicecount;
    volatile unsigned int tick;
    void (*clients[1])();
    char pad188[44];
    struct SNDTimerView *timers;
    char pad1b8[8];
    int ticksnapped;
    float rate;
    void (*userdataclient[7])(void*);
    int (*removebank)(int);
    void (*streamclient)(void);
    void (*destroystreams)(void);
    struct SNDVOICEVIEW* voices;
    struct SNDBANKSLOT* banks;
    struct SNDFXBUS fxreverb[1];
    struct SNDFXBUS fxsecond[1];
    char pad220[4];
    struct SNDSPEAKERPAN speakerpan[7][6];
    unsigned short channelmap[6][6];
    void (*prehook)(void);
    void (*posthook)(void);
};

extern "C" SNDGSVIEW sndgs;

#endif
