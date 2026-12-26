// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#ifndef GAME_SOUND_ENTRY_POOL_H
#define GAME_SOUND_ENTRY_POOL_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "DwiList.h"
class SoundEntry;
// A free slot overlays the storage of a destroyed entry.
struct SoundFreeEntry {
    SoundFreeEntry *next;
    unsigned char storage[240 - sizeof(SoundFreeEntry *)];
};
// The prefix is initialized before the virtual table and destroyed last.
// Model it as a base. The historical declaration is unknown.
class SoundEntryPool : public dwi::list<SoundEntry *> {
  public:
    // Descriptive inline accessor, not a recovered historical name.
    dwi::list<SoundEntry *> &GetEntries() { return *this; }
    const dwi::list<SoundEntry *> &GetEntries() const { return *this; }
    SoundFreeEntry slots[20];
    SoundFreeEntry *freeEntries;
    // Begin a free-link lifetime after entry destruction.
    void Recycle(SoundEntry *entry) {
        SoundFreeEntry *slot = new (entry) SoundFreeEntry;
        slot->next = freeEntries;
        freeEntries = slot;
    }
    SoundEntryPool();
    virtual ~SoundEntryPool();
    void Clear();
    void AddEntry(const SoundEntry &);
};
typedef char SoundPoolSize[sizeof(SoundEntryPool) == 4840 ? 1 : -1];
#endif
