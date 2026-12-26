// AI-assisted reconstruction from the GR8E69 game and pause loops.
#ifndef GAME_FRAME_SOUND_H
#define GAME_FRAME_SOUND_H
#include "SoundControls.h"
#include "SoundManager.h"
#include "SND.h"

static inline void ServiceSound(cSoundMan &manager, float elapsed) {
    if (g_bDisableSound)
        return;
    SNDSYS_entercritical();
    manager.ServiceStreams();
    manager.schedule.Update(elapsed);
    SNDSYS_leavecritical();
    if (manager.field_86f8 % 20 == 0)
        manager.field_86f4 = SNDPROFILE_iopcpu();
    ++manager.field_86f8;
}

#endif
