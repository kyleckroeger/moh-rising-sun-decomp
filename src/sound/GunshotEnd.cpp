// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "Moh3SoundEvents.h"

int GunshotSoundEvent::EndEvent(unsigned int id) {
    if (RemoveEvent(id)) {
        g_SoundMan.GetSchedule().RemoveSound(id);
        return 0;
    }
    return 1;
}

int GunshotSoundEvent::RemoveEvent(unsigned int id) {
    typedef dwi::list<unsigned int>::iterator Iter;
    for (Iter it = s_npcActiveGunshots.begin(); it != s_npcActiveGunshots.end(); it++) {
        if (*it == id) {
            s_npcActiveGunshots.erase(it);
            return 1;
        }
    }
    for (Iter it = s_playerActiveGunshots.begin(); it != s_playerActiveGunshots.end(); it++) {
        if (*it == id) {
            s_playerActiveGunshots.erase(it);
            return 1;
        }
    }
    return 0;
}

void GunshotSoundEvent::NotifyCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (code == 2) RemoveEvent(entry->eventID);
}
