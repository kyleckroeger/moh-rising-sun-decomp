// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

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
    SoundSchedule &schedule = g_SoundMan.GetSchedule();
    SNDstopall();
    schedule.Shutdown();
    g_SoundMan.PurgeStreams();
    schedule.Init();
    g_SoundMan.ClearPause();
    if (MusicPaused) MUSIC_Pause(false);
}
