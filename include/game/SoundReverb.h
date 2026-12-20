// AI-assisted GR8E69 mixer views. See docs/research/audio-exact.md.
#ifndef GAME_SOUND_REVERB_H
#define GAME_SOUND_REVERB_H

struct MIXFXHEADERVIEW {
    unsigned char unknown00[2];
    unsigned char version; // +2, gates the split output encoding.
    unsigned char unknown03[5];
    int filters[6];
    int connections[6];
};

struct MIXREVERBVIEW {
    char pad00[5];
    unsigned char outputs;
    char pad06[9];
    unsigned char reverbflag;
    void (*reverb)(int);
};

extern "C" MIXREVERBVIEW sndmix;
extern MIXFXHEADERVIEW filehead;
extern int validstructoutputs;
extern int filtermodsizetable[10];
extern unsigned char *modlist, *conlist;
int SNDI_getb(void*, int);
void SNDMIXI_initfx(int, void*);

#endif
