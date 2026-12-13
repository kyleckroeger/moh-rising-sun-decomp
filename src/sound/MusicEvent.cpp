// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" void PATH_clearallevents(unsigned int);
extern "C" int PATH_event(unsigned int, short, int);

int MUSIC_SendEvent(int event) {
    if (!g_bDisableSound && event >= 0) {
        PATH_clearallevents(gMusicHandle);
        short code = ((unsigned short)gMusicProjectID << 8) | event;
        if (PATH_event(gMusicHandle, code, 1) >= 0) gMusicCurEvent = event;
    }
    return 1;
}
