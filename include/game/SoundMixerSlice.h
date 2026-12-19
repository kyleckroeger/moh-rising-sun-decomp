// Local views for the mixer slice, ramp and play setup in GR8E69.
// Member names follow Frontline's smixer.c where the offsets and use agree.
#ifndef SOUND_MIXER_SLICE_H
#define SOUND_MIXER_SLICE_H

struct MIXSTAGEVIEW {
    int (*process)(void*, int, void*, void*, int);
    void (*release)(void*);
    MIXSTAGEVIEW* next;
    char pad0c[12];
    unsigned short priority;
    unsigned char port;
    char pad1b;
};

struct MIXUNPACKPARAMS {
    void* data;
    void* loopdata;
    int channels;
    int length;
    int loopstart;
    int loopend;
    int convert;
    int voice;
    int quality;
    int field24;
    void* getframe;
};

struct SNDMIXVOICE {
    unsigned char state;
    unsigned char dirty;
    char pad02[2];
    float dry[6];
    float targetDry[6];
    float wet[1];
    float targetWet[1];
    float last;
    MIXSTAGEVIEW* filters;
    void* getframe;
    MIXSTAGEVIEW* unpack;
    MIXSTAGEVIEW* stretch;
    MIXSTAGEVIEW* resample;
    int field54;
    MIXSTAGEVIEW* lowpass;
    MIXSTAGEVIEW* highpass;
};

struct MIXSLICEVIEW {
    char pad00[4];
    unsigned char voiceCount;
    unsigned char outputs;
    char pad06[9];
    unsigned char effects[1];
    void (*effect)(int);
    void (*unpackInit[6][3])(MIXSTAGEVIEW*, MIXUNPACKPARAMS*);
    int unpackSize[6][3];
    void* work[2];
    float* alignedWork[2];
    void* mix[6];
    float* alignedMix[6];
    float dryTotal[6];
    float wetTotal[1];
    MIXSTAGEVIEW* filters[6];
    MIXSTAGEVIEW* effectFilters[6];
    char pad130[168];
    SNDMIXVOICE* voices;
    void (*scalemix)(int, float, float*, float*);
    void (*decode)(void);
};

struct MIXFXVIEW {
    float samples[480];
    int calls;
};

extern "C" MIXSLICEVIEW sndmix;
extern "C" MIXFXVIEW sndfx;
int SNDMIXI_volramp(SNDMIXVOICE*);

#endif
