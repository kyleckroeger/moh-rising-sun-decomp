// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#include "SoundEntryLists.h"

extern int g_bDisableSound;

int SoundSchedule::Add(SoundEntry *entry) {
    SoundEntry *copy = 0;
    if (g_bDisableSound) return 0;
    if (entry->GetTypeID() == 0) {
        if (banks.size() >= 150) return -4;
        banks.push_back(*(SoundEntryBank *)entry);
        copy = &banks.back();
    } else {
        if (streams.size() >= 10) return -4;
        streams.push_back(*(SoundEntryStream *)entry);
        copy = &streams.back();
    }
    entries.push_back(copy);
    return 0;
}
