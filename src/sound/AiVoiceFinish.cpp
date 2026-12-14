// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "NPCVocal.h"

int AiVocalsSoundEvent::EndEvent(unsigned int id) {
    g_npcVocalMan.RemoveVocal(id, 1);
    return 0;
}

void AiVocalsSoundEvent::NotifyCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code == 2) g_npcVocalMan.StartGateCountdown(entry->eventID);
}
