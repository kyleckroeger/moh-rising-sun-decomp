// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEntryPool.h"

SoundEntryPool::SoundEntryPool() {
    reserve(20);
    SoundFreeEntry *slot = slots;
    freeEntries = slot;
    for (int i = 19; i != 0; --i) {
        slot->next = slot + 1;
        slot++;
    }
    slot->next = 0;
}

SoundEntryPool::~SoundEntryPool() {
    Clear();
}
