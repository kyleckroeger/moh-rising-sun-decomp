// AI-assisted reconstruction of the sound event base's pause flag and end; see docs/Sound.md.
#include "Moh3SoundEvents.h"
#include "NPCVocal.h"

void Moh3SoundEvent::Pause(bool paused) {
    s_paused = paused;
    g_npcVocalMan.paused = paused;
}

int Moh3SoundEvent::EndEvent(unsigned int id) {
    g_SoundMan.GetSchedule().RemoveSound(id);
    return 0;
}
