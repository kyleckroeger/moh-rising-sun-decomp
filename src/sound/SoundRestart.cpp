// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

#ifdef DECOMP_COMPARE
extern "C" void SNDstopall();
unsigned int GetStringCRC(const char *);

void SoundQuickRestart() {
    MUSIC_Stop();
    g_hAmbientTrack = -12;
    if (g_bInMultiplayerMode) {
        MUSIC_Start(0, 500, 0);
        AmbientTrack_Select(GetStringCRC("DM_Amb"));
    }
    Moh3SoundEvent::InitStaticData();
    SNDstopall();
    g_SoundMan.GetSchedule().Shutdown();
    g_SoundMan.PurgeStreams();
    g_SoundMan.GetSchedule().Init();
    g_SoundMan.ClearPause();
    if (MusicPaused) MUSIC_Pause(false);
}
#endif
