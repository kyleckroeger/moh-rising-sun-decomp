// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "Moh3SoundEvents.h"

#include "SoundEntryPool.h"

unsigned int VehicleMvmtSoundEvent::AddSoundsToScheduler(SoundEntryPool &pool) const {
    GetSoundEntries(pool);
    if (!pool.GetEntries().count) return 0;
    for (dwi::list<SoundEntry *>::iterator it = pool.GetEntries().begin();
         it != pool.GetEntries().end(); it++) {
        (*it)->SetCallback((int)NotifyCallback, 8);
        (*it)->SetEmitter(&source);
    }
    return g_SoundMan.GetSchedule().AddSounds(pool);
}
