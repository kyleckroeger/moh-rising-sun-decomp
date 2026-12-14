// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#include "SoundQueue.h"

#ifdef DECOMP_COMPARE
extern int g_bDisableSound;

int SoundSchedule::Add(SoundEntry *entry) {
    if (g_bDisableSound) return 0;
    SoundEntry *copy;
    if (entry->GetTypeID() == 0) {
        if (banks.count >= 150) return -4;
        copy = AppendSoundCopy(banks, *(SoundEntryBank *)entry);
    } else {
        if (streams.count >= 10) return -4;
        AppendSoundCopy(streams, *(SoundEntryStream *)entry);
        copy = &streams.head.prev->data;
    }
    entries.push_back(copy);
    return 0;
}
#endif
