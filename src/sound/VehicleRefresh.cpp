// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundEntryPool.h"

#ifdef DECOMP_COMPARE
extern SoundEntryPool s_soundEntries;

void VehicleMvmtSoundEvent::UpdateVehicleSound(int flags) {
    typedef dwi::list<SoundEntry *>::iterator Iter;
    if (flags & 1) {
        s_soundEntries.Clear();
        g_SoundMan.GetSchedule().GetSoundEntries(handle, s_entries);
        for (Iter it = s_entries.begin(); it != s_entries.end(); it++)
            (*it)->field_4c = 1;
        handle = 0;
    }
    if (flags & 2) {
        s_soundEntries.Clear();
        handle = AddSoundsToScheduler(s_soundEntries);
        if (handle) {
            basePitch = 0;
            dwi::list<SoundEntry *> &entries = s_soundEntries.GetEntries();
            for (Iter it = entries.begin(); it != entries.end(); it++)
                basePitch += (*it)->pitch;
            basePitch /= entries.count;
        }
    }
}
#endif
