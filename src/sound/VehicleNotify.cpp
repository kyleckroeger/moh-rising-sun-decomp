// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEventLists.h"
#include "SoundQueue.h"

extern VehicleMvmtSoundMan s_vehSoundMan;

static inline VehicleMvmtSoundMan::Iterator RemoveVehicle(VehicleMvmtSoundMan::Iterator it) {
    return s_vehSoundMan.sounds.erase(it);
}

void VehicleMvmtSoundEvent::NotifyCallback(SoundEntry *entry, SoundCBEventCode code) {
    if (s_paused)
        return;
    VehicleMvmtSoundMan::Iterator it = s_vehSoundMan.FindVehicleMvmtSoundBySoundHandle(entry->eventID);
    if (it == s_vehSoundMan.sounds.end())
        return;
    if (!(*it).source.node.Get()) {
        (*it).UpdateVehicleSound(1);
        RemoveVehicle(it);
        return;
    }
    if (code == 8) {
        float speed = (*it).GetObjSpeed();
        if (!(speed <= 0.0f)) {
            if ((*it).state == 0 || (*it).state == 4) {
                (*it).state = 2;
                (*it).UpdateVehicleSound(3);
            }
        } else if ((*it).state == 2 && speed == 0.0f) {
            if (!((*it).field_60 <= 15.0f)) {
                (*it).field_60 = 0.0f;
                (*it).state = 4;
                (*it).UpdateVehicleSound(3);
            } else {
                (*it).field_60 += entry->callbackDelta;
            }
        }
        if (!(speed <= 0.0f)) {
            dwi::list<SoundEntry *>::iterator sound;
            dwi::list<SoundEntry *> &active = s_entries;
            g_SoundMan.GetSchedule().GetSoundEntries((*it).handle, active);
            for (sound = s_entries.begin(); sound != s_entries.end(); sound++) {
                int pitch = (*it).ComputePitch(speed);
                (*sound)->SetPitch(pitch);
            }
        }
        (*it).speed = speed;
    } else if (code == 2) {
        (*it).field_64 = 0;
    }
}
