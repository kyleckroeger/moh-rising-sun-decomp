// Installs the main-CPU mixer entry points.
#include "SNDMixer.h"

extern "C" {
void MIX_create(SNDMIXOPTS*);
void MIX_destroy(void);
void MIX_audioslice(void**, int);
void MIX_playinit(int, int, int, void*, void*, unsigned char*, int, int, int, int, int, int, int, int);
void MIX_play(int);
void MIX_stop(int);
void MIX_setpitch(int, int);

void SNDSYS_linkmaincpumixer() {
    MIXinitfn = MIX_create;
    MIXrestorefn = MIX_destroy;
    MIXaudioslicefn = MIX_audioslice;
    MIXplayinitfn = MIX_playinit;
    MIXplayfn = MIX_play;
    MIXstopfn = MIX_stop;
    MIXsetpitchfn = MIX_setpitch;
}
}
