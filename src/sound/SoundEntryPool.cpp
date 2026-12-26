// The fixed pool of entries for one event's sounds (SoundEntryPool.cpp). AI-assisted reconstruction from GR8E69; see
// docs/Sound.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SoundEntryPool.h"
#include "SoundManager.h"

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

void SoundEntryPool::Clear() {
    dwi::list<SoundEntry *>::iterator it = begin();
    while (it != end()) {
        (*it)->~SoundEntry();
        Recycle(*it);
        it = erase(it);
    }
}

void SoundEntryPool::AddEntry(const SoundEntry &entry) {
    SoundEntry *out = (SoundEntry *)freeEntries;
    freeEntries = freeEntries->next;
    entry.Clone(out);
    push_back(out);
}
