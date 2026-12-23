// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundEntryPool.h"

extern SoundEntryPool s_soundEntries;

void VehicleMvmtSoundEvent::UpdateVehicleSound(int flags) {
    typedef dwi::list<SoundEntry *>::iterator Iter;
    if (flags & 1) {
        s_soundEntries.Clear();
        dwi::list<SoundEntry *> &active = s_entries;
        g_SoundMan.GetSchedule().GetSoundEntries(handle, active);
        for (Iter it = active.begin(); it != s_entries.end(); it++)
            (*it)->field_4c = 1;
        handle = 0;
    }
    if (flags & 2) {
        s_soundEntries.Clear();
        handle = AddSoundsToScheduler(s_soundEntries);
        if (handle) {
            basePitch = 0;
            for (Iter it = s_soundEntries.begin(); it != s_soundEntries.end(); it++)
                basePitch += (*it)->pitch;
            basePitch /= s_soundEntries.count;
        }
    }
}
