// AI-assisted GR8E69 filter view. Field names follow the Frontline SNDFilter.h
// terminology (CC0). See docs/research/audio-exact.md.
#ifndef GAME_SOUND_RESAMPLER_H
#define GAME_SOUND_RESAMPLER_H

struct SFILTERPLUGINVIEW {
    int (*process)(SFILTERPLUGINVIEW*, int, void*, void*, int);
};

struct RSFSTATE {
    int (*process)(void*, int, void*, void*, int);
    void (*restore)(void*);
    SFILTERPLUGINVIEW* in[2];
    unsigned char unknown10[8];
    unsigned short priority;
    unsigned char port;
    unsigned char unknown1b;
    int pitch;
    unsigned int position;
    void (*interpolate)(int, float*, float*, int*, unsigned int*, int, unsigned int);
    short started;
    short lead;
    float history[4];
};
typedef char ResamplerSizeCheck[sizeof(RSFSTATE) == 60 ? 1 : -1];

int SFILTER_rsf(void*, int, void*, void*, int);
void SFILTER_rsfsetpitch(RSFSTATE*, int);
void SFILTER_rsfinit(RSFSTATE*, int, int);

#endif
