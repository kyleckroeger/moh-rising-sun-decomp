// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

struct PATHTRACKVIEW;
extern "C" PATHTRACKVIEW *PATH_destroy(unsigned int);
extern "C" int DWI_free(void *);
void TLT_CloseFile(void *);

static void music_Cleanup() {
    if (g_bDisableSound) return;
    MUSIC_Stop();
    PATHTRACKVIEW *track;
    while ((track = PATH_destroy(-1)) != 0) DWI_free(track);
    if (gMusicMap) TLT_CloseFile(gMusicMap);
    gMusicMap = 0;
    gMusicBuf = 0;
    gMusicHandle = -12;
}
