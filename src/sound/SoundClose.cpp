// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

#include "SndSystem.h"
struct SNDUSERDATACBINFO;
void _userdata_client(SNDUSERDATACBINFO *);
void music_Cleanup();
extern "C" void SNDSYS_removeuserdataclient(void *);

int SoundClose() {
    if (g_bDisableSound) return -11;
    if (!SoundHasBeenInitialized) return -8;
    music_Cleanup();
    g_SoundMan.ShutdownStreams();
    SNDSYS_removeuserdataclient((void *)_userdata_client);
    Snd::System::Restore();
    SoundHasBeenInitialized = 0;
    return 0;
}
